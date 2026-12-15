# Alkatrészlista – erősítő-bekapcsoló (`AMP_PROTECTION true`)

Az eddig megbeszéltek alapján: XIAO ESP32-C3 vagy ESP32-S3, H11AA4X optók (AC-bemenet), 24 V-os Zenerek, AM03-80 hőkapcsolók, Finder hangszórórelék, 9 V AC / 10 VA trafós táp. Ahol hestore-os linket adok, az ott ellenőrizve volt (ár / készlet változhat). A **meglévő** jelölésű alkatrészek a már működő áramkörödből jönnek; ezeknél az értéket a saját példányodhoz igazítsd.

Rövidítések: „0,6 W” = 0207-es fémréteg ellenállás; „ker.” = kerámia kondenzátor.

## 1. Táp: egyenirányítás, szűrés, 5 V az ESP-nek

```
 230 V ──[T 100 mA]── 9 V AC / 10 VA trafó ──┬── W04M ~
                                             └── W04M ~
 W04M + ──┬────────────┬────────────┬──────────── RELÉTÁP (+11…14 V DC, nem stabilizált)
          │            │            │                → RL1, RL2, 2 × Finder tekercs, LED
     3300 µF (C1)  100 nF (C2)   1N5819 (D1)
        / 25 V        ker.          ▼
          │            │            ├──────────── ESP-TÁP (külön puffer) ── TSR 1-2450 Vin
          │            │            │                                      TSR GND ── GND
          │            │       2200 µF (C3)                                TSR Vout ── 1N5819 (D2) ─┬─→ XIAO 5V láb
          │            │          / 25 V                                                            │
          │            │            │                                                         10 µF (C4)
 W04M − ──┴────────────┴────────────┴─── GND (ESP) ─────────────────────────────────────────────────┘
```

**Külön puffer az ESP-nek:** a D1 dióda után saját 2200 µF-os kondenzátor táplálja a TSR-t. A relék be- és kikapcsolása (és a RELÉTÁP hullámossága) így nem húzza le az ESP tápját, mert a dióda nem engedi vissza az ESP pufferéből a relék felé az áramot. Hálózatkimaradáskor az ESP még kb. **40–90 ms**-ig fut ebből a pufferből (S3 WiFi-csúcsban ~0,19 A, C3-on kevesebb, 11 V-ról a TSR 6,5 V-os minimumáig): bőven elég, hogy a program a hálózatkiesést észlelje, a reléket elengedje és a statisztikát / naplót elmentse.

| Db | Alkatrész | Érték / típus | Hol kapható | Megjegyzés |
|---|---|---|---|---|
| 1 | Biztonsági trafó | 9 V AC, 10 VA | (meglévő) | primeren biztosítékkal |
| 1 | Biztosíték + tartó (primer) | T 100 mA, 5×20 mm | | a 10 VA-es trafó névleges primer árama ~43 mA; lomha a bekapcsolási áramlökés miatt |
| 1 | Hídegyenirányító | W04M (1,5 A / 400 V) | [hestore](https://www.hestore.hu/prod_10026527.html) | |
| 1 | Pufferkondenzátor (relék) | 3300 µF / 25 V elkó (105 °C) | | a relék ~0,3 A-es terhelésénél ~1 V hullámosság; a 25 V a terheletlen trafó (~14 V) miatt kell |
| 1 | Szűrőkondenzátor | 100 nF / 50 V ker. | | C2, a C1 mellett (a W04M kimenetén) |
| 1 | Pufferkondenzátor (ESP, külön) | 2200 µF / 25 V elkó (105 °C) | | a D1 után, a TSR-hez közel (pár cm-en belül); hálózatkimaradáskor ~40–90 ms üzem |
| 1 | 5 V-os kapcsolóüzemű stabilizátor | Traco TSR 1-2450 (5 V / 1 A, bemenet 6,5–36 V) | [hestore](https://www.hestore.hu/prod_10040721.html) | 7805-tel lábkompatibilis, nem melegszik (a 7805 S3 + WiFi mellett ~2 W-ot fűtene) |
| 1 | Kondenzátor | 10 µF / 25 V (ker. vagy elkó) | | a D2 után, a XIAO 5V lábánál |
| 2 | Schottky dióda | 1N5819 (1 A / 40 V, DO-41, furatszerelt) | | D1: a híd és az ESP-puffer közé (leválasztja a relék tápjától); D2: a TSR 5 V-ja és a XIAO 5V lába közé (USB-s programozáskor ne táplálja vissza a gépet; a XIAO-n ~4,7 V marad, ez bőven elég) |

**Miért csak ennyi kondenzátor:** a C2 (100 nF) a nagy elkó mellett a gyors zavarokat szűri. A TSR 1-2450 adatlapja külső bemeneti kondenzátort csak 32 V fölötti bemenetnél ír elő (a modulban van bemeneti szűrő), itt a 2200 µF úgyis mellette van; a XIAO-n vannak saját kondenzátorok. A két Schottky dióda kell: a D1 nélkül hálózatkimaradáskor a relétekercsek az ESP pufferét is lemerítenék, a D2-t a Seeed előírja, ha az 5V lábat külső forrás táplálja (USB-s csatlakozáskor ne legyen visszatáplálás).

**Áramigény (becslés):** 2 × Finder ~120 mA, RL1 + RL2 (meglévő) ~80–150 mA, ESP a TSR-en át ~50–160 mA (S3 WiFi-csúcsban), LED ~10 mA → összesen kb. **0,3–0,45 A DC**. A 10 VA / 9 V trafóból kondenzátoros szűrésnél kb. 0,6 A DC vehető ki: van tartalék.

## 2. ESP és közös részek

| Db | Alkatrész | Érték / típus | Megjegyzés |
|---|---|---|---|
| 1 | Vezérlő | Seeed XIAO ESP32-C3 **vagy** XIAO ESP32-S3 | S3-hoz a mellékelt külső antenna kötelező; C3-nál az antennás vég alatt ne legyen réz |
| 2 | Tüskesor / aljzat | 1 × 7 pólus, 2,54 mm | a XIAO cserélhető legyen |
| 1 | Kondenzátor | 100 nF ker. | C5, a XIAO 3V3 lábánál a GND-re (a panelen futó 3V3 vezeték szűrése; a felhúzók < 1 mA-t vesznek fel) |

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

A két csatorna hangszórórelé-kapcsolása és a Thiele-tagok mellett. Az ESP-panellel egy 4 pólusú kábel köti össze. **Szakadásbiztos:** a kábel bármely erének szakadásakor (vagy kihúzott csatlakozónál) a hangszórórelék elengednek, ill. nem húznak be; DC a kimeneten a reléket **hardveresen** is azonnal elengedi (az ESP-től függetlenül), tartós DC után pedig a DC-retesz kint is tartja őket, és az ESP is jelzi (D0 LOW → mentett súlyos hiba, RL1 KI).

```
 Relés panel                                                       4 pólusú csatlakozó
  +12V (1) ──┬── Finder L tekercs ─┐   (tekercsenként 1N4007 + 330 Ω sorban, a tekerccsel párhuzamosan)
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

 DC-retesz (N3 = a 3. ér csomópontja, a Q_a 100 Ω-os kapuellenállása előtt):
  N3 ──┬──────────┬──────────── E  Q_d 2N3906 (PNP)
       │          │             B ── X
      1M       680 nF           C ── Y
       └────┬─────┘
            X ──────────────────── C  Q_c BC546B (NPN)
            │                      B ── Y
            │                      E ── GND
          220k
            │
         1N4148 (anód X felől, katód a DC-jelre = Q_b kapu, 4. ér)
  Y ──[10k]── GND,  Y ──[10 nF]── GND
  DC-jel (4. ér) ── 1N4148 (anód) ─(katód)── C  Q_e BC546B,  B ── Y,  E ── GND
                    (reteszelve a DC-jelet is LOW-ra húzza: az ESP biztosan látja)
```

| Db | Alkatrész | Érték / típus | Hol kapható | Megjegyzés |
|---|---|---|---|---|
| 2 | Hangszórórelé | Finder 40.52.9.012.0000 (12 V DC, 8 A, DPDT) | | csatornánként egy, a két érintkező sorban; elengedve a hangszóró a földre zár |
| 2 | Szabadonfutó dióda | 1N4007 | | a két Finder tekercsén, egy-egy 330 Ω-mal sorban (katód a +12 V felé) |
| 2 | Kioltó ellenállás | 330 Ω, 0,6 W | | a dióddal sorban: gyorsabb relé-elengedés (≈ 2,5× gyorsabb tekercsáram-lecsengés), a drainen max. ≈ 36 V (IRLU024N: 55 V). Finder 40.52.9.012: 220 Ω, 55 mA |
| 2 | Logikai szintű N-MOSFET | IRLU024NPBF (I-Pak: 1 G, 2 D, 3 S, fül = D) | [hestore](https://www.hestore.hu/prod_10046419.html) | Q_a (D7 vezérli), Q_b (a DC-jel vezérli); U<sub>GS(th)</sub> 1,0–2,0 V; a fülek ne érjenek egymáshoz / a GND-hez |
| 1 | Kapuellenállás | 100 Ω | | Q_a kapuja és a csatlakozó 3. lába között |
| 1 | Kapu-lehúzó | 100 kΩ | | Q_a kapu → GND: szakadt vezérlésnél KI |
| 1 | Kapu-lehúzó | 1 MΩ | | Q_b kapu → GND: szakadt DC-jelnél KI; a 47k felhúzóval ~3,15 V (a C3 indulásához HIGH) |
| 1 | Kondenzátor (opcionális) | 10 nF kerámia | | Q_b kapu → GND: a kábel relés panel felőli végén is szűri a zavartüskéket; a hardveres leválasztást csak néhány µs-mal lassítja |
| 2 | Optocsatoló | H11AA4X | [hestore](https://www.hestore.hu/prod_10052412.html) | csatornánként egy; kimenetek közösítve; **bázis (6. láb) szabadon** |
| 2 | Soros ellenállás | 10 kΩ, 0,6 W | | erősítő kimenet → optó LED; 36 V-os hibánál 0,13 W |
| 4 | Kondenzátor | 220 µF / 25 V elkó | | csatornánként 2 db szembekötve (≈ 110 µF bipoláris), a LED-párral párhuzamosan; τ ≈ 1,1 s |
| 1 | PNP tranzisztor | 2N3906 | | DC-retesz Q_d: emitter N3 (3. ér csomópontja), bázis X, kollektor Y |
| 1 | NPN tranzisztor | BC546B | | DC-retesz Q_c: kollektor X, bázis Y, emitter GND |
| 1 | Dióda | 1N4148 | | DC-retesz indítás: anód a 220k felől, katód a DC-jelre (Q_b kapu) |
| 1 | NPN tranzisztor | BC546B | | DC-retesz Q_e: bázis Y, emitter GND, kollektor → 1N4148 → DC-jel: reteszelve a DC-jelet is LOW-ra húzza |
| 1 | Dióda | 1N4148 | | DC-retesz: anód a DC-jel (4. ér), katód a Q_e kollektora |
| 1 | Ellenállás | 1 MΩ | | DC-retesz: Q_d bázis–emitter (N3–X) |
| 1 | Kondenzátor | 680 nF, X7R kerámia vagy fólia, ≥ 10 V | | DC-retesz: Q_d bázis–emitter (N3–X); ez adja a ~25–45 ms-os késleltetést, és a Q_b kikapcsolási tranziense sem billenti be |
| 1 | Ellenállás | 220 kΩ | | DC-retesz: X → 1N4148 → DC-jel |
| 1 | Ellenállás | 10 kΩ | | DC-retesz: Q_c bázis-lehúzó (Y–GND) |
| 1 | Kondenzátor | 10 nF kerámia | | DC-retesz: Q_c bázis (Y–GND), zavarszűrés |
| 1 | Csatlakozó (panel) | JT-A1250WV-4P (1,25 mm, 4 pólus) | [hestore](https://www.hestore.hu/prod_10035291.html) | 1 = +12 V, 2 = GND, 3 = hangszóró be (D7), 4 = DC-jel (D0); az ESP-panelen is egy |
| 1 | Kábel | 4 pólusú ház (JT-A1250H-4P) + krimpelt érintkezők, vagy szerelt kábel | | ~10 cm |

**ESP-panel oldalon:** D7 → **1 kΩ** → csatlakozó 3; D0: **47 kΩ** felhúzó a 3V3-ra és **100 nF** a GND-re (a hangszórórelék korábbi BC337 / 470 Ω / 10k meghajtója elmarad: a relés panelen a Q_a kapcsol).

**DC-retesz:** a Q_b DC-nél azonnal bont; ha a DC ~25–45 ms-nál tovább tart (0–70 °C), a retesz a Q_a kapuját ~0,75 V-ra húzza, és a relék a DC megszűnése után is kint maradnak (lefagyott ESP mellett is). Feloldás: a D7 LOW-ra megy (kikapcsolás–bekapcsolás, áramtalanítás, ESP-újraindulás). Reteszelve a Q_e a DC-jelet is LOW-ra húzza (~0,35–0,55 V), így az ESP minden reteszelést DC-hibaként lát (nincs csendes elnémulás); a D7 LOW-ra a DC-jel ~7 ms alatt felszabadul, a C3 indulását nem zavarja. 20 ms-nál rövidebb zavarra nem reteszel. Részletek: README, Hangszóróvédő.

**DC-érzékelő méretezése** (H11AA4X, 10k + 110 µF): DC-küszöb ~1,8–2,0 V (H11AA4 legkisebb CTR-jével, 0–70 °C); 36 V-os (tápra ragadt LM3886) hibánál ~33 ms alatt jelez (a Q_b ugyanekkor elenged), a program 20 ms-os szűrésével ~55 ms; 7 Hz-ig a teljes kivezérlésű jelre nem jelez (5 Hz-es, teljes kivezérlésű infrahangra már kiold). Szimulációval ellenőrizve (README).

## 3b. Biztosítékok az erősítők ±36 V-os tápján (4 ág)

Ágonként egy lomha olvadóbiztosíték: a pufferkondenzátorok **után**, az erősítőpanel **előtt**. Az erősítőpanel saját kondenzátorai (1000 µF + 22 µF + 4,7 µF ágonként) a helyükön maradnak. A tápfigyelés optói a biztosíték **után** figyelnek (kiolvadáskor „nincs táp” mentett hiba, hangszórók és RL1 KI; a firmware nem változik).

| Db | Alkatrész | Érték / típus | Hol kapható | Megjegyzés |
|---|---|---|---|---|
| 4 | Biztosíték | ESKA 5×20 T 3,15 A (lomha, üveg, 250 V AC, 35 A megszakítóképesség) | [hestore](https://www.hestore.hu/prod_10023715.html) | ágonként; feszültségesés max. 100 mV névleges áramon. Néhány tartalék is legyen. Kerámia, 1500 A megszakítóképességű változat: Optifuse TCD-3.15A ([hestore](https://www.hestore.hu/prod_10052270.html)). 4 Ω-os hangfalhoz T 4 A: ESKA 522.523 ([hestore](https://www.hestore.hu/prod_10023716.html)) |
| 4 | Biztosítéktartó | PROFFUSE ZH32, fedeles, 5×20 mm, 6 A, 250 V, 20 mΩ | [hestore](https://www.hestore.hu/prod_10050328.html) | a lábkiosztást és a furatméretet a NyÁK-terv előtt egy példányon ellenőrizd |

- 8 Ω-on teljes kivezérlésnél ágonként ~1,4 A az átlagáram; a lomha biztosíték kibírja az 1000 µF bekapcsolási töltőáramát. A Finder 22-es ágában nincs külön biztosíték: oda csak elengedéskori ív esetén jutna áram, azt ez a biztosíték (és az LM3886 áramkorlátja) korlátozza.
- A biztosíték ellenállása tipikusan 20–40 mΩ (gyártói adatlap): a hangra nincs hallható hatása.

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
| 2 | Csatlakozó (panel) | JT-A1250WV-3P (1,25 mm, 3 pólus) | [hestore](https://www.hestore.hu/prod_10035179.html) | tápfigyelő panel ↔ ESP-panel (J2): 1 = bal táp OK (D2), 2 = GND, 3 = jobb táp OK (D6); mindkét panelen egy |
| 1 | Kábel | 3 pólusú ház (a JT-A1250WV-3P-hez illő 1,25 mm-es) + krimpelt érintkezők, vagy szerelt kábel | | |

Az optók, a Zenerek, a 2,2k-k és az F1–F4 biztosítékok a külön tápfigyelő panelen vannak; a 47k / 100 nF / 1k az ESP-panelen. Rajz: [tappanel.svg](docs/kapcsolasi_rajzok/tappanel.svg).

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
| 2 | ESP-panel ↔ tápfigyelő panel (J2) | JT-A1250WV-3P (lásd 4b) |
| 2 | Erősítő-tápfigyelés (bal / jobb: +36 V, föld, −36 V) | 3 pólusú csavaros |
| 1 | Trigger 12 V | 2 pólus (vagy 3,5 mm jack) |
| 1 | Gomb, LED | 4 pólusú tüskesor / JST |
| 1 | Hőkapcsoló | 2 pólus, lehúzható |

## 8. Ellenállás- és kondenzátor-összesítő

| Érték | Db |
|---|---|
| 100 Ω | 1 (Q_a kapu, relés panel) |
| 330 Ω | 2 (Finder tekercskioltás, relés panel) |
| 1 kΩ | 3 (RL1, RL2 bázis; D6 soros) + 1 (LED) + 1 (D7 soros) |
| 2,2 kΩ | 5 (4 tápfigyelés, 1 trigger) |
| 4,7 kΩ | 1 (LED-tranzisztor bázis) |
| 10 kΩ | 2 (RL1, RL2 lehúzó) + 1 (LED lehúzó) + 3 (D3, D8, D9 felhúzó) + 2 (DC-érzékelő, relés panel) + 1 (DC-retesz) |
| 100 kΩ | 1 (Q_a kapu-lehúzó) |
| 220 kΩ | 1 (DC-retesz) |
| 43 kΩ (0,6 W, ≥ 200 V) | 4 (3 hálózat, 1 felhúzó) |
| 47 kΩ | 3 (D0, D2, D6) |
| 1 MΩ | 6 (optó bázisok) + 1 (Q_b kapu-lehúzó) + 1 (DC-retesz) |
| 100 nF ker. | 7 (C2 a táp pufferénél, C5 a XIAO 3V3 lábánál, D0, D2, D6, D8, D9) |
| 10 nF ker. | 1 (Q_b kapu, opcionális) + 1 (DC-retesz) |
| 680 nF (X7R vagy fólia) | 1 (DC-retesz) |
| 10 µF | 1 (XIAO 5V láb) |
| 220 µF / 25 V | 4 (DC-érzékelő, páronként szembekötve) |
| 3300 µF / 25 V | 1 (relék) |
| 2200 µF / 25 V | 1 (ESP, külön puffer) |

## 9. Teljes beszerzési lista (összesítve)

A fenti pontok összesítése egy rendeléshez. A **meglévő** alkatrészek (9 V-os trafó, RL1, RL2, NTC, nyomógomb, LED, az erősítők) nincsenek benne. Ellenállás: 0207-es fémréteg, 0,6 W, ha másképp nincs jelölve.

**Félvezetők, modulok**

| Db | Alkatrész | Hol kapható | Hol van |
|---|---|---|---|
| 1 | Seeed XIAO ESP32-C3 **vagy** XIAO ESP32-S3 | | 2 |
| 1 | Traco TSR 1-2450 (5 V / 1 A) | [hestore](https://www.hestore.hu/prod_10040721.html) | 1 |
| 1 | W04M hídegyenirányító | [hestore](https://www.hestore.hu/prod_10026527.html) | 1 |
| 2 | 1N5819 Schottky dióda (1 A / 40 V, DO-41) | | 1 |
| 4 | 1N4007 dióda | | 3, 3a (RL1, RL2, 2 × Finder) |
| 3 | BC337 NPN tranzisztor (a LED-hez BC547 is jó) | | 3, 6 |
| 2 | 1N4148 dióda | | 3a (DC-retesz) |
| 1 | 2N3906 PNP tranzisztor | | 3a (DC-retesz) |
| 2 | BC546B NPN tranzisztor | | 3a (DC-retesz: Q_c, Q_e) |
| 2 | IRLU024NPBF logikai szintű N-MOSFET | [hestore](https://www.hestore.hu/prod_10046419.html) | 3a |
| 8 | H11AA4X optocsatoló | [hestore](https://www.hestore.hu/prod_10052412.html) | 3a, 4 |
| 4 | 1N4749A Zener (24 V, 1 W) | [hestore](https://www.hestore.hu/prod_10045987.html) | 4b |

**Relék, hőkapcsolók, biztosítékok**

| Db | Alkatrész | Hol kapható | Hol van |
|---|---|---|---|
| 2 | Finder 40.52.9.012.0000 hangszórórelé (12 V DC) | | 3a |
| 2 | TOMIC AM03-80 hőkapcsoló (NC, 80 °C) | [hestore](https://www.hestore.hu/prod_10032241.html) | 5 |
| 1 | Biztosíték T 100 mA, 5×20 mm, lomha (9 V-os trafó primer) | | 1 |
| 4 | Biztosíték T 3,15 A, 5×20 mm, lomha: ESKA (±36 V tápágak) | [hestore](https://www.hestore.hu/prod_10023715.html) | 3b |
| 5 | Biztosítéktartó PROFFUSE ZH32, fedeles, 5×20 mm, 6 A / 250 V (1 primer + 4 tápág) | [hestore](https://www.hestore.hu/prod_10050328.html) | 1, 3b |
| – | Tartalék biztosítékok: néhány T 3,15 A (4 Ω-os hangfalnál T 4 A) | | |

**Ellenállások**

| Db | Érték | Hol van |
|---|---|---|
| 1 | 100 Ω | Q_a kapu (3a) |
| 2 | 330 Ω | Finder tekercskioltás, a 1N4007-tel sorban (3a) |
| 5 | 1 kΩ | RL1, RL2 bázis; D6 soros; D7 soros; LED (a LED-hez igazítsd) |
| 5 | 2,2 kΩ | 4 tápfigyelés, 1 trigger |
| 1 | 4,7 kΩ | LED-tranzisztor bázis |
| 9 | 10 kΩ | RL1, RL2 lehúzó; LED lehúzó; D3, D8, D9 felhúzó; 2 DC-érzékelő, 1 DC-retesz (3a) |
| 4 | 43 kΩ, **≥ 200 V üzemi feszültség** | 3 hálózatfigyelés, 1 felhúzó (4c) |
| 3 | 47 kΩ | D0, D2, D6 felhúzó |
| 1 | 100 kΩ | Q_a kapu-lehúzó (3a) |
| 1 | 220 kΩ | DC-retesz (3a) |
| 8 | 1 MΩ | 6 optó bázis, 1 Q_b kapu-lehúzó, 1 DC-retesz (3a) |

**Kondenzátorok**

| Db | Érték | Hol van |
|---|---|---|
| 8 | 100 nF / 50 V ker. | táp (C2, a C1 mellett), XIAO 3V3 (C5), D0, D2, D6, D8, D9 (+1 tartalék) |
| 1 | 10 nF ker. (opcionális) | Q_b kapu (3a) |
| 1 | 10 nF ker. | DC-retesz, Q_c bázis (3a) |
| 1 | 680 nF, X7R kerámia vagy fólia, ≥ 10 V | DC-retesz, Q_d bázis–emitter (3a) |
| 1 | 10 µF / 25 V (ker. vagy elkó) | XIAO 5V láb |
| 4 | 220 µF / 25 V elkó | DC-érzékelő, páronként szembekötve (3a) |
| 1 | 2200 µF / 25 V elkó (105 °C) | ESP-puffer |
| 1 | 3300 µF / 25 V elkó (105 °C) | relék puffere |

**Csatlakozók, mechanika**

| Db | Alkatrész | Hol van |
|---|---|---|
| 2 | JT-A1250WV-4P panelcsatlakozó ([hestore](https://www.hestore.hu/prod_10035291.html)) | ESP-panel ↔ relés panel |
| 2 | JT-A1250H-4P ház + krimpelt érintkezők (vagy szerelt kábel, ~10 cm) | 3a |
| 2 | JT-A1250WV-3P panelcsatlakozó ([hestore](https://www.hestore.hu/prod_10035179.html)) | ESP-panel ↔ tápfigyelő panel (4b) |
| 2 | 3 pólusú 1,25 mm-es ház + krimpelt érintkezők (vagy szerelt kábel) | 4b |
| 1 | Hálózati csavaros sorkapocs, 5,08 / 7,5 mm (230 V be, RL1 kimenet, N) | 7 |
| 1 | 2 pólusú csavaros (9 V AC) | 7 |
| 4 | Nagy áramú (≥ 10 A) csavaros hangszóró-csatlakozó (erősítő be / hangszóró ki, bal / jobb) | relés panel |
| 2 | Csavaros hangszóróföld (bal / jobb) | relés panel |
| 2 | 3 pólusú csavaros (tápfigyelés: +36 V, föld, −36 V) | 7 |
| 1 | 2 pólusú (vagy 3,5 mm jack) trigger | 7 |
| 1 | 4 pólusú tüskesor / JST (gomb, LED) | 7 |
| 1 | 2 pólusú lehúzható (hőkapcsoló) | 5 |
| 2 | Tüskesor / aljzat 1 × 7, 2,54 mm (XIAO) | 2 |
| 8 | DIP-6 foglalat (opcionális) | 4 |

## Megjegyzések a NyÁK-hoz

- **Földek:** az ESP GND és az erősítők hangszóróföldje **nincs összekötve**; csak az optókon és a relé-érintkezőkön át „találkoznak”.
- **Hálózati rész:** ≥ 6 mm távolság (marással), vastag pályák, csavaros csatlakozók.
- **Hangszóró-pályák:** ≥ 3 mm széles (vagy kétoldalt), a relék a csatlakozóhoz közel.
- **Első bekapcsolás:** ágankénti ellenőrzés (tápfigyelés: egy ág megszakítása → „nincs táp”; DC-érzékelő: 9 V-os elem a 10k-n át, mindkét polaritással → a hangszórórelék azonnal elengednek és DC-hiba, utána gombbal nyugtázni, a trigger figyelést visszakapcsolni; a 4 pólusú kábel kihúzása → a hangszórórelék elengednek).
- **Relés panel:** a két IRLU024N fülét (drain) ne kösd a GND-hez, és ne érjenek egymáshoz.
