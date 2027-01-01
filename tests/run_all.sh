#!/bin/sh
# Az erősítő-bekapcsoló firmware tesztjei a gépen (ESP nélkül): fordítás, forgatókönyvek, terhelés, többhetes szimuláció.
# Használat:  tests/run_all.sh            (gyors; ideje: tests/README.md)
#             FULL=1 tests/run_all.sh     (teljes: 24 órás terhelés, 4 hetes és 55 napos szimuláció)
#             CPU=2 tests/run_all.sh      (egyszerre legfeljebb 2 feladat; alapból a processzormagok száma)
# Kell: g++ (C++17), sh, sed, xargs, md5sum.
set -u
T=$(cd "$(dirname "$0")" && pwd); ROOT=$(dirname "$T"); INO="$ROOT/erosito_bekapcs_trigg.ino"
B="$T/build"; mkdir -p "$B"; cd "$B" || exit 1
cp "$T/sim/sim.cpp" "$T/sim/week.inc" "$T/sim/mk32.sh" "$T/sim/runweek.sh" "$B/"
cp "$T/sim/test_secrets.h" "$B/secrets.h"; cp "$ROOT/icon_png.h" "$B/"
chmod +x mk32.sh runweek.sh
FULL=${FULL:-0}; FAIL=0; CPU=${CPU:-$(nproc 2>/dev/null || echo 2)}
ok()  { echo "  OK    $*"; }
bad() { echo "  HIBA  $*"; FAIL=1; }
eredmeny() { if [ -s "$1" ]; then while IFS= read -r x; do bad "$x"; done < "$1"; else ok "$2"; fi; }   # eredmeny HIBAFÁJL LEÍRÁS
sor() { xargs -P "$CPU" -I{} sh -c '{}'; }   # a bemenet minden sora egy parancs; egyszerre legfeljebb $CPU fut
hatter() { "$@" & i=$((i + 1)); [ $((i % CPU)) != 0 ] || wait; }   # függvény a háttérben, egyszerre legfeljebb $CPU
CXX="g++ -std=gnu++17"; command -v g++ > /dev/null || { bad "nincs g++"; exit 1; }

# A program elején lévő kapcsolók beállítása. Az .ino-ban bármelyik érték állhat (pl. AMP_PROTECTION false a kész készülékhez):
# a teszt mindig a kért változatot fordítja, és megáll, ha egy kapcsolót nem talál.
kapcs() {   # kapcs FÁJL SORELEJE ÉRTÉK
  sed -E "s/^($2)(true|false)/\1$3/" "$1" > cur.tmp && mv cur.tmp "$1"
  grep -Eq "^$2$3" "$1" || { echo "  HIBA  nem található az .ino-ban: $2 true / false" >&2; exit 1; }
}
mkino() {   # mkino FÁJL HOME_ASSISTANT AMP_PROTECTION [WIFI_OTA] [EVENT_LOG] [TEMP_SWITCH_NC] [MAINS_CHECK]
  cp "$INO" "$1"
  kapcs "$1" "#define HOME_ASSISTANT +" "$2"; kapcs "$1" "#define AMP_PROTECTION +" "$3"; kapcs "$1" "#define WIFI_OTA +" "${4:-true}"
  kapcs "$1" "#define EVENT_LOG +" "${5:-true}"; kapcs "$1" "#define TEMP_SWITCH_NC +" "${6:-true}"; kapcs "$1" "const bool +MAINS_CHECK += " "${7:-true}"
}
simelo() {   # simelo NÉV LAP kapcsolók...: a szimulátor forrása a d_NÉV mappában; a kimenet a fordítás parancsa
  o=$1; F=""; [ "$2" = S3 ] && F="-DSIM_S3"; shift 2; SIMEK="$SIMEK $o"
  rm -rf "d_$o" "$o"; mkdir "d_$o"; cp sim.cpp week.inc "d_$o/"; mkino "d_$o/cur.ino" "$@"; (cd "d_$o" && ../mk32.sh cur.ino)
  echo "$CXX -O2 -w $F -I../stub_mdns -I../stub -I. d_$o/sim.cpp -o $o 2> $o.err"
}
fut() {   # fut PROGRAM ESET: a teszt utolsó sorában RENDBEN kell legyen; csak a hibát írja ki
  r=$("./$1" $2 2>&1 | tail -1); case "$r" in *RENDBEN*) ;; *) echo "$1 $2: ${r:-nincs kimenet}";; esac
}
sertes() { grep -o "sertes [0-9]*" "$1" 2>/dev/null | head -1 | cut -d' ' -f2; }
VARS="C3_false_true C3_true_true S3_false_true S3_true_true C3_false_false C3_true_false S3_false_false S3_true_false"   # lap_HA_AMP

echo "== 1. Fordítás (C3 / S3 x HOME_ASSISTANT x AMP_PROTECTION x ESPmDNS van / nincs; WIFI_OTA x EVENT_LOG), -Wall -Wextra"
rm -f f_*
ellenor() {   # ellenor NÉV LAP PÓTLÁSOK: egy szintaktikai fordítás parancsa (f_NÉV.ino -> f_NÉV.txt)
  F=""; [ "$2" = S3 ] && F="-DSIM_S3"
  echo "$CXX -fsyntax-only -Wall -Wextra $F -x c++ -include Arduino.h $3 -I. f_$1.ino > f_$1.txt 2>&1 || echo error: a fordito hibaval lepett ki >> f_$1.txt"
}
for b in C3 S3; do for ha in false true; do
  for amp in true false; do for md in nincs van; do n="${b}_HA=${ha}_AMP=${amp}_mDNS=$md"; I=""; [ $md = van ] && I="-I../stub_mdns"
    mkino "f_$n.ino" $ha $amp; ellenor "$n" $b "$I -I../stub"; done; done
  for ota in true false; do for lg in true false; do n="${b}_HA=${ha}_OTA=${ota}_LOG=$lg"; mkino "f_$n.ino" $ha true $ota $lg; ellenor "$n" $b "-I../stub"; done; done
done; done > parancsok.txt
sor < parancsok.txt
[ "$(ls f_*.txt | wc -l)" -eq 32 ] || bad "nem futott le mind a 32 fordítás"
for f in f_*.txt; do n=$(grep -c 'error\|warning' "$f"); v=${f#f_}; v=${v%.txt}; if [ "$n" = 0 ]; then ok "$v"; else bad "$v: $n hiba / figyelmeztetés"; head -5 "$f"; fi; done

echo "== 2. Szimulátor fordítása (32 bites időtípusokkal, mint az ESP-n)"
SIMEK=""
{ for v in $VARS; do r=${v#*_}; simelo sim_$v ${v%%_*} ${r%_*} ${r#*_}; done
  simelo sim_csak_frissites C3 false true true false; simelo sim_csak_naplo C3 false true false true; simelo sim_nincs_szerviz C3 false true false false
  for ha in true false; do simelo sim_NO_HA=$ha C3 $ha true true true false; done                       # normálisan nyitott (NO) hőkapcsoló
  for amp in true false; do simelo sim_nincs_opto_AMP=$amp C3 false $amp true true true false; done     # MAINS_CHECK false: hálózatfigyelő optó nélkül
} > parancsok.txt
sor < parancsok.txt
for n in $SIMEK; do if [ -x "$n" ]; then ok "$n"; else bad "$n: nem fordul le"; head -5 "$n.err"; fi; done

echo "== 3. Alap-forgatókönyvek (19 db): a relék időzítése egyezik a várttal (lap_HA_AMP)"
alap() {
  for k in $(seq 1 19); do ./sim_$1 $k > alap_$1.tmp 2>&1
    echo "S$k: $(grep -o '\] >>> HW: RL1=. RL2=.\|^  \[ *[0-9.]*\] >>> HW' alap_$1.tmp | wc -l) $(grep -o '\[ *[0-9.]*\] >>> HW: RL1=. RL2=.' alap_$1.tmp | md5sum | cut -c1-8)"
  done > base_$1.txt; rm -f alap_$1.tmp
}
i=0; for v in $VARS; do hatter alap $v; done; wait
for v in $VARS; do d=$(diff "$T/sim/expected_baseline.txt" base_$v.txt | grep -c '^>'); [ "$d" = 0 ] && ok "$v" || bad "$v: $d eltérő forgatókönyv"; done

echo "== 4. Hálózat, weboldal, MQTT (20-28, Home Assistanttal)"
rm -f net_*
for v in C3_true_true S3_true_false; do for k in $(seq 20 28); do echo "./sim_$v $k > net_${v}_$k.txt 2>&1 || echo $v S$k: hibas kilepesi kod >> net_hiba.txt"; done; done | sor
eredmeny net_hiba.txt "C3_true_true, S3_true_false: S20-S28 lefutott (kimenet: tests/build/net_*.txt)"

echo "== 5. Célzott tesztek"
celzott() {
  for t in 62 "64 A" "64 B" "64 C" "64 D" "64 E" "64 F" "67 R" "67 H" 69 70 71 "71 R" "71 P" 72 73 "73 B" 74 \
           "75 S" "75 H" "75 M" "75 K" "75 N" "75 L" "75 O" "75 E" "75 R" "75 G1" "75 G2" "75 G3" "75 G4" "75 G5" "75 G6" "75 G7"; do fut sim_$1 "$t"; done > cel_$1.txt
  case $1 in *_true) for t in 65 66 67; do fut sim_$1 "$t"; done >> cel_$1.txt;; esac
}
i=0; for v in $VARS; do hatter celzott $v; done; wait
for v in $VARS; do
  case $v in *_true) k="hangszóróvédő, tápfigyelés, hűtőborda";; *) k="régi lábkiosztás (védelem nélkül)";; esac
  eredmeny cel_$v.txt "$v: sorozatos kiesés, memória-őr, mentett hiba, gomb, $k, frissítés / szerviz-AP, beállítások, MQTT, kézi KI"
done
for n in sim_csak_frissites sim_csak_naplo sim_nincs_szerviz; do fut $n 72 > cel_x.txt; eredmeny cel_x.txt "$n: szerviz-AP"; done
for ha in true false; do for t in 73 "73 B" 70; do fut sim_NO_HA=$ha "$t"; done > cel_x.txt; eredmeny cel_x.txt "NO hőkapcsolóval (TEMP_SWITCH_NC false) HA=$ha"; done
for amp in true false; do fut sim_nincs_opto_AMP=$amp "75 R" > cel_x.txt; eredmeny cel_x.txt "hálózatfigyelő optó nélkül (MAINS_CHECK false) AMP=$amp: lágyindítás"; done
sed -n '/IPCFG_PURE_BEGIN/,/IPCFG_PURE_END/p' "$INO" > ip_pure.inc
r="nem fordul le"; $CXX -O2 -w "$T/sim/iptest.cpp" -I. -o iptest && r=$(./iptest | tail -1)
case "$r" in *helyes*) ok "fix IP ellenőrzés: $r";; *) bad "fix IP: $r";; esac

echo "== 6-9. Hosszú futások (párhuzamosan)..."
H=1; SEEDS="11 22"; DAYS=3; WD=7; [ "$FULL" = 1 ] && { H=24; SEEDS="11 22 33 44 55"; DAYS=30; WD=28; }
rm -f tartos_* stress_* mem.txt week*st* week*.res
{ [ "$FULL" = 1 ] && echo "./runweek.sh ./sim_C3_true_true 404 55 week55.st N > week55.res 2>&1"   # a leghosszabbak elöl
  for v in C3_false_true S3_true_true C3_true_false; do echo "./runweek.sh ./sim_$v 101 $WD week_$v.st > week_$v.res 2>&1"; done
  echo "./sim_C3_true_true 63 $DAYS > mem.txt 2>&1"
  for m in 1 2 3; do echo "./sim_C3_false_true 61 $m > tartos_$m.txt 2>&1"; done
  for v in $VARS; do for rr in 1 2 7; do for s in $SEEDS; do echo "./sim_$v 60 $s $H $rr > stress_${v}_${s}_$rr.txt 2>&1"; done; done; done
} > parancsok.txt
sor < parancsok.txt

echo "== 6. Tartós hiba 24 óráig (NVS-írás, relékapcsolás)"
for m in 1 2 3; do r=$(grep '^begin\|^mod' tartos_$m.txt); [ -n "$r" ] && echo "  $r" || bad "tartós hiba $m: nincs eredmény"; done

echo "== 7. Terheléses teszt (véletlen ingerek, invariánsok ms-onként)"
for v in $VARS; do for rr in 1 2 7; do for s in $SEEDS; do
  n=$(sertes stress_${v}_${s}_$rr.txt); [ "$n" = 0 ] || echo "terhelés $v seed $s reset $rr: ${n:-?} sértés"
done; done; done > cel_x.txt; eredmeny cel_x.txt "terhelés: ${H} óra x seedek ($SEEDS) x 3 reset-ok x 8 változat"

echo "== 8. Memória (napi heap-mérés app-lekérdezéssel, WiFi / MQTT kiesésekkel)"
r=$(tail -1 mem.txt); case "$r" in *"NEM NO"*) ok "$r";; *) bad "$r";; esac

echo "== 9. Többhetes valósághű szimuláció (áramszünetek ESP-újraindulással, DC / táp hibák, nyugtázás)"
for v in C3_false_true S3_true_true C3_true_false; do
  n=$(sertes week_$v.st.out); [ "$n" = 0 ] && ok "$v: $WD nap, 0 sértés" || bad "$v: $WD nap, ${n:-?} sértés (week_$v.st.all)"
done
if [ "$FULL" = 1 ]; then
  n=$(sertes week55.st.out); [ "$n" = 0 ] && ok "55 nap újraindulás nélkül (millis()-túlcsordulás), 0 sértés" || bad "55 nap: ${n:-?} sértés"
fi

echo; [ $FAIL = 0 ] && echo "MINDEN TESZT RENDBEN" || echo "VAN HIBÁS TESZT (részletek fent és a tests/build mappában)"
exit $FAIL
