#!/bin/sh
# Az erősítő-bekapcsoló firmware tesztjei a gépen (ESP nélkül): fordítás, forgatókönyvek, terhelés, többhetes szimuláció.
# Használat:  tests/run_all.sh            (gyors, kb. 5-10 perc)
#             FULL=1 tests/run_all.sh     (teljes: 24 órás terhelés, 4 hetes és 55 napos szimuláció; kb. 30-60 perc)
# Kell: g++ (C++17), sh, sed, md5sum.
set -u
T=$(cd "$(dirname "$0")" && pwd); ROOT=$(dirname "$T"); INO="$ROOT/erosito_bekapcs_trigg.ino"
B="$T/build"; mkdir -p "$B"; cd "$B" || exit 1
cp "$T/sim/sim.cpp" "$T/sim/week.inc" "$T/sim/mk32.sh" "$T/sim/runweek.sh" "$B/"
cp "$T/sim/test_secrets.h" "$B/secrets.h"; cp "$ROOT/icon_png.h" "$B/"
chmod +x mk32.sh runweek.sh
FULL=${FULL:-0}; FAIL=0
ok()  { echo "  OK    $*"; }
bad() { echo "  HIBA  $*"; FAIL=1; }
CXX="g++ -std=gnu++17"

mkino() { sed -e "s/#define HOME_ASSISTANT true/#define HOME_ASSISTANT $1/" -e "s/#define AMP_PROTECTION true/#define AMP_PROTECTION $2/" \
              -e "s/#define WIFI_OTA       true/#define WIFI_OTA       ${3:-true}/" -e "s/#define EVENT_LOG      true/#define EVENT_LOG      ${4:-true}/" "$INO" > cur.ino; }
VARS="C3_false_true C3_true_true S3_false_true S3_true_true C3_false_false C3_true_false S3_false_false S3_true_false"   # lap_HA_AMP

echo "== 1. Fordítás (C3 / S3 x Home Assistant x AMP_PROTECTION x ESPmDNS van / nincs), -Wall -Wextra"
for board in C3 S3; do for ha in false true; do for amp in true false; do for md in nincs van; do
  F=""; [ $board = S3 ] && F="-DSIM_S3"; I="-I$T/stub"; [ $md = van ] && I="-I$T/stub_mdns -I$T/stub"
  mkino $ha $amp
  n=$($CXX -fsyntax-only -Wall -Wextra $F -x c++ -include Arduino.h $I -I. cur.ino 2>&1 | grep -c 'error\|warning')
  [ "$n" = 0 ] && ok "$board HA=$ha AMP=$amp mDNS=$md" || bad "$board HA=$ha AMP=$amp mDNS=$md: $n hiba / figyelmeztetes"
done; done; done; done
for board in C3 S3; do for ha in false true; do for ota in true false; do for lg in true false; do
  F=""; [ $board = S3 ] && F="-DSIM_S3"; mkino $ha true $ota $lg
  n=$($CXX -fsyntax-only -Wall -Wextra $F -x c++ -include Arduino.h -I"$T/stub" -I. cur.ino 2>&1 | grep -c 'error\|warning')
  [ "$n" = 0 ] || bad "$board HA=$ha WIFI_OTA=$ota EVENT_LOG=$lg: $n hiba / figyelmeztetes"
done; done; done; done; ok "WIFI_OTA x EVENT_LOG x HA x lap (16 kombinacio)"

echo "== 2. Szimulátor fordítása (32 bites időtípusokkal, mint az ESP-n)"
for v in $VARS; do
  board=${v%%_*}; r=${v#*_}; ha=${r%_*}; amp=${r#*_}; F=""; [ $board = S3 ] && F="-DSIM_S3"
  mkino $ha $amp && ./mk32.sh cur.ino
  if $CXX -O2 -w $F -I"$T/stub_mdns" -I"$T/stub" -I. sim.cpp -o sim_$v 2> build_err.txt; then ok "sim_$v"; else bad "sim_$v"; head -5 build_err.txt; fi
done

echo "== 3. Alap-forgatókönyvek (19 db): a relék időzítése egyezik a várttal (lap_HA_AMP)"
for v in $VARS; do
  for i in $(seq 1 19); do echo "S$i: $(./sim_$v $i | grep -o '\] >>> HW: RL1=. RL2=.\|^  \[ *[0-9.]*\] >>> HW' | wc -l) $(./sim_$v $i | grep -o '\[ *[0-9.]*\] >>> HW: RL1=. RL2=.' | md5sum | cut -c1-8)"; done > base_$v.txt
  d=$(diff "$T/sim/expected_baseline.txt" base_$v.txt | grep -c '^>'); [ "$d" = 0 ] && ok "$v" || bad "$v: $d eltérő forgatókönyv"
done

echo "== 4. Hálózat, weboldal, MQTT (20-28, Home Assistanttal)"
for v in C3_true_true S3_true_false; do for i in $(seq 20 28); do ./sim_$v $i > net_${v}_$i.txt 2>&1 || bad "$v S$i (kilépési kód)"; done; ok "$v S20-S28 lefutott (kimenet: tests/build/net_*.txt)"; done

echo "== 5. Célzott tesztek"
for v in $VARS; do
  TS='"62" "64 A" "64 B" "64 C" "64 D" "64 E" "64 F" "67 R" "67 H" "69" "70" "71" "71 R" "71 P" "72" "73" "73 B"'; case $v in *_true) TS="$TS \"65\" \"66\" \"67\"";; esac
  eval "set -- $TS"
  for t in "$@"; do r=$(./sim_$v $t 2>&1 | tail -1); case "$r" in *RENDBEN*) ;; *) bad "$v $t: $r";; esac; done
  case $v in *_true) ok "$v: sorozatos kiesés, memória-őr, hangszóróvédő, tápfigyelés, hűtőborda, mentett hiba, gomb, lábkiosztás, frissítés / szerviz-AP";;
             *) ok "$v: sorozatos kiesés, memória-őr, mentett hiba, gomb, régi lábkiosztás (védelem nélkül), frissítés / szerviz-AP";; esac
done
for c in "true false" "false true"; do   # szerviz-AP csak frissítéssel / csak naplóval
  set -- $c; mkino false true $1 $2 && ./mk32.sh cur.ino && $CXX -O2 -w -I"$T/stub_mdns" -I"$T/stub" -I. sim.cpp -o sim_svc 2> build_err.txt || { bad "sim WIFI_OTA=$1 EVENT_LOG=$2"; continue; }
  r=$(./sim_svc 72 2>&1 | tail -1); case "$r" in *RENDBEN*) ok "szerviz-AP WIFI_OTA=$1 EVENT_LOG=$2";; *) bad "szerviz-AP WIFI_OTA=$1 EVENT_LOG=$2: $r";; esac
done
for ha in true false; do   # normálisan nyitott (NO) hőkapcsolóval is
  mkino $ha true && sed -i "s/const bool          TEMP_SWITCH_NC   = true;/const bool          TEMP_SWITCH_NC   = false;/" cur.ino && ./mk32.sh cur.ino && $CXX -O2 -w -I"$T/stub_mdns" -I"$T/stub" -I. sim.cpp -o sim_no 2> build_err.txt || { bad "sim TEMP_SWITCH_NC=false"; continue; }
  for t in 73 "73 B" 70; do r=$(./sim_no $t 2>&1 | tail -1); case "$r" in *RENDBEN*) ;; *) bad "NO hőkapcsoló HA=$ha $t: $r";; esac; done; ok "NO hőkapcsolóval (TEMP_SWITCH_NC false) HA=$ha"
done
mkino false true false false && ./mk32.sh cur.ino && $CXX -O2 -w -I"$T/stub_mdns" -I"$T/stub" -I. sim.cpp -o sim_svc 2> build_err.txt && r=$(./sim_svc 72 2>&1 | tail -1) && case "$r" in *RENDBEN*) ok "WIFI_OTA=false EVENT_LOG=false: nincs szerviz-AP";; *) bad "nincs szerviz-AP: $r";; esac
sed -n '/IPCFG_PURE_BEGIN/,/IPCFG_PURE_END/p' "$INO" > ip_pure.inc
$CXX -O2 -w "$T/sim/iptest.cpp" -I. -o iptest && r=$(./iptest | tail -1) && case "$r" in *helyes*) ok "fix IP ellenőrzés: $r";; *) bad "fix IP: $r";; esac

echo "== 6. Tartós hiba 24 óráig (NVS-írás, relékapcsolás)"
for m in 1 2 3; do echo "  $(./sim_C3_false_true 61 $m | grep '^begin\|^mod')"; done

echo "== 7. Terheléses teszt (véletlen ingerek, invariánsok ms-onként)"
H=1; SEEDS="11 22"; [ "$FULL" = 1 ] && H=24 && SEEDS="11 22 33 44 55"
for v in $VARS; do for rr in 1 2 7; do for s in $SEEDS; do
  ./sim_$v 60 $s $H $rr > stress_${v}_${s}_$rr.txt 2>&1
  n=$(grep -o "sertes [0-9]*" stress_${v}_${s}_$rr.txt | head -1 | cut -d' ' -f2); [ "$n" = 0 ] || bad "terhelés $v seed $s reset $rr: $n sértés"
done; done; done; ok "terhelés: ${H} óra x seedek ($SEEDS) x 3 reset-ok x 8 változat"

echo "== 8. Memória (napi heap-mérés app-lekérdezéssel, WiFi / MQTT kiesésekkel)"
DAYS=3; [ "$FULL" = 1 ] && DAYS=30
r=$(./sim_C3_true_true 63 $DAYS | tail -1); case "$r" in *"NEM NO"*) ok "$r";; *) bad "$r";; esac

echo "== 9. Többhetes valósághű szimuláció (áramszünetek ESP-újraindulással, DC / táp hibák, nyugtázás)"
WD=7; [ "$FULL" = 1 ] && WD=28
for v in C3_false_true S3_true_true C3_true_false; do
  ./runweek.sh ./sim_$v 101 $WD week_$v.st > week_$v.res 2>&1
  n=$(grep -o "sertes [0-9]*" week_$v.st.out | head -1 | cut -d' ' -f2); [ "$n" = 0 ] && ok "$v: $WD nap, 0 sértés" || bad "$v: $WD nap, $n sértés (week_$v.st.all)"
done
if [ "$FULL" = 1 ]; then
  ./runweek.sh ./sim_C3_true_true 404 55 week55.st N > week55.res 2>&1
  n=$(grep -o "sertes [0-9]*" week55.st.out | head -1 | cut -d' ' -f2); [ "$n" = 0 ] && ok "55 nap újraindulás nélkül (millis()-túlcsordulás), 0 sértés" || bad "55 nap: $n sértés"
fi

echo; [ $FAIL = 0 ] && echo "MINDEN TESZT RENDBEN" || echo "VAN HIBÁS TESZT (részletek fent és a tests/build mappában)"
exit $FAIL
