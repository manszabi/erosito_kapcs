# Erősítő bekapcsoló (XIAO ESP32-C3 / ESP32-S3)

Toroidtrafós erősítő be- és kikapcsolása gombbal vagy 12 V-os triggerrel, NTC-s lágyindítással, hálózatfigyeléssel és hibakezeléssel.

- **RL1** kapcsolja a hálózatot a trafóra a 30 Ω-os NTC-n keresztül (lágyindítás).
- **RL2** 1 s múlva rövidre zárja az NTC-t.

## Kapcsolási rajzok

A végleges (XIAO ESP32-S3, `AMP_PROTECTION true`) változat három panelje, SVG-ben (böngészőben nagyítható):

- [ESP-panel](docs/kapcsolasi_rajzok/esppanel.svg): táp (9 V AC → RELÉTÁP és külön pufferelt ESP-táp, TSR 1-2450), RL1 / RL2 / NTC és hálózatfigyelés, relé- és LED-meghajtók, trigger, gomb, hőkapcsolók, J1 és J2.
- [Relés panel](docs/kapcsolasi_rajzok/relepanel.svg): hangszórórelék, DC-érzékelő, DC-retesz (lásd: Hangszóróvédő).
- [Tápfigyelő panel](docs/kapcsolasi_rajzok/tappanel.svg): ±36 V-os biztosítékok és tápfigyelő optók erősítőnként (lásd: Erősítő-tápfigyelés).

## Lábkiosztás

Alkatrészlista (táppal, egyenirányítással, szűréssel): [ALKATRESZLISTA.md](ALKATRESZLISTA.md).

A program a XIAO D-lábneveit használja, így a bekötés **mindkét lapon azonos**; a GPIO-számot a kiválasztott alaplap határozza meg.

A program elején öt kapcsoló van:

```cpp
#define HOME_ASSISTANT true   // WiFi, weboldal, MQTT
#define AMP_PROTECTION true   // hangszóróvédő, erősítő-tápfigyelés, hűtőborda-hőkapcsoló, új lábkiosztás
#define WIFI_OTA       true   // WiFi-s frissítés: HOME_ASSISTANT mellett a weboldalról, nélküle a szerviz-AP-n
#define EVENT_LOG      true   // eseménynapló a szerviz-AP-n (csak HOME_ASSISTANT false mellett)
#define TEMP_SWITCH_NC true   // hűtőborda-hőkapcsoló: true = normálisan zárt (AM03-80, sorban), false = normálisan nyitott
```

**Feltöltés előtt ellenőrizd az `AMP_PROTECTION` értékét:** a repóban lévő programban jelenleg `false` (régi lábkiosztás, a gomb a D2-n, hangszóróvédő, tápfigyelés és hőkapcsoló nélkül). A végleges, hárompaneles változathoz (kapcsolási rajzok) `true` kell.

### XIAO ESP32-C3 – védelemmel (`AMP_PROTECTION true`)

| Láb | GPIO | Funkció | Bekötés | Megjegyzés |
|---|---|---|---|---|
| D0 | 2 | DC-érzékelő (hangszóróvédő) | a relés panel DC-jele (2 × H11AA4X közösítve, 1M lehúzó, Q_b kapu), 47k felhúzó a 3V3-ra, 100 nF a GND-re | LOW = DC. Indítási láb, induláskor HIGH kell: a 47k felhúzó biztosítja |
| D1 | 3 | LED | tranzisztorral | HIGH = világít |
| D2 | 4 | Bal erősítő táp | 2 optó (+ és − ág) sorban a GND-re, 47k felhúzó, 100 nF | LOW = mindkét ág rendben |
| D3 | 5 | Trigger | optó a GND-re, 10k felhúzó | LOW = aktív |
| D4 | 6 | Hálózatfigyelés (RL1 után) | H11AA4X + 3 × 43k (vagy CNY17-3 + DB106), 43k felhúzó | LOW = van hálózat |
| D5 | 7 | RL2 (NTC áthidalás) | tranzisztor, bázison lehúzó | |
| D6 | 21 | Jobb erősítő táp | mint a D2, de 1k soros ellenállással | UART TX láb (ezért az 1k) |
| D7 | 20 | Hangszórórelék (bal + jobb) | 1k soros ellenállás → relés panel, Q_a (IRLU024N) kapuja | UART RX láb |
| D8 | 8 | Hűtőborda-hőkapcsoló | 2 × AM03-80 (NC) sorban a GND-re, 10k felhúzó, 100 nF | HIGH = túlmelegedés / szakadás. Indítási láb, de normál indításnál közömbös |
| D9 | 9 | **Gomb** | a GND-re (felhúzó) | A BOOT gombbal párhuzamos: induláskor ne legyen nyomva |
| D10 | 10 | RL1 (hálózat a trafóra) | tranzisztor, bázison lehúzó | |
| 5V / GND / 3V3 | – | Tápellátás | 5V a tápról, GND közös, 3V3 a felhúzókhoz | |

### XIAO ESP32-C3 – régi, védelem nélkül (`AMP_PROTECTION false`)

| Láb | GPIO | Funkció | Bekötés | Megjegyzés |
|---|---|---|---|---|
| D0 | 2 | szabad | – | Indítási láb: ne húzd LOW-ra |
| D1 | 3 | LED | tranzisztorral | HIGH = világít |
| D2 | 4 | **Gomb** | a GND-re (belső felhúzó) | |
| D3 | 5 | Trigger | optó a GND-re, 10k felhúzó | LOW = aktív |
| D4 | 6 | Hálózatfigyelés (RL1 után) | H11AA4X + 3 × 43k (vagy CNY17-3 + DB106), 43k felhúzó | LOW = van hálózat |
| D5 | 7 | RL2 (NTC áthidalás) | tranzisztor, bázison lehúzó | |
| D6 | 21 | szabad | – | UART TX |
| D7 | 20 | szabad | – | UART RX |
| D8 | 8 | szabad | – | Indítási láb |
| D9 | 9 | szabad | – | BOOT gomb |
| D10 | 10 | RL1 (hálózat a trafóra) | tranzisztor, bázison lehúzó | |
| 5V / GND / 3V3 | – | Tápellátás | 5V a tápról, GND közös, 3V3 a felhúzókhoz | |

### XIAO ESP32-S3 – védelemmel (`AMP_PROTECTION true`)

| Láb | GPIO | Funkció | Bekötés | Megjegyzés |
|---|---|---|---|---|
| D0 | 1 | DC-érzékelő (hangszóróvédő) | a relés panel DC-jele (2 × H11AA4X közösítve, 1M lehúzó, Q_b kapu), 47k felhúzó, 100 nF | LOW = DC |
| D1 | 2 | LED | tranzisztorral | HIGH = világít |
| D2 | 3 | Bal erősítő táp | 2 optó (+ és − ág) sorban a GND-re, 47k felhúzó, 100 nF | LOW = mindkét ág rendben |
| D3 | 4 | Trigger | optó a GND-re, 10k felhúzó | LOW = aktív |
| D4 | 5 | Hálózatfigyelés (RL1 után) | H11AA4X + 3 × 43k (vagy CNY17-3 + DB106), 43k felhúzó | LOW = van hálózat |
| D5 | 6 | RL2 (NTC áthidalás) | tranzisztor, bázison lehúzó | |
| D6 | 43 | Jobb erősítő táp | mint a D2, de 1k soros ellenállással | UART TX láb (ezért az 1k) |
| D7 | 44 | Hangszórórelék (bal + jobb) | 1k soros ellenállás → relés panel, Q_a (IRLU024N) kapuja | UART RX láb |
| D8 | 7 | Hűtőborda-hőkapcsoló | 2 × AM03-80 (NC) sorban a GND-re, 10k felhúzó, 100 nF | HIGH = túlmelegedés / szakadás |
| D9 | 8 | **Gomb** | a GND-re (felhúzó) | |
| D10 | 9 | RL1 (hálózat a trafóra) | tranzisztor, bázison lehúzó | |
| 5V / GND / 3V3 | – | Tápellátás | 5V a tápról, GND közös, 3V3 a felhúzókhoz | |
| Antenna | – | WiFi | a mellékelt külső antenna | Kötelező |

### XIAO ESP32-S3 – régi, védelem nélkül (`AMP_PROTECTION false`)

| Láb | GPIO | Funkció | Bekötés | Megjegyzés |
|---|---|---|---|---|
| D0 | 1 | szabad | – | |
| D1 | 2 | LED | tranzisztorral | HIGH = világít |
| D2 | 3 | **Gomb** | a GND-re (belső felhúzó) | |
| D3 | 4 | Trigger | optó a GND-re, 10k felhúzó | LOW = aktív |
| D4 | 5 | Hálózatfigyelés (RL1 után) | H11AA4X + 3 × 43k (vagy CNY17-3 + DB106), 43k felhúzó | LOW = van hálózat |
| D5 | 6 | RL2 (NTC áthidalás) | tranzisztor, bázison lehúzó | |
| D6 | 43 | szabad | – | UART TX |
| D7 | 44 | szabad | – | UART RX |
| D8 | 7 | szabad | – | |
| D9 | 8 | szabad | – | |
| D10 | 9 | RL1 (hálózat a trafóra) | tranzisztor, bázison lehúzó | |
| 5V / GND / 3V3 | – | Tápellátás | 5V a tápról, GND közös, 3V3 a felhúzókhoz | |
| Antenna | – | WiFi | a mellékelt külső antenna | Kötelező |

**A két kiosztás különbsége:**

- **A gomb helye:** védelemmel a D9-en van, védelem nélkül a D2-n.
- **Új lábak védelemmel:** D0 a DC-érzékelő, D2 és D6 a tápfigyelés, D7 a hangszórórelék, D8 a hőkapcsoló.
- **Változatlan lábak:** D1 (LED), D3 (trigger), D4 (hálózatfigyelés), D5 (RL2), D10 (RL1).
- **Védelemmel a fordításhoz:** Eszközök → USB CDC On Boot: **Enabled**, mert a D6 és a D7 a soros port lábai. Enélkül a program nem fordul le.

`AMP_PROTECTION false` esetén a hangszóróvédő és a tápfigyelés programrészei nem működnek (a D0 és a D6–D9 lábakat a program nem használja, a hűtőborda-figyelés sincs), a webes / app / Home Assistant felület nem mutatja őket; minden más (relék, trigger, hálózatfigyelés, hibakezelés, hálózat) ugyanaz.

A relé-tranzisztorok bázisán legyen lehúzó ellenállás, hogy reset alatt ne kattanjanak be.

**Indítási lábak (C3):** a D0 (GPIO2) induláskor HIGH kell legyen – a DC-érzékelő 47k felhúzója ezt biztosítja (bekapcsolatlan erősítőnél az optók nem vezetnek). A D8 (GPIO8) normál indításnál közömbös (az NC hőkapcsoló LOW-on tartja, a program így is rendben indul), a D9 (GPIO9) a BOOT gomb. Ezért került a hőkapcsoló a D8-ra és a DC-érzékelő a D0-ra. **Kézi letöltő mód** (BOOT + RESET) C3-on csak akkor működik, ha a GPIO8 HIGH: ha a gombos mentésre lenne szükség, előtte húzd le a hőkapcsoló csatlakozóját. A szokásos USB-s feltöltést ez valószínűleg nem zavarja (ott a chip USB-n keresztül lép letöltő módba), de ezt nem ellenőriztem. Az S3-on ilyen megkötés nincs ezeken a lábakon.

**XIAO ESP32-S3:** a WiFi-hez csatlakoztasd a mellékelt külső antennát; a két mag miatt a WiFi és a vezérlés külön magon fut. A WiFi adóteljesítménye C3-on 8,5 dBm, S3-on 15 dBm.

## Hálózatfigyelő optó

```
 RL1 kimenet (L) ──[43k]──[43k]── H11AA4X 1 ┐ LED-pár
 (az NTC elé)                     H11AA4X 2 ┘ (polaritás nélkül) ──[43k]── N

 3V3 ──[43k]──┬── D4
              └── H11AA4X 5 (kollektor)
                  H11AA4X 4 (emitter) ── GND, 6 (bázis) ──[1M]── 4
```

Az ellenállások 0,6 W-osak, legalább 200 V üzemi feszültségűek (~1,8 mA, ellenállásonként ~0,14 W). A hálózati és a 3,3 V-os oldal között legalább 6 mm legyen, az optó alatt marással. Régebbi változat: CNY17-3 + DB106 híd (a H11AA4X LED-párja miatt a híd elhagyható). Részletes rajz: [esppanel.svg](docs/kapcsolasi_rajzok/esppanel.svg).

## Hangszóróvédő

*Csak `AMP_PROTECTION true` mellett.*

A hangszórórelék és a DC-érzékelő **külön relés panelen** vannak (a Thiele-tagok mellett), az ESP-panellel egy 4 pólusú kábel (JT-A1250WV-4P) köti össze. Alkatrészek: [ALKATRESZLISTA.md](ALKATRESZLISTA.md), 3a.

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

 DC-érzékelő, csatornánként (H11AA4X: AC-bemenetű optó, mindkét polaritást érzékeli):
  erősítő kimenet ──[10k]──┬── (+)220µF(−)──(−)220µF(+) ──┬── erősítő hangszóróföld
                           └────── H11AA4X 1–2 (LED-pár) ──┘
  H11AA4X 3. és 6. láb (bázis): szabadon

 DC-retesz (a relés panelen; N3 = a 3. ér csomópontja, a Q_a 100 Ω-os kapuellenállása előtt):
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

- **Két MOSFET sorban:** a hangszórórelék csak akkor húznak be, ha az ESP kéri (D7 → Q_a) **és** nincs DC (a DC-jel ~3,15 V → Q_b vezet).
- **DC a kimeneten:** az optó a DC-jelet LOW-ra húzza → Q_b **hardveresen azonnal** elengedi a reléket (lefagyott ESP mellett is), és az ESP is látja (D0 LOW → a hangszórók és a relék KI, mentett súlyos hiba).
- **DC-retesz (hardveres):** a Q_b DC-nél azonnal bont; ha a DC kb. **25–45 ms**-nál tovább tart (0–70 °C), a PNP+NPN retesz (Q_d, Q_c) a Q_a kapuját ~0,75 V-ra húzza, a Q_e pedig egy 1N4148-on át a DC-jelet is LOW-ra (~0,35–0,55 V) húzza, és a relék akkor is kint maradnak, ha a DC megszűnik, lefagyott (D7-et HIGH-on tartó) ESP mellett is. **Feloldás:** a D7 LOW-ra megy (≥ 1 ms elég): kikapcsolás–bekapcsolás, áramtalanítás vagy az ESP újraindulása (a retesz a D7-ből kapja a tápját, reteszelve ~2,3 mA). Mivel reteszelve a DC-jel is LOW, **minden reteszelést a program is DC-hibaként lát**: 20 ms után kikapcsolja az erősítőt (D7 LOW, mentett DC hiba, újra csak a gombbal); a D7 LOW feloldja a reteszt, és a DC-jel ~7 ms alatt visszaáll HIGH-ra (ha a DC már megszűnt). Lefagyott ESP mellett a retesz tartja a reléket.
  - Miért kell a DC-jelet is lehúzni: 2–3,5 V-os DC-nél (és 5 Hz-es teljes kivezérlésnél) az optó csak részben húzza le a DC-jelet (~1,2–2,3 V). Ez az ESP bizonytalan sávja (VIL ≤ 0,825 V, VIH ≥ 2,475 V), a retesz viszont már behúz: e nélkül a hangszórók csendben elnémulhatnának. A Q_e-vel minden reteszelés egyértelmű LOW.
  - Miért külön tranzisztor (Q_e), nem 1N4148 közvetlenül az X pontra: a szimuláció szerint úgy a dióda kikapcsolt D7 mellett feltölti a 680 nF-ot a DC-jel felől, és bekapcsoláskor a retesz nem tud bebillenni.
  - A C3 indítási lába (GPIO2, D0): az adatlap szerint az indítási lábakat csak teljes chip-reset (tápfeszültség megjelenése, EN/RESET gomb) olvassa be, a szoftveres és watchdog-újraindítás nem. A retesz a D7-ből kapja a tápját, ezért reset alatt (D7 nagyimpedanciás, 100k lehúzó) azonnal elenged, és a DC-jel ~7 ms alatt HIGH. Bekapcsoláskor a retesz tápja nincs meg, így az indulást nem zavarja.
  - Zavartűrés: 20 ms-nál rövidebb tüskére nem reteszel (2–25 ms-os tüskékkel ellenőrizve, 0 °C és 70 °C). A 680 nF a Q_d bázis–emitter között adja a késleltetést, és a Q_b saját kikapcsolási tranziense sem billenti be (1 nF-fel még bebillent). X7R kerámia vagy fólia, legalább 10 V.
  - A 4. ér szakadásakor a relék a retesz miatt kb. 0,2–0,3 s alatt engednek el (retesz nélkül ~10–20 ms): a 220k-n át csekély áram jut a DC-jelre, amíg a retesz be nem billen.
  - Ellenőrzés (ngspice-szimuláció a teljes lánccal: erősítőkimenet → H11AA4X (Vishay H11AA1 adatlapgörbéi, CTR 100 % = H11AA4 minimum) → DC-jel → Q_b, retesz, relék; 0 °C, 70 °C, 1,0 V-os küszöbű FET, 11 V-os relétáp): ±36 V-ra ragadt kimenet: relék 32 ms, ESP D0 LOW 33 ms, retesz 60–69 ms; +10 V: 0,12 s; −5 V: 0,25 s; 2,0–5 V tartós DC: retesz, D0 ≤ 0,45 V; 1,8 V alatt nincs kioldás; 40/20/10/7 Hz-es teljes kivezérlés (32 V csúcs): nincs kioldás, 5 és 3 Hz: kiold (D0 LOW). D7 LOW–HIGH után a relék újra behúznak (1 ms-os LOW is elég); DC nélkül és gyors D7-éleknél nem reteszel; a drain legfeljebb ~34 V. A firmware tesztsora (tests/run_all.sh) változatlanul hibátlan. Kipróbálás asztalon: a 3. érre 3,3 V 1 kΩ-on át, a 4. eret ~0,1 s-ra a GND-re zárva a relének kint kell maradnia, amíg a 3,3 V-ot el nem veszed.
  - Ellenőrzés a NYÁK-rajzból (2026-12, ngspice): a SPICE-netlista közvetlenül a relés panel EasyEDA/PADS-exportjából készült (a két GND a csatlakozónál összekötve), a relék érintkezőivel és 8 Ω-os hangszóróval együtt. H11AA4: LED 1,2 V @ 10 mA, CTR ≥ 100 % @ ±10 mA és a CTR görbéje kis áramnál az onsemi/Fairchild adatlapból; Finder: 220 Ω, elengedés 0,1 U<sub>N</sub> (~5,5 mA) alatt. Eredmények:

    | Eset | Eredmény |
    |---|---|
    | Zene 20 / 10 / 5 Hz, 25 V csúcs (~39 W), mindkét csatorna, egyenközép nélküli indítással | nincs kioldás, DC-jel 3,15 V, a relék végig behúzva (a fenti 32 V-os 5 Hz-es próba kioldott: ott a jel a félhullámmal indult, ami ~100 ms-os egyirányú impulzus) |
    | +36 V (bal) / −36 V (jobb) tartósan | tekercsáram 33,7 ms alatt az elengedési szint alá (+ ~3–4 ms mechanika), retesz behúz, hangszóró rövidre zárva |
    | Ugyanez 70 °C-on fele CTR-rel; 0 °C-on 0,6 H tekercs-L-lel; 14 V-os relétáppal | 33–35 ms, a retesz mindig behúz |
    | DC megszűnik, D7 még HIGH | a relék kint maradnak; Q_a kapu 0,69–0,79 V, D0 0,36–0,53 V |
    | D7 5 ms-ig LOW | a retesz felold, a relék visszahúznak |
    | 20 ms-os 36 V-os tüske | nem reteszel, a relék nem engednek el (a tüske a hangszóróra jut, a szűrő lassabb) |
    | 50 ms-os 36 V-os tüske | 33,7 ms-nál elenged és reteszel |
    | Tartós DC-küszöb | 1,6–2,0 V fölött kiold (2 V: 0,8–1,3 s; 6 V: 0,2 s); 1,4–1,6 V-nál a D0 2,3–2,7 V (az ESP bizonytalan sávja), a relék behúzva maradnak |
    | A 4. ér szakad | ~0,24 s múlva elenged és reteszel (az ESP nem látja) |
    | Drain-csúcs elengedéskor | 25–31 V (IRLU024N: 55 V) |

    Nem ellenőrzött: a tekercs-induktivitás (0,15–0,6 H között futtatva, alig számít), az IRLU024N általános modellel (U<sub>GS(th)</sub> = 1,5 V), a mechanikus elengedés (adatlapi érték), és az ív (ideális kapcsoló). Összevetés az Elliott Sound Products leírásaival ([AN-017](https://sound-au.com/appnotes/an017.htm), [Project 33](https://sound-au.com/project33.htm), [Project 208](https://sound-au.com/project208.htm)): elengedve a földre zárt hangszóró, ±35 V fölött két sorba kötött érintkező és optónál kis impedancia + nagy kondenzátor – mindhárom így van itt is; ott 30–35 V-ra 50–95 ms a reakcióidő, itt ~37 ms. Az érintkezőkre kötött RC-tagot (P33: 1 µF + 3,9 Ω, P208: 2–10 µF) szándékosan nem használjuk: elengedett relénél az erősítő kimenetét terhelné a földre (Elliott szerint sok erősítő begerjed tőle), a két soros érintkező pedig az adatlap szerint nélküle is ~8 A-t szakít 36 V-on. Első élesztéskor ajánlott mérés: tápegységről 10 kΩ-on át 5–36 V DC a P1-re, szkóppal a tekercsáram és a D0.
- **Szakadásbiztos:** a kábel bármely erének szakadásakor, vagy kihúzott csatlakozónál a hangszórórelék elengednek / nem húznak be: +12 V (1) → nincs tekercsáram; GND (2) → nincs visszatérő út; hangszóró be (3) → a 100k lezárja Q_a-t; DC-jel (4) → az 1M lezárja Q_b-t, illetve kb. 0,2–0,3 s alatt bebillen a DC-retesz. (A DC-jel szakadását az ESP nem látja; ilyenkor egyszerűen nincs hang.)
- Szűrő: 10k × 110 µF (2 × 220 µF szembekötve) ≈ 1,1 s; 20 Hz-es teljes kivezérlésű zenére nem jelez (5 Hz-es teljes kivezérlésű infrahangra már igen). A tápra ragadt kimenet (±36 V) kb. 33 ms alatt jelez, a hardveres Q_b ugyanekkor (~32 ms) elengedi a reléket, a program 20 ms-os szűrésével ~55 ms-nál minden KI. DC-küszöb (H11AA4 legkisebb CTR-jével, 0–70 °C) kb. 1,8–2,0 V.
- A két optó kimenete közösítve: bármelyik csatornán DC = LOW. A D0 C3-on indítási láb (GPIO2): a 47k felhúzó és az 1M lehúzó ~3,15 V-ot ad (HIGH), a relés panel tápja mellett is.
- Opcionális: a relés panelen a Q_b kapujára 10 nF a GND-re: a 10 cm-es kábel relés panel felőli végén is kiszűri a zavartüskéket (a hardveres leválasztást csak néhány µs-mal lassítja).
- Az IRLU024N fülei (drain) ne érjenek egymáshoz és a GND-hez.
- Hangszórórelé: Finder 40.52 (8 A, DPDT), csatornánként egy. ±36 V-on egy érintkező kb. 3 A DC-t szakít meg biztosan, két sorba kötött érintkező 8 A-t (adatlap, H 40 görbe); ±35 V fölött a soros bekötést az Elliott Sound Products is javasolja. Elengedett relénél a hangszóró a földre záródik (ív esetén is védve marad):

  ```
   erősítő kimenet ── 14
                      11 ── 24
                            21 ── hangszóró +
                            22 ── erősítő hangszóróföld   (elengedett relénél a hangszóró rövidre zárva)
   hangszóró − ── erősítő hangszóróföld;  12 szabadon
  ```

  - A 22-es ágba nem kell biztosíték. Elengedett relénél a 14–11 nyitva van, az erősítő kimenete le van választva: a 21–22 csak a hangszórót zárja rövidre, áram nem folyik rajta. Áram csak akkor jutna ide, ha elengedéskor ív maradna a nyitó érintkezők között: ezt a 22-es érintkező a földre zárva kioltja, az áramot pedig ép LM3886-nál a chip saját áramkorlátja, tápra ragadt kimenetnél a tápági T 3,15 A-es biztosíték korlátozza (lásd: Tápági biztosítékok). Bekapcsoláskor sem zárhat rövidre: a Finder előbb bont, mint zár, és DC-nél a Q_b nem engedi behúzni a reléket.
  - A 22-es láb az **erősítő hangszóróföldjére** menjen, ne az ESP GND-jére: a két föld csak az optókon és a relé-érintkezőkön át találkozhat (különben földhurok és nincs leválasztás). A hangszóró-vezetékek a NYÁK-on vastagok legyenek, és tartsanak távolságot a 3,3 V-os résztől.
- **Relétekercs kioltása (gyors elengedés):** tekercsenként **1N4007 + 330 Ω sorban**, a tekerccsel párhuzamosan (a dióda katódja a +12 V felé), nem sima dióda. A sima szabadonfutó dióda lelassítja az elengedést (a Finder adatlapja is jelzi), ilyenkor az érintkezők lassabban nyílnak és DC-hibánál tovább ég az ív; az ellenállás ~2,5-szer gyorsabban oltja ki a tekercsáramot (τ = L / (220 Ω + 330 Ω) a sima dióda L / 220 Ω-ja helyett). Az ESP Project 33 is így csinálja (ott 24 V-os relével 7,2 ms helyett 3,5 ms). Méretezés a Finder 40.52.9.012-höz (220 Ω, 55 mA; 14 V-os RELÉTÁP-on legfeljebb 64 mA): kikapcsoláskor a MOSFET drainjén legfeljebb 14 V + 64 mA × 330 Ω + 0,7 V ≈ **36 V**, az IRLU024N 55 V-os határa alatt. Nagyobb ellenállás gyorsabb, de 470 Ω fölött már kicsi a tartalék (~45 V). Az ellenállás 0,6 W-os, nem melegszik (csak elengedéskor folyik rajta áram, néhány ms-ig).
- Q_a kapuján 100k lehúzó: reset alatt (és szakadt vezérlésnél) a hangszórók biztosan le vannak választva. Az IRLU024N (logikai szintű, U<sub>GS(th)</sub> ≤ 2 V) a 3,3 V-os kapufeszültséggel a két Finder tekercsét (2 × 55 mA, adatlap: 220 Ω) bőven kapcsolja.
- **Bekapcsolás:** RL1 → 1 s → RL2 → 1 s (`SPK_DELAY_MS`) → hangszórók.
- **Kikapcsolás, hálózatkiesés, bármilyen hiba:** a hangszórók elsőként (ugyanabban a ms-ban) válnak le.
- **DC a kimeneten** (20 ms szűrés, `DC_FILTER_MS`): a hangszórók és a relék azonnal KI, hibajelzés (LED, napló, weboldal, Home Assistant). Utána **csak a fizikai gomb** kapcsolhat be (lásd: Súlyos hiba).
- **Bekapcsoláskor DC** (pl. bekapcsolási tranziens): a hangszórók legfeljebb 2 s-ig várnak (`DC_START_WAIT_MS`); ha addig nem szűnik meg, hiba.
- A rövid (20 ms alatti) tüske nem hiba.

## Erősítő-tápfigyelés

*Csak `AMP_PROTECTION true` mellett.*

Erősítőnként két optó (H11AA4X, a külön tápfigyelő panelen a biztosítékokkal együtt; az ESP-panelhez a J2 (JT-A1250WV-3P: 1 = bal → D2, 2 = GND, 3 = jobb → D6) csatlakozik, rajz: [tappanel.svg](docs/kapcsolasi_rajzok/tappanel.svg)): az egyik a +36 V-os, a másik a −36 V-os ágat figyeli, 24 V-os Zener-küszöbbel. A két optó kimenete sorban: a láb csak akkor LOW, ha mindkét ág rendben van.

```
 +36 V ──[Z 24 V]──[2,2k]── optó1 LED ── erősítő föld        (Zener katódja a +36 V felé)
 erősítő föld ── optó2 LED ──[2,2k]──[Z 24 V]── −36 V         (Zener anódja a −36 V felé)

 3V3 ──[47k]──┬── D2 (bal) ──[100 nF]── GND      a jobb erősítőnél: ──[1k]── D6
              └── optó1 C;  optó1 E ── optó2 C;  optó2 E ── ESP GND
```

- 36 V-on kb. 5 mA LED-áram; a küszöb kb. 26 V (hálózati −10% és terhelés alatti esés mellett is van tartalék). A brumm völgyeit a program 50 ms-os szűrése elnyeli.
- A hangszórók csak akkor csatlakoznak, ha mindkét erősítő tápja rendben van (a bekapcsoláskor legfeljebb +1 s várakozás, `RAIL_START_WAIT_MS`).
- Működés közben kieső táp (pl. kiolvadt biztosíték, hibás egyenirányító): 50 ms után a hangszórók és a relék azonnal KI, hibajelzés („nincs tápfeszültség: bal / jobb erősítő”); újra **csak a fizikai gomb** kapcsolhat be (lásd: Súlyos hiba).
- **`AMP_PROTECTION false`, amíg a hangszóróvédő és a tápfigyelés nincs bekötve** (különben a hangszórók nem csatlakoznak, és minden bekapcsolás tápfeszültség-hibával ér véget).
- A D6 a soros port TX lába: induláskor az ESP kiír rá, ezért kell az 1k soros ellenállás. A D2 a C3-on szabad láb; az S3-on (GPIO3) csak egy külön beégetett eFuse esetén lenne indítási láb (alapból nem).

## Tápági biztosítékok (±36 V)

Az erősítők ±36 V-os tápján **ágonként egy lomha olvadóbiztosíték** (4 db): a pufferkondenzátorok után, az erősítőpanel előtt. Alkatrészek: [ALKATRESZLISTA.md](ALKATRESZLISTA.md), 3b.

- **Érték: T 3,15 A** (lomha, 5×20 mm). 8 Ω-on teljes kivezérlésnél ágonként ~1,4 A az átlagáram; a lomha karakterisztika kibírja az erősítőpanel 1000 µF-jának bekapcsolási töltőáramát, és azt a rövid áramlökést is, amikor elengedéskor a Finder 22-es érintkezője egy megmaradó ívet a földre zárva kiolt (lásd: Hangszóróvédő). 4 Ω-os vagy nagyon kis impedanciájú hangfalhoz T 4 A.
- **Hangot nem befolyásolja:** a biztosíték ellenállása néhány tized ohm alatt van (tipikusan 20–40 mΩ, a gyártó adatlapja szerint), a gyors áramcsúcsokat az erősítőpanel kondenzátorai adják, az LM3886 tápelnyomása nagy. Fontos a jó érintkezés: minőségi, szorosan záró tartó.
- **Együttműködés a programmal (nincs firmware-változás):** a tápfigyelés optói a biztosíték **után** figyelnek. Ha egy biztosíték kiolvad, 50 ms után „nincs tápfeszültség” hiba: hangszórók és relék (RL1) KI, mentett súlyos hiba (csak a gombbal kapcsolható be újra). Ha csak az egyik ág olvad ki, a kimenet a másik tápra húzódik: ezt a DC-érzékelő hardveresen is leválasztja.
- A biztosítékot csak a hiba megszüntetése után cseréld, mindig azonos értékűre és típusúra.

## Hűtőborda-hőkapcsoló

*Csak `AMP_PROTECTION true` mellett (vele együtt kapcsol ki).*

```
 3V3 ──[10k]──┬── D8 ──[100 nF]── GND
              └── AM03-80 (bal borda) ── AM03-80 (jobb borda) ── GND      (NC, sorba kötve)
```

- **TOMIC AM03-80** (hestore: prod_10032241): normálisan zárt bimetál hőkapcsoló, 80 °C-on nyit, 65 °C-on zár vissza (±5 °C), csatornánként egy a hűtőbordán, a kettő sorba kötve. Hidegen a D8 LOW; ha bármelyik borda túlmelegszik, **vagy elszakad a vezeték / lejön a csatlakozó**, HIGH = túlmelegedés (biztonságos irány: bekötetlen kapcsolóval sem kapcsol be).
- A program elején: `#define TEMP_SWITCH_NC true` (alapérték). Normálisan nyitott (NO, pl. KSD301 NO) kapcsolóhoz `false`, akkor a kapcsolók párhuzamosan, és melegen LOW a túlmelegedés.
- **Túlmelegedés** (1 s-nál tovább fennáll): a hangszórók és a relék azonnal KI, hibajelzés (LED, napló, weboldal, app, Home Assistant „Hűtőborda” érzékelő). Nem súlyos hiba: nem mentődik, a trigger figyelés marad, a hibasorozatba nem számít.
- Amíg fennáll, **semmi** nem kapcsolhat be (gomb, trigger, app – HTTP 409 + üzenet).
- A lehűlés (a kapcsoló visszazárása) után **10 perc hűlési idő** (`TEMP_COOL_MS`): ezalatt csak kézzel (gomb, app, weboldal) kapcsolható be; utána, ha a túlmelegedés kapcsolta ki és a trigger aktív, magától visszakapcsol.
- Ha induláskor már meleg a borda (vagy nincs bekötve a kapcsoló), nem kapcsol be.

## Súlyos hiba (DC a kimeneten, erősítő-táp hiba)

*A hibát a hangszóróvédő és a tápfigyelés jelzi (`AMP_PROTECTION true`); egy korábban mentett hiba a kapcsoló állásától függetlenül a gombbal nyugtázható.*

Felügyelet nélkül sem kapcsolhat vissza az erősítő:

- A hiba **mentődik (NVS)**: áramszünet és újraindítás után is megmarad; a LED kikapcsolt állapotban 3 s-onként hármat villan; a soros `s`, a weboldal, az app és a Home Assistant „Mentett súlyos hiba” sora mutatja, a `h` a darabszámot is.
- A **trigger figyelés automatikusan KI** kapcsol (mentve).
- Bekapcsolni **csak a fizikai gomb** hosszú nyomásával lehet; a trigger, az app, a weboldal (HTTP 409 + üzenet), a Home Assistant és minden automatika (hiba utáni, áramszünet utáni, újraindulás utáni bekapcsolás) tiltva. A gombos bekapcsolás nyugtázza (törli) a mentett hibát.
- A távoli bekapcsolás az áramszünet utáni várakozás alatt sem fogyasztja el a gomb egyszeri lehetőségét.
- A trigger figyelés kézzel visszakapcsolható (2 rövid nyomás, app, weboldal, Home Assistant), de amíg a mentett hibát a gomb nem nyugtázta, a trigger sem kapcsol be.
- Ha a hiba újra előjön: ismét KI, mentés, trigger figyelés KI.

## Kezelés

- **Gomb, hosszú nyomás (0,4–5 s), elengedéskor:** be / ki.
- **Gomb, 5–8 s nyomás, majd elengedés:** 5 s-nál a LED gyorsan villogni kezd: ekkor kell elengedni.
  - `HOME_ASSISTANT true`: a hálózati beállítások törlése (WiFi, MQTT, fix IP, weboldal-jelszó; mint a soros `W`). Utána a `secrets.h` WiFi-jével csatlakozik, vagy 30 s múlva AP módba lép (`Erosito-XXXX`, http://192.168.4.1). A relék, a trigger tiltás, a statisztika és a mentett hibák megmaradnak.
  - `HOME_ASSISTANT false`: a **szerviz-AP** indul (frissítés, eseménynapló; lásd lent), ha `WIFI_OTA` vagy `EVENT_LOG` be van kapcsolva.
- **Gomb, 8 s-nál hosszabb nyomás:** nincs teendő; 10 s-nál beragadt gomb hiba.
- **Gomb, 2 rövid nyomás:** a trigger tiltása vagy engedélyezése (megmarad újraindítás után is).
- **Gomb, 3+ rövid nyomás:** hibának számít.
- **Trigger:** aktív élre be, inaktív élre ki.
- **LED:**
  - világít = bekapcsolva;
  - gyors villogás = hiba;
  - 3 s-onként egy felvillanás = áramszünet utáni várakozás;
  - 3 s-onként két felvillanás = ismétlődő hiba / sorozatos hálózatkiesés: az automatika szünetel;
  - 3 s-onként három felvillanás = **mentett DC / tápfeszültség-hiba**: csak a gomb kapcsolhat be;
  - 3 s-onként egy hosszú (1 s-os) villanás = **túlmelegedett hűtőborda** (vagy szakadt hőkapcsoló-vezeték): lehűlésig semmi nem kapcsolhat be;
  - 2 villanás = a trigger tiltva (kézi bekapcsoláskor és tiltáskor);
  - 4 villanás = a trigger engedélyezve.

## Időzítések

| Beállítás | Érték | Jelentés |
|---|---|---|
| `RL2_DELAY_MS` | 1 s | Lágyindítás: az RL1 után ennyivel húz be az RL2 |
| `SPK_DELAY_MS` | 1 s | Az RL2 után ennyivel kapcsolnak a hangszórók |
| `RL2_MIN_ON_MS` | 2 s | Kikapcsolás előtt az RL2 legalább ennyi ideig be van húzva |
| `MIN_OFF_MS` | 5 s | Minimális kikapcsolt idő; az ez alatti kérést a program megjegyzi |
| `POWERUP_HOLD_MS` | 2 perc | Áramszünet után eddig nincs trigger, a gomb csak egyszer kapcsolhat be |
| `FAULT_LOCKOUT_MS` | 5 s | Hiba után eddig nincs bekapcsolás (ismétlődő hibánál duplázódik, legfeljebb `FAULT_LOCKOUT_MAX_MS` = 5 perc) |
| `MAINS_LOSS_MS` | 25 ms | Hálózatkiesés: a relék azonnal elengednek |

## Működés röviden

- **Kézi kikapcsolás után** (gomb, weboldal, app, Home Assistant) a program magától nem kapcsol vissza, akkor sem, ha a trigger közben végig aktív: sem hiba, sem hálózatkiesés, sem lehűlés, sem a sorozat nullázódása után. Bekapcsol: a trigger új aktív éle, a gomb vagy a távoli bekapcsolás. Áramszünet vagy fagyás utáni újraindulásnál a trigger állapota dönt (a kézi kikapcsolást a program nem menti).
- **A minimális kikapcsolt idő alatt** a program megjegyzi a bekapcsolási kérést:
  - a gombét feltétel nélkül teljesíti;
  - a triggerét csak akkor, ha a trigger az idő végén még aktív.

  A függő kérés alatt a további gombnyomásokat figyelmen kívül hagyja.
- **Hálózatkiesés:** a relék azonnal elengednek. 5 s múlva, ha a trigger még aktív (és közben nem volt kézi kikapcsolás), a program újra bekapcsol lágyindítással.
  - **Sorozatos kiesés:** ha 3 kiesés jön úgy, hogy mindegyik az előzőtől számított 10 percen belül van, a program nem kapcsol vissza magától (a LED 3 s-onként kettőt villan). Gomb, weboldal, app és Home Assistant bekapcsol.
  - 10 perc kiesés nélkül a sorozat nullázódik; ha a trigger aktív, a program bekapcsol.
- **Áramszünet után:** 2 perc várakozás, utána aktív triggerre bekapcsol.
  - A trigger a várakozás alatt hatástalan.
  - Egy hosszú gombnyomás a várakozás alatt is bekapcsol (a boot utáni első 5 s-ban nyomva az 5 s leteltével), de csak egyszer: a további gombnyomás a várakozás végéig hatástalan, így gombbal addig kikapcsolni sem lehet.
  - A hátralévő időt RTC memóriában tartja, így egy watchdog-reset nem rövidíti le.
- **Hiba után:** 1 s villogás, a relék kikapcsolnak, majd 5 s tiltás.
  - A tiltás alatti gombnyomás elvész.
  - A tiltás végén aktív triggerre bekapcsol.
  - A beragadt gombot és az összehegedt relét a program elmenti, és újraindítás után is ellenőrzi.
- **Ismétlődő hiba** (beragadt gomb, zajos trigger, hibás RL1 kimenet): a tiltás minden újabb hibánál duplázódik (5, 10, 20 … s, legfeljebb 5 perc).
  - A 3. ismétlődő hibától a trigger nem kapcsol be automatikusan; a gomb és a távoli bekapcsolás működik (a LED 3 s-onként kettőt villan).
  - 10 perc nyugodt bemenet (a trigger zaja kikapcsolt relénél is figyelve) után a sorozat nullázódik; ha a trigger aktív, a program bekapcsol.
  - A szándékos 3 rövid gombnyomás és a hálózatkiesés nem számít a sorozatba.
- **Flash kímélése:** a statisztikát legfeljebb percenként menti (hálózatkiesésnél legfeljebb 30 s-onként); a halasztott mentést a program magától pótolja.

## Állapotfigyelés

A program az NVS-be menti (bekapcsoláskor, kikapcsoláskor és bekapcsolva óránként):

- üzemidő, bekapcsolások száma, RL2 behúzások;
- relé-kapcsolások száma a legutóbbi relécsere óta;
- hálózatkiesések, hibák, áramszünet utáni indulások;
- az optó LOW mintaszámának hosszú távú átlaga és alapértéke (az első 5, legalább 10 s-os bekapcsolás átlaga).

**Figyelmeztetés** (indításkor és az `s` parancsnál is megjelenik):

- **relé kopik:** a kapcsolások száma eléri a `RELAY_LIFE` (100 000) 80%-át;
- **optó öregszik:** az átlag 25%-kal az alapérték alá esik;
- **optó jele gyenge:** az átlag 15 alá esik (a hibahatár 8).

**Soros parancsok** (indításkor a program kiírja őket, és bármely más karakterre is):

| Parancs | Hatás |
|---|---|
| `s` | Állapot |
| `h` | Állapotfigyelés részletesen |
| `B` | Optócsere után: új alapérték a következő 5 bekapcsolásból |
| `R` | Relécsere után: a relé-számláló nullázása |
| `W` | Mentett hálózati beállítások törlése (vissza a `secrets.h` / AP módhoz) |

A soros kiírás külön taskban, nem blokkoló sorral működik: ha nincs csatlakoztatva gép, vagy a kimenet beragad, az üzenetek elvesznek, de a vezérlés nem áll meg, és nem okoz újraindulást.

## Hálózat: WiFi, weboldal, Home Assistant

Ki- és bekapcsolható a program elején: `#define HOME_ASSISTANT true` / `false`. `false` esetén a WiFi, a weboldal és az MQTT be sem fordul.

### WiFi és AP mód

- **Beállítások forrása:** a weboldalon mentett beállítás (NVS); ha nincs, a `secrets.h` (nem kötelező, minta: `secrets.example.h`); ha az sincs, azonnal AP mód.
- **AP mód:** ha 30 s alatt nem sikerül csatlakozni (vagy nincs beállítás), saját WiFi indul:
  - hálózat: `Erosito-XXXX`, jelszó: `erosito123` (vagy a `secrets.h`-ban megadott `AP_PASS`);
  - weboldal: `http://192.168.4.1` (a telefon általában magától megnyitja); AP módban az `erosito.local` név nem működik.
- Az AP alatt a program 30 s-onként újrapróbálja a routert (ha kliens van az AP-n, 5 percenként), így áramszünet után, amikor a router lassabban indul, magától csatlakozik. Csatlakozás után az AP leáll, amint 1 percig nincs rajta kliens.
- A beállítások mentése **nem indítja újra** az ESP-t (a relék nem engednek el): a program élőben csatlakozik újra.

### Fix IP-cím

- Megadható a `secrets.h`-ban (`STATIC_IP`, `STATIC_GW`, `STATIC_MASK`, `STATIC_DNS`), a weboldalon (AP módban is) és az iOS-appban; a mentett érték felülírja a `secrets.h`-t.
- **IP-mód:** „DHCP” vagy „Fix IP” (a weboldalon és az appban is). Fix IP-nél az üresen hagyott mező (átjáró, maszk, DNS) a meglévő értéket tartja; ha még nincs érték: maszk 255.255.255.0, DNS az átjáró. DHCP-re váltáskor az átjáró / maszk / DNS megmarad egy későbbi fix IP-hez.
- **Hibás fix IP** (rossz formátum, az átjáró nincs az alhálózatban, hálózati / szórási cím, nem összefüggő maszk): a mentés elutasítja, a régi beállítás marad, az okot kiírja. Ha egy korábban mentett (pl. `secrets.h`-ból jövő) fix IP hibás, az ESP DHCP-t használ; az ok a soros naplóban és az „IP-hiba” sorban látszik.
- Mentés után az ESP újraindulás nélkül csatlakozik újra (a relék nem engednek el); a weboldal és az iOS-app az új címre vált.
- A fix címet a router DHCP-tartományán kívül válaszd, hogy ne ütközzön más eszközzel.

### Weboldal

Normál üzemben az ESP IP-címén vagy a `http://erosito.local` címen érhető el (a soros `s` parancs kiírja az IP-t és az mDNS állapotát). Az Arduino IDE-vel fordítva a program a beépített mDNS-válaszolóját használja, az `ESPmDNS` könyvtár nélkül (az IDE a feltételes `#include` miatt nem veszi fel; kb. 40 kB-tal kisebb így a program). Felhasználó: `admin`, jelszó: alapból az AP jelszava, a weboldalon módosítható (legalább 8 karakter).

- **Állapot** (2 s-onként frissül): be / ki, RL2, trigger, várakozás, hiba, figyelmeztetés, hűtőborda, számlálók, optó, WiFi, IP, MQTT, firmware-verzió.
- **Firmware frissítése** (`WIFI_OTA`): lásd „Firmware-frissítés WiFi-n”.
- **Vezérlés:** Bekapcsolás / Kikapcsolás (ugyanazok a szabályok, mint a gombnál), Trigger figyelés be / ki (mentve, mint a két rövid gombnyomás).
- **Beállítások** (normál és AP módban, és az iOS-appban is ugyanígy): WiFi név és jelszó, MQTT cím, felhasználó és jelszó, weboldal jelszó, IP-cím (DHCP / fix).
  - **Az üresen hagyott mező nem változik** (a meglévő érték marad).
  - Törlés csak jelöléssel: **„Nyílt WiFi (jelszó nélkül)”** (a WiFi jelszó törlése), **„MQTT kikapcsolása”** (cím, felhasználó, jelszó törlése), IP-módnál **„DHCP”**.
  - WiFi jelszó: 8–63 karakter (WPA2); weboldal jelszó: 8–32; WiFi név: legfeljebb 32; MQTT cím: 95, felhasználó: 32, jelszó: 64. A felső határ bájtban értendő (az ékezetes betű 2 bájt). A túl rövid vagy túl hosszú értéket nem menti el, és kiírja; a régi érték marad.
  - MQTT cím: séma nélkül is megadható (`192.168.1.10` = `mqtt://192.168.1.10`, a port alapból 1883). Titkosított (`mqtts://`) kapcsolatot a program nem támogat.
- **Elfelejtett jelszó:** a gomb 5–8 s-os nyomása (a LED gyors villogásakor elengedve) vagy a soros `W` parancs törli a mentett hálózati beállításokat (vissza a `secrets.h` / AP módhoz; a weboldal jelszava ismét `AP_PASS`).
- **Hol tárolódik:** az ESP flash-memóriájában (NVS), csoportonként: csak az kerül mentésre, amit a weboldalon / appban ténylegesen megváltoztatsz (WiFi név + jelszó, MQTT, weboldal-jelszó, IP-beállítás). A mentett érték felülírja a `secrets.h` megfelelő értékét, a többi továbbra is a `secrets.h`-ból jön. A mentett érték megmarad áramszünet, újraindítás és új firmware feltöltése után is; amíg nem törlöd, a `secrets.h`-ban ugyanannak az értéknek a módosítása nem hat.

- **Bejelentkezés:** a weboldal belépő oldalt ad (jelszó), utána egy tartós süti 1 évig megjegyzi; áramszünet után is érvényes. Jelszócserekor a többi bejelentkezés érvénytelen lesz. Az iOS-app és más kliensek Basic jelszóval (felhasználó: `admin`) is elérik az `/api/...` címeket.
- **iPhone-on appként (Mac nélkül):** Safariban nyisd meg a `http://erosito.local` címet, lépj be, majd Megosztás → **Főképernyőhöz adás**. Saját ikonnal, teljes képernyőn indul, a belépést megjegyzi.

A weboldal sima HTTP-n működik: csak a helyi hálózaton használd.

### iOS-app

Az `ios/` mappában egy egyszerű iPhone-app van (SwiftUI): megkeresi az eszközt a helyi hálózaton (Bonjour, `_erosito._tcp`), be/ki kapcsol, trigger figyelés be/ki, állapot (hűtőborda, firmware-verzió is); Siri / Parancsok app / Műveletgomb: „Erősítő bekapcsolása / kikapcsolása / állapota”. Mac-en Xcode-dal, Windowsról a GitHub Actions által fordított `.ipa`-val és a Sideloadly-vel telepíthető: `ios/README.md`.

### Home Assistant (MQTT, AI-elemzés)

- **Automatikus felismerés:** az eszköz „Erősítő” néven jelenik meg: be/ki kapcsoló, trigger figyelés kapcsoló, trigger, probléma, üzemidő, számlálók, optó-értékek, WiFi jel.
- **Események** az `erosito/event` témán: indulás, be, ki, hálózatkiesés, hiba, figyelmeztetés (relé, optó, memória). MQTT-kiesés alatt a legutóbbi 16 eseményt őrzi meg, és a kapcsolat visszatérésekor küldi el.
- **Távoli parancsok:**
  - `erosito/power/set` `ON`: mint a hosszú gombnyomás (minimális kikapcsolt idő, hibatiltás; a 2 perces várakozás alatt egyszer, a gombbal és a weboldallal közösen); `OFF`: mindig kikapcsol (az RL2 2 s-os minimumával), törli a függő bekapcsolást, és az automatikus visszakapcsolást is (hibavillogás, tiltás vagy áramszünet utáni várakozás alatt is hat).
  - `erosito/trigger/set` `ON` / `OFF`: trigger figyelés be / ki (mentve).
- **Hangvezérlés:** a Beállítások > Hangasszisztensek > Entitások megosztása menüben oszd meg a `switch.erosito` kapcsolót; utána: „Kapcsold be az erősítőt”.
- **AI-elemzés:** a `homeassistant/erosito.yaml` csomag eseménynaplót vezet, és az Anthropic (Claude) integrációval
  - minden vasárnap 18:00-kor heti összefoglalót,
  - hiba, hálózatkiesés vagy figyelmeztetés után rövid elemzést küld értesítésként (legfeljebb 10 percenként egyet).

  Az API-kulcs csak a Home Assistantben van. A csomagban az `agent_id` értékét a saját Claude-ügynököd azonosítójára kell írni; ennek az ügynöknek ne adj Home Assistant-vezérlési jogot.

### Biztonság és táp

- A WiFi, a weboldal és az MQTT külön taskban fut, a vezérlés nem vár rájuk; hálózat vagy szerver nélkül az erősítő ugyanúgy működik.
- A WiFi adáskor ~300 mA-es áramcsúcsokat okoz. A segédtáp legalább 500 mA-es legyen, a 3,3 V-ra kerüljön 220–470 µF kondenzátor, különben az ESP újraindulhat (és áramszünetnek veszi).

## Hosszú üzem

A program hónapokig, évekig megszakítás nélkül futhat:

- minden időzítés kezdőidő + időtartam alapú, így a `millis()` 49,7 naponkénti túlcsordulása nem okoz hibát;
- a vezérlés futás közben nem foglal dinamikus memóriát (a WiFi- és MQTT-könyvtár a saját taskjában igen, a vezérléstől függetlenül);
- az NVS-be csak eseménykor és bekapcsolva óránként ír, ami a flash élettartamához képest elhanyagolható;
- **memória-őr** (belső RAM, mindkét lapon azonos határokkal; a `h` parancs kiírja az értékeket és a határokat, a weboldal és a Home Assistant is mutatja):

  | | szabad memória | legnagyobb blokk | szabad verem | teendő |
  |---|---|---|---|---|
  | figyelmeztetés | 20 kB | 8 kB | 512 B | figyelmeztetés (soros, web, Home Assistant, AI-elemzés) |
  | kritikus, 30 s-ig | 12 kB | 4 kB | 256 B | előbb a hálózat újraindul (a relék nem érintettek); ha 60 s alatt nem javul, szabályos újraindítás, amint a relék KI vannak |
  | vészhelyzet, 3 s-ig | 6 kB | 2 kB | 128 B | azonnali szabályos újraindítás: relék KI, mentés, újraindulás után (5 s) a relék visszakapcsolnak, ha be voltak |

  - Normál futásnál a szabad belső RAM kb. 150–200 kB (C3), illetve 200–280 kB (S3), így a határok messze vannak; az S3 PSRAM-ja nem számít bele (a WiFi nem használhatja).
  - Hurok ellen: 3 egymás utáni memória-újraindítás után csak figyelmeztet; 1 óra zavartalan futás nullázza a számlálót. Újraindulás után esemény megy a Home Assistantnak.
- a futásidő és az események életkora 64 bites órával számol; a Home Assistant csomag a 10 percnél régebbi eseményt (pl. hosszú MQTT-kimaradás után) nem elemzi.

## Firmware-frissítés WiFi-n (OTA)

*`WIFI_OTA true` mellett.* A `.bin` fájl: Arduino IDE → Vázlat → **Lefordított bináris exportálása** (a sketch mappájában, a `build/...` alatt: `erosito_bekapcs_trigg.ino.bin`).

- **`HOME_ASSISTANT true`:** a normál weboldalon (IP-cím / `erosito.local`, bejelentkezve) a „Firmware frissítése” részben, vagy az iOS-appban (Firmware frissítése: .bin a Fájlok appból).
- A feltöltést állapotsáv mutatja (százalék, MB, majd „Ellenőrzés és mentés…” és az eredmény).
- **`HOME_ASSISTANT false`:** csak a szerviz-AP-n (lásd lent).
- Csak **kikapcsolt** erősítőnél; a feltöltés alatt és utána semmi nem kapcsolhat be. Sikeres feltöltés után az ESP újraindul, a relék **KI maradnak** (a trigger következő aktív éle, a gomb vagy a távoli parancs kapcsol be). Hibás / más lapra fordított fájlt az ESP elutasít, a régi program fut tovább. Megszakadt feltöltés után 2 perccel a tiltás feloldódik.
- **Partíciós tábla:** két programterület kell (OTA). Az Arduino IDE-ben, Eszközök → Partition Scheme:
  - **XIAO ESP32-C3:** **Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)** – az alapértelmezett (1,2 MB-os) séma is OTA-s, de a WiFi + weboldal + MQTT program szorosan fér bele;
  - **XIAO ESP32-S3:** az alapértelmezett **Default with spiffs (3MB APP/1.5MB SPIFFS)** jó.
  - Ugyanezek fájlként: `partitions/partitions_c3.csv`, `partitions/partitions_s3.csv` (a megfelelőt `partitions.csv` néven az `.ino` mellé másolva az IDE azt használja; a Partition Scheme ekkor is a fenti legyen, mert a méretkorlátot az IDE onnan veszi). Az NVS a helyén marad, a beállítások megmaradnak.
  - A partíciós tábla csak **USB-s** feltöltéssel változik; az első OTA-s programot USB-n kell feltölteni.

## Szerviz-AP és eseménynapló (Home Assistant nélkül)

*`HOME_ASSISTANT false` és `WIFI_OTA` vagy `EVENT_LOG` true mellett.* Normál üzemben a WiFi teljesen ki van kapcsolva.

- **Indítás:** gomb 5–8 s nyomás, majd elengedés (a LED 5 s-nál gyorsan villog). A relék állapota nem változik.
- **Csatlakozás:** WiFi `Erosito-XXXX`, jelszó: `AP_PASS` (`secrets.h`, alapból `erosito123`); a telefon magától megnyitja az oldalt (vagy: http://192.168.4.1), felhasználó `admin`, jelszó ugyanaz.
- **iPhone, frissítéshez:** a magától felugró bejelentkező ablakban a fájlválasztás nem mindig működik. Ilyenkor: Mégse → **Használat internet nélkül**, majd Safariban http://192.168.4.1. A napló a felugró ablakban is olvasható.
- **Oldal:** állapot, hiba, hűtőborda, firmware-verzió, indulások száma, **eseménynapló** (`EVENT_LOG`), **frissítés** (`WIFI_OTA`).
- **Leállás:** 15 perc után, vagy ha 5 percig nincs csatlakozott kliens (frissítés közben nem áll le). Utána a WiFi KI.
- **Eseménynapló:** az utolsó 24 esemény (be / ki és oka, hibák, hálózatkiesés, figyelmeztetések, indulás és oka, frissítés), legújabb elöl, „indulás sorszáma · idő az indulástól” formában (órája nincs). NVS-ben tárolódik: hibánál / kiesésnél azonnal, egyébként félóránként és újraindítás előtt menti, így áramszünet után is megvan. Az ismétlődő azonos eseményt (pl. beragadt gomb) egy sorba vonja össze (×N), hogy ne koptassa a flash-t.

## Fordítás

- Arduino-ESP32 core 3.x vagy újabb (fejlesztve: **4.0.0 / ESP-IDF 6.1**), alaplap: **XIAO_ESP32C3** vagy **XIAO_ESP32S3** (más alaplapra a program nem fordul le)
- Eszközök → **USB CDC On Boot: Enabled** (`AMP_PROTECTION true` mellett kötelező: a D6 / D7 a soros port lábai, enélkül a program nem fordul le)
- A program elején: `HOME_ASSISTANT` (hálózat), `AMP_PROTECTION` (hangszóróvédő, tápfigyelés, hűtőborda, lábkiosztás), `WIFI_OTA` (WiFi-s frissítés), `EVENT_LOG` (eseménynapló) be / ki; a `FW_VERSION` a firmware verziója (weboldal, app, Home Assistant, soros napló).
- Partition Scheme: lásd „Firmware-frissítés WiFi-n”.
- Soros napló 115200 baud. Az `s` parancs a hálózatfigyelő optó LOW mintaszámát is kiírja (bekapcsolt állapotban normálisan kb. 28–37).
- `MAINS_CHECK = true`: optó nélkül állítsd `false`-ra.

## Tesztek

A firmware ESP nélkül, a gépen is tesztelhető: `tests/run_all.sh` (gyors) vagy `FULL=1 tests/run_all.sh` (teljes, többhetes szimulációval). Részletek: [tests/README.md](tests/README.md).

A gyors teszteket és a valódi fordítást (C3 és S3, a kapcsolók négy fő változatával, figyelmeztetés nélkül) a GitHub is lefuttatja a program vagy a tesztek minden módosításakor: `.github/workflows/firmware.yml`.
