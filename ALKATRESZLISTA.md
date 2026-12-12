# Alkatrészlista – erősítő-bekapcsoló (`AMP_PROTECTION true`)

Az eddig megbeszéltek alapján: XIAO ESP32-C3 vagy ESP32-S3, H11AA4X optók (AC-bemenet), 24 V-os Zenerek, AM03-80 hőkapcsolók, Finder hangszórórelék, 9 V AC / 10 VA trafós táp. Ahol hestore-os linket adok, az ott ellenőrizve volt (ár / készlet változhat). A **meglévő** jelölésű alkatrészek a már működő áramkörödből jönnek; ezeknél az értéket a saját példányodhoz igazítsd.

Rövidítések: „0,6 W” = 0207-es fémréteg ellenállás; „ker.” = kerámia kondenzátor.

## 1. Táp: egyenirányítás, szűrés, 5 V az ESP-nek

```
 230 V ──[T 100 mA]── 9 V AC / 10 VA trafó ──┬── W04M ~
                                             └── W04M ~
 W04M + ──┬──────────┬─────────────────────── RELÉTÁP (+11…14 V DC, nem stabilizált)
          │          │                          → RL1, RL2, 2 × Finder tekercs, LED
       3300 µF     100 nF
        / 25 V      ker.
          │          │
          ├── SS14 ──┼──────────┬────────── ESP-TÁP (külön puffer)
          │   (D1)   │          │
          │       2200 µF     100 nF        TSR 1-2450:  Vin ── ESP-TÁP
          │        / 25 V      ker.                      GND ── GND
          │          │          │                        Vout ─┬─ 10 µF ── GND
 W04M − ──┴──────────┴──────────┴── GND (ESP)                  └─ SS14 (D2) ─→ XIAO 5V láb
```

**Külön puffer az ESP-nek:** a D1 dióda után saját 2200 µF-os kondenzátor táplálja a TSR-t. A relék be- és kikapcsolása (és a RELÉTÁP hullámossága) így nem húzza le az ESP tápját, mert a dióda nem engedi vissza az ESP pufferéből a relék felé az áramot. Hálózatkimaradáskor az ESP még kb. **40–90 ms**-ig fut ebből a pufferből (S3 WiFi-csúcsban ~0,19 A, C3-on kevesebb, 11 V-ról a TSR 6,5 V-os minimumáig): bőven elég, hogy a program a hálózatkiesést észlelje, a reléket elengedje és a statisztikát / naplót elmentse.

| Db | Alkatrész | Érték / típus | Hol kapható | Megjegyzés |
|---|---|---|---|---|
| 1 | Biztonsági trafó | 9 V AC, 10 VA | (meglévő) | primeren biztosítékkal |
| 1 | Biztosíték + tartó (primer) | T 100 mA, 5×20 mm | | a 10 VA-es trafó névleges primer árama ~43 mA; lomha a bekapcsolási áramlökés miatt |
| 1 | Hídegyenirányító | W04M (1,5 A / 400 V) | [hestore](https://www.hestore.hu/prod_10026527.html) | |
| 1 | Pufferkondenzátor (relék) | 3300 µF / 25 V elkó (105 °C) | | a relék ~0,3 A-es terhelésénél ~1 V hullámosság; a 25 V a terheletlen trafó (~14 V) miatt kell |
| 1 | Pufferkondenzátor (ESP, külön) | 2200 µF / 25 V elkó (105 °C) | | a D1 után; hálózatkimaradáskor ~40–90 ms üzem |
| 1 | Szűrőkondenzátor | 100 nF / 50 V ker. | | az ESP-puffer mellett |
| 1 | Szűrőkondenzátor | 100 nF / 50 V ker. | | a W04M kimenetén |
| 1 | 5 V-os kapcsolóüzemű stabilizátor | Traco TSR 1-2450 (5 V / 1 A, bemenet 6,5–36 V) | [hestore](https://www.hestore.hu/prod_10040721.html) | 7805-tel lábkompatibilis, nem melegszik (a 7805 S3 + WiFi mellett ~2 W-ot fűtene) |
| 2 | Kondenzátor | 10 µF / 25 V (ker. vagy elkó) | | a TSR bemenetén és kimenetén |
| 2 | Schottky dióda | SS14 (1 A / 40 V) vagy 1N5819 | [hestore (SS14)](https://www.hestore.hu/prod_10039694.html) | D1: a híd és az ESP-puffer közé (leválasztja a relék tápjától); D2: a TSR 5 V-ja és a XIAO 5V lába közé (USB-s programozáskor ne táplálja vissza a gépet; a XIAO-n ~4,7 V marad, ez bőven elég) |

**Áramigény (becslés):** 2 × Finder ~120 mA, RL1 + RL2 (meglévő) ~80–150 mA, ESP a TSR-en át ~50–160 mA (S3 WiFi-csúcsban), LED ~10 mA → összesen kb. **0,3–0,45 A DC**. A 10 VA / 9 V trafóból kondenzátoros szűrésnél kb. 0,6 A DC vehető ki: van tartalék.

## 2. ESP és közös részek

| Db | Alkatrész | Érték / típus | Megjegyzés |
|---|---|---|---|
| 1 | Vezérlő | Seeed XIAO ESP32-C3 **vagy** XIAO ESP32-S3 | S3-hoz a mellékelt külső antenna kötelező; C3-nál az antennás vég alatt ne legyen réz |
| 2 | Tüskesor / aljzat | 1 × 7 pólus, 2,54 mm | a XIAO cserélhető legyen |
| 1 | Kondenzátor | 10 µF + 100 nF a XIAO 3V3 / 5V lábánál | |

## 3. Relék és meghajtóik

| Db | Alkatrész | Érték / típus | Hol kapható | Megjegyzés |
|---|---|---|---|---|
| 2 | RL1 (hálózat), RL2 (NTC áthidalás) | (meglévő) | | 12 V-os tekercs a RELÉTÁP-ról |
| 1 | NTC | 30 Ω (meglévő) | | melegszik: hely körülötte, elkó ne legyen mellette |
| 2 | NPN tranzisztor | BC337 (TO-92) | | RL1 (D10), RL2 (D5) |
| 2 | Bázisellenállás | 1 kΩ, 0,6 W | | RL1, RL2 (≤ 150 mA tekercsáramig) |
| 2 | Lehúzó ellenállás | 10 kΩ, 0,6 W | | bázis → GND: reset alatt nem húznak be a relék |
| 2 | Szabadonfutó dióda | 1N4007 | | RL1, RL2 tekercsén |

A hangszórórelék és a DC-érzékelő külön, **relés panelen** vannak (lásd 3a).

## 3a. Relés panel: hangszórórelék és DC-érzékelő (végleges)

A két csatorna hangszórórelé-kapcsolása és a Thiele-tagok mellett. Az ESP-panellel egy 4 pólusú kábel köti össze. **Szakadásbiztos:** a kábel bármely erének szakadásakor (vagy kihúzott csatlakozónál) a hangszórórelék elengednek, ill. nem húznak be; DC a kimeneten a reléket **hardveresen** is azonnal elengedi (az ESP-től függetlenül), és az ESP is jelzi (D0 LOW → mentett súlyos hiba, RL1 KI).

```
 Relés panel                                                       4 pólusú csatlakozó
  +12V (1) ──┬── Finder L tekercs ─┐   (1N4007 mindkét tekercsen)
             └── Finder R tekercs ─┤
                                   D
                    Q_a IRLU024N G ──[100 Ω]──┬── (3) HANGSZÓRÓ BE ◄── ESP D7 ──[1k]
                                   S          └─[100k]── GND
                                   D
                    Q_b IRLU024N G ───────────┬── (4) DC-JEL ──► ESP D0 (47k felhúzó a 3V3-ra, 100 nF a GND-re)
                                   S          ├─[1M]── GND
                                   │          ├─[10 nF]── GND   (opcionális)
                                   │          └── H11AA4X (bal, jobb) 5. láb (kollektor)
  GND (2) ─────────────────────────┴───────────── H11AA4X (bal, jobb) 4. láb (emitter)

 DC-érzékelő, csatornánként:
  erősítő kimenet ──[10k]──┬── (+)220µF(−)──(−)220µF(+) ──┬── erősítő hangszóróföld
                           └────── H11AA4X 1–2 (LED-pár) ──┘
  H11AA4X 3. és 6. láb (bázis): szabadon
```

| Db | Alkatrész | Érték / típus | Hol kapható | Megjegyzés |
|---|---|---|---|---|
| 2 | Hangszórórelé | Finder 40.52.9.012.0000 (12 V DC, 8 A, DPDT) | | csatornánként egy, a két érintkező sorban; elengedve a hangszóró a földre zár |
| 2 | Szabadonfutó dióda | 1N4007 | | a két Finder tekercsén |
| 2 | Biztosíték + tartó | T 4 A, 5×20 mm, lomha | | a Finder 22-es lába és az **erősítő** hangszóróföldje közé |
| 2 | Logikai szintű N-MOSFET | IRLU024NPBF (I-Pak: 1 G, 2 D, 3 S, fül = D) | [hestore](https://www.hestore.hu/prod_10046419.html) | Q_a (D7 vezérli), Q_b (a DC-jel vezérli); U<sub>GS(th)</sub> 1,0–2,0 V; a fülek ne érjenek egymáshoz / a GND-hez |
| 1 | Kapuellenállás | 100 Ω | | Q_a kapuja és a csatlakozó 3. lába között |
| 1 | Kapu-lehúzó | 100 kΩ | | Q_a kapu → GND: szakadt vezérlésnél KI |
| 1 | Kapu-lehúzó | 1 MΩ | | Q_b kapu → GND: szakadt DC-jelnél KI; a 47k felhúzóval ~3,15 V (a C3 indulásához HIGH) |
| 1 | Kondenzátor (opcionális) | 10 nF kerámia | | Q_b kapu → GND: a kábel relés panel felőli végén is szűri a zavartüskéket; a hardveres leválasztást csak néhány µs-mal lassítja |
| 2 | Optocsatoló | H11AA4X | [hestore](https://www.hestore.hu/prod_10052412.html) | csatornánként egy; kimenetek közösítve; **bázis (6. láb) szabadon** |
| 2 | Soros ellenállás | 10 kΩ, 0,6 W | | erősítő kimenet → optó LED; 36 V-os hibánál 0,13 W |
| 4 | Kondenzátor | 220 µF / 25 V elkó | | csatornánként 2 db szembekötve (≈ 110 µF bipoláris), a LED-párral párhuzamosan; τ ≈ 1,1 s |
| 1 | Csatlakozó (panel) | JT-A1250WV-4P (1,25 mm, 4 pólus) | [hestore](https://www.hestore.hu/prod_10035291.html) | 1 = +12 V, 2 = GND, 3 = hangszóró be (D7), 4 = DC-jel (D0); az ESP-panelen is egy |
| 1 | Kábel | 4 pólusú ház (JT-A1250H-4P) + krimpelt érintkezők, vagy szerelt kábel | | ~10 cm |

**ESP-panel oldalon:** D7 → **1 kΩ** → csatlakozó 3; D0: **47 kΩ** felhúzó a 3V3-ra és **100 nF** a GND-re (a hangszórórelék korábbi BC337 / 470 Ω / 10k meghajtója elmarad: a relés panelen a Q_a kapcsol).

**DC-érzékelő méretezése** (H11AA4X, 10k + 110 µF): DC-küszöb tipikusan ~2 V, legrosszabb esetben ~3 V; 36 V-os (tápra ragadt LM3886) hibánál ~29 ms alatt jelez, a program 20 ms-os szűrésével és a relé elengedésével együtt ~55–60 ms; 20 Hz-es teljes kivezérlésű zenére nem jelez (5 Hz-es, teljes kivezérlésű infrahangra már kiold).

## 3b. Elektronikus biztosíték az erősítők ±36 V-os tápján (4 ág)

Diszkrét, reteszelő (tirisztoros) e-fuse ágonként: a puffer kondenzátorok **után**, az erősítőpanel **előtt**. ~8 A fölött mikroszekundumok alatt lezár és lezárva marad, amíg a táp el nem tűnik (RL1 KI → a kondenzátorok kisülnek → a retesz feloldódik). A tápfigyelés optói az e-fuse **után** figyelnek: leoldáskor „nincs táp” mentett hiba, a hangszórók és az RL1 KI (a firmware nem változik). Tartalék, hagyományos biztosíték ágonként marad (az e-fuse előtt).

```
 +36 V-os ág (P-MOSFET):
 +36 V (puffer) ──┬──[Rs: 2 × 0,15 Ω ∥ = 0,075 Ω]──┬── S  IRF4905  D ──→ erősítő +V
                  │                                │        G
                  │   ┌──[1k]──────────────────────┘        │
                  E   B  2N3906 (PNP)                       │
                  │   ├──[10 nF]── E                        │
                  │   C ──┬──[10k]── gate-csomópont         │
                  │       └── B  BC546 (NPN)                │
                  │           C ── a 2N3906 bázisára        │
                  │           E ── gate-csomópont ──[100 Ω]─┘
       gate-csomópont ──[47k]── GND
       1N4744A (15 V Zener) és 100 nF: a gate-csomópont és az IRF4905 source-a között (Zener katódja a source-on)

 −36 V-os ág (N-MOSFET, tükrözve):
 −36 V (puffer) ──┬──[Rs: 0,075 Ω]──┬── S  IRF540N  D ──→ erősítő −V
                  E                 │        G
          BC546 (NPN): B ──[1k]─────┘ (source); B–E: 10 nF
                  C ──┬──[10k]── gate-csomópont
                      └── B  2N3906 (PNP): C → a BC546 bázisára, E → gate-csomópont ──[100 Ω]── G
       gate-csomópont ──[47k]── GND
       1N4744A és 100 nF: a gate-csomópont és az IRF540N source-a között (Zener katódja a gate-csomóponton)
```


| Db | Alkatrész | Érték / típus | Hol kapható | Megjegyzés |
|---|---|---|---|---|
| 2 | P-MOSFET | IRF4905 (55 V, 0,02 Ω, TO-220) | [hestore](https://www.hestore.hu/prod_10026796.html) | +36 V-os ágak |
| 2 | N-MOSFET | IRF540N (100 V, 0,044 Ω, TO-220) | [hestore](https://www.hestore.hu/prod_10021009.html) | −36 V-os ágak |
| 8 | Sönt | 0,15 Ω / 2 W huzalellenállás | [hestore](https://www.hestore.hu/prod_10025323.html) | ágonként 2 párhuzamosan = 0,075 Ω → kioldás ~8 A (7,3–8,7 A) |
| 4 | PNP tranzisztor | 2N3906 (40 V) | [hestore](https://www.hestore.hu/prod_10042769.html) | |
| 4 | NPN tranzisztor | BC546B (65 V) | [hestore](https://www.hestore.hu/prod_10045828.html) | |
| 4 | Zener dióda | 1N4744A (15 V, 1 W) | [hestore](https://www.hestore.hu/prod_10041169.html) | U<sub>GS</sub> korlátozás (a MOSFET-ek max. ±20 V) |
| 4 | Kondenzátor | **100 nF / 50 V kerámia (X7R)** | | gate–source: lágyindítás (τ ≈ 5 ms) és zavarvédelem |
| 4 | Kondenzátor | 10 nF kerámia | | érzékelő tranzisztor B–E: ~10 µs zajszűrés |
| 4 | Ellenállás | 1 kΩ | | sönt → érzékelő tranzisztor bázisa |
| 8 | Ellenállás | 10 kΩ | | tirisztorpár B–E ellenállásai (tartóáram, zavarvédelem) |
| 4 | Ellenállás | 47 kΩ, 0,6 W | | gate-csomópont → GND (a Zener árama ~0,45 mA) |
| 4 | Ellenállás | 100 Ω | | gate-ellenállás |
| 4 | Tartalék biztosíték + tartó | T 6,3 A, 5×20 mm | | ágonként, az e-fuse előtt (ha a MOSFET zárlatosra hibásodna) |

- **Veszteség:** ~2 A-es átlagáramnál a MOSFET-en és a söntön tized wattok → hűtőborda nem kell. A MOSFET füle drain-potenciálon van.
- **Első próba laborban:** labortápról és terhelőellenállással (rövidzár, 8 A körüli terhelés), csak utána az erősítőkre. A kioldási áram példánytól és hőmérséklettől ±10–15%-kal eltérhet.

## 4. Optós bemenetek (8 × H11AA4X)

H11AA4X ([hestore](https://www.hestore.hu/prod_10052412.html), DIP-6, CTR ≥ 100% @ 10 mA). Bekötés mind a 8 helyen: **1–2** LED-pár (polaritás nélkül), **3** nincs bekötve, **4** emitter → ESP GND, **5** kollektor → ESP láb, **6** (bázis): a DC-érzékelőnél **szabadon**, a többinél 1 MΩ-mal a 4-re.

| Db | Alkatrész | Érték / típus | Megjegyzés |
|---|---|---|---|
| 8 | Optocsatoló | H11AA4X | 2 DC-érzékelő (a relés panelen, 3a), 4 tápfigyelés, 1 hálózatfigyelés, 1 trigger |
| 6 | Ellenállás | 1 MΩ | 6. láb (bázis) → 4. láb (emitter), zavarvédelem: tápfigyelés (4), hálózat (1), trigger (1); a DC-érzékelőn **nem** (csökkentené az érzékenységét) |
| 8 | Foglalat (opcionális) | DIP-6 | |

### 4a. DC-érzékelő (hangszóróvédő), D0

A relés panelen van (lásd **3a**); az ESP-panelen csak a D0 47 kΩ-os felhúzója és 100 nF-os szűrője.

### 4b. Erősítő-tápfigyelés, D2 (bal) és D6 (jobb)

| Db | Alkatrész | Érték / típus | Hol kapható | Megjegyzés |
|---|---|---|---|---|
| 4 | Zener dióda | 1N4749A (24 V, 1 W) | [hestore](https://www.hestore.hu/prod_10045987.html) | + ág: katód a +36 V felé; − ág: anód a −36 V felé |
| 4 | Soros ellenállás | 2,2 kΩ, 0,6 W | | ~5 mA LED-áram, max. ~0,1 W |
| 2 | Felhúzó | 47 kΩ, 0,6 W | | 3V3 → D2, 3V3 → D6 |
| 2 | Szűrő | 100 nF ker. | | D2 → GND, D6 → GND |
| 1 | Soros ellenállás | 1 kΩ | | a D6 (UART TX) és az optók közé |

### 4c. Hálózatfigyelés (RL1 kimenete), D4 – a DB106 híd elhagyható

| Db | Alkatrész | Érték / típus | Megjegyzés |
|---|---|---|---|
| 3 | Soros ellenállás | 43 kΩ, 0,6 W (≥ 200 V üzemi feszültség) | RL1 kimenet (L) → 43k → 43k → optó 1; optó 2 → 43k → N; ~1,8 mA, ellenállásonként ~0,14 W |
| 1 | Felhúzó | 43 kΩ | 3V3 → D4 |
| – | Leválasztás | | a 230 V-os rész és a 3,3 V között ≥ 6 mm, az optó alatt marás |

### 4d. Trigger (12 V), D3

| Db | Alkatrész | Érték / típus | Megjegyzés |
|---|---|---|---|
| 1 | Soros ellenállás | 2,2 kΩ, 0,6 W | 12 V-on ~5 mA; a trigger polaritása mindegy |
| 1 | Felhúzó | 10 kΩ | 3V3 → D3 |

## 5. Hűtőborda-hőkapcsoló, D8

| Db | Alkatrész | Érték / típus | Hol kapható | Megjegyzés |
|---|---|---|---|---|
| 2 | Bimetál hőkapcsoló | TOMIC AM03-80 (NC, 80 °C nyit / 65 °C zár) | [hestore](https://www.hestore.hu/prod_10032241.html) | bal és jobb bordán, sorba kötve; `TEMP_SWITCH_NC true` |
| 1 | Felhúzó | 10 kΩ | | 3V3 → D8 |
| 1 | Szűrő | 100 nF ker. | | D8 → GND |
| 1 | Csatlakozó | 2 pólusú, lehúzható | | C3-on a kézi letöltő módhoz le kell húzni |

## 6. Kezelőszervek

| Db | Alkatrész | Érték / típus | Megjegyzés |
|---|---|---|---|
| 1 | Nyomógomb | (meglévő) | D9 → GND |
| 1 | Felhúzó (ajánlott) | 10 kΩ + 100 nF | 3V3 → D9, a programban belső felhúzó is van |
| 1 | LED | (meglévő) | |
| 1 | LED-tranzisztor | BC337 vagy BC547 | D1, 4,7 kΩ bázisellenállás, 10 kΩ lehúzó |
| 1 | LED-ellenállás | ~1 kΩ a RELÉTÁP-ról (≈ 10 mA) | a LED-hez igazítsd |

## 7. Csatlakozók

| Db | Mire | Javaslat |
|---|---|---|
| 1 | 230 V be + RL1 kimenet (trafó felé), N | csavaros, 5,08 / 7,5 mm, hálózati besorolású |
| 1 | 9 V AC | csavaros 2 pólus |
| 4 | Hangszóró: erősítő kimenet be (bal / jobb), hangszóró ki (bal / jobb) | csavaros, nagy áramú (≥ 10 A), a relés panelen |
| 2 | Hangszóróföld (bal / jobb) | csavaros (a relés panelen) |
| 2 | ESP-panel ↔ relés panel | JT-A1250WV-4P (lásd 3a) |
| 2 | Erősítő-tápfigyelés (bal / jobb: +36 V, föld, −36 V) | 3 pólusú csavaros |
| 1 | Trigger 12 V | 2 pólus (vagy 3,5 mm jack) |
| 1 | Gomb, LED | 4 pólusú tüskesor / JST |
| 1 | Hőkapcsoló | 2 pólus, lehúzható |

## 8. Ellenállás- és kondenzátor-összesítő

| Érték | Db |
|---|---|
| 0,15 Ω / 2 W huzal | 8 (e-fuse söntök) |
| 100 Ω | 1 (Q_a kapu, relés panel) + 4 (e-fuse gate) |
| 1 kΩ | 3 (RL1, RL2 bázis; D6 soros) + 1 (LED) + 1 (D7 soros) + 4 (e-fuse) |
| 2,2 kΩ | 5 (4 tápfigyelés, 1 trigger) |
| 4,7 kΩ | 1 (LED-tranzisztor bázis) |
| 10 kΩ | 2 (RL1, RL2 lehúzó) + 1 (LED lehúzó) + 3 (D3, D8, D9 felhúzó) + 2 (DC-érzékelő, relés panel) + 8 (e-fuse) |
| 100 kΩ | 1 (Q_a kapu-lehúzó) |
| 43 kΩ (0,6 W, ≥ 200 V) | 4 (3 hálózat, 1 felhúzó) |
| 47 kΩ | 3 (D0, D2, D6) + 4 (e-fuse gate, 0,6 W) |
| 1 MΩ | 6 (optó bázisok) + 1 (Q_b kapu-lehúzó) |
| 100 nF ker. | ~9 (D0, D2, D6, D8, D9, W04M, ESP-puffer, XIAO) + 4 (e-fuse gate–source, 50 V X7R) |
| 10 nF ker. | 4 (e-fuse) + 1 (Q_b kapu, opcionális) |
| 10 µF | 3 (TSR be / ki, XIAO) |
| 220 µF / 25 V | 4 (DC-érzékelő, páronként szembekötve) |
| 3300 µF / 25 V | 1 (relék) |
| 2200 µF / 25 V | 1 (ESP, külön puffer) |

## Megjegyzések a NyÁK-hoz

- **Földek:** az ESP GND és az erősítők hangszóróföldje **nincs összekötve**; csak az optókon és a relé-érintkezőkön át „találkoznak”.
- **Hálózati rész:** ≥ 6 mm távolság (marással), vastag pályák, csavaros csatlakozók.
- **Hangszóró-pályák:** ≥ 3 mm széles (vagy kétoldalt), a relék a csatlakozóhoz közel.
- **Első bekapcsolás:** ágankénti ellenőrzés (tápfigyelés: egy ág megszakítása → „nincs táp”; DC-érzékelő: 9 V-os elem a 10k-n át, mindkét polaritással → a hangszórórelék azonnal elengednek és DC-hiba, utána gombbal nyugtázni, a trigger figyelést visszakapcsolni; a 4 pólusú kábel kihúzása → a hangszórórelék elengednek).
- **Relés panel:** a két IRLU024N fülét (drain) ne kösd a GND-hez, és ne érjenek egymáshoz.
