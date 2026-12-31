# Átnézés – 2026. december 31.

- **Branch:** `claude/atnezes-2026-12-31` (a `main` 0b7d518 állapotából). PR nincs, semmi nincs beolvasztva.
- **Verzió:** 2026.12.02 → 2026.12.31
- **Röviden:** a relék alap-időzítése és a védelmek rendben vannak. Amit találtam, az nagyrészt a ritkább helyzetekben jött elő. A legfontosabb: **a kézzel kikapcsolt erősítő magától visszakapcsolhatott**, ha a trigger végig aktív maradt.

A változtatásokat így tudod egyben megnézni:
`https://github.com/manszabi/erosito_kapcs/compare/main...claude/atnezes-2026-12-31`

---

## 1. Javított hibák

A „mérve" szóval jelölt hibákat a szimulátorban, a régi programmal is előidéztem.

### Magától bekapcsolt

| # | Mi volt a baj | Mikor jön elő | Javítás |
|---|---|---|---|
| 1 | **A kézzel kikapcsolt erősítő magától visszakapcsolt** (mérve, öt helyzetben). | Ha a trigger végig aktív, és a kikapcsolás után lejár valamelyik automatika: egy hiba utáni tiltás, a sorozatos hálózatkiesés 10 perces nullázása, a hűtőborda hűlési ideje vagy az áramszünet utáni várakozás. | A program megjegyzi, hogy az utolsó kézi parancs kikapcsolás volt. Ilyenkor csak a trigger új aktív éle, a gomb vagy a távoli bekapcsolás kapcsolhat be. |
| 2 | **A távoli kikapcsolás elveszett** (mérve): az erősítő pár másodperc múlva visszakapcsolt. | Ha a weboldalról, az appból vagy a Home Assistantból éppen hibavillogás vagy tiltás alatt küldted. | A kikapcsolás ilyenkor is érvényes. |
| 3 | WiFi-s frissítés után az erősítőnek kikapcsolva kellene maradnia, de egy későbbi hiba tiltásának végén mégis bekapcsolt (mérve). Ugyanez a memória miatti újraindulás után. | Aktív trigger mellett, ha az újraindulás után hibajelzés jön (például 3 rövid gombnyomás). | Az 1. pont szabálya az ilyen újraindulásokra is vonatkozik. |

### Relék

| # | Mi volt a baj | Mikor jön elő | Javítás |
|---|---|---|---|
| 4 | **Kimaradhatott a lágyindítás:** az RL2 azonnal, 0 ms-mal az RL1 után húzott be (mérve). | Csak `MAINS_CHECK = false` (optó nélküli) változatban, ha a bekapcsolás közben éppen lépett az ezredmásodperc-számláló. A te változatodban (`true`) az optó igazolása ezt kizárja. | A számítás friss időt használ. |
| 5 | **Hálózat nélkül több mint 1 másodpercig behúzva maradt az RL1** (mérve: 1,1 s, a szándékolt legfeljebb 0,3 s helyett). | Ha éppen áramkimaradás közben kapcsolt be, és ugyanabban a pillanatban egy bemenet is hibát jelzett. | A hibavillogás alatt a „meg sem jött a hálózat” esetet is figyeli, és azonnal elenged (0,19 s). |

### Frissítés, weboldal, app

| # | Mi volt a baj | Mikor jön elő | Javítás |
|---|---|---|---|
| 6 | **S3-on a WiFi-s frissítés „elakadt” hibával megszakadhatott**, pedig folyt (mérve). | Ha egy adatdarab éppen az ellenőrzés közben érkezett; az S3-on a feltöltés a másik magon fut. | Az elakadás ellenőrzése előbb a feltöltés idejét olvassa ki, utána az órát. |
| 7 | **A 32 bájtnál hosszabb weboldal-jelszó levágva mentődött**, a beírt jelszóval nem lehetett belépni (mérve). | Hosszú vagy ékezetes jelszónál (az ékezetes betű 2 bájt). A WiFi név és az MQTT-adatok is csonkulhattak. | A túl hosszú érték nem kerül mentésre, és a válasz megnevezi a mezőt. |
| 8 | A bejelentkezési süti vége levágódott, így a `SameSite=Strict` beállítás érvénytelen volt (mérve). | Mindig. | A süti teljes. A főoldal megnyitása a régi, csonka sütit is kijavítja, és újabb egy évre megújítja. |
| 9 | iPhone-app: jelszócsere után a régi jelszónál maradt, pedig az erősítő az újat elfogadta. | Rövid, ékezetes új jelszónál: az app karaktert számolt, az erősítő bájtot. | Az app az erősítő válaszát veszi alapul. |

### Home Assistant, MQTT

| # | Mi volt a baj | Mikor jön elő | Javítás |
|---|---|---|---|
| 10 | Szó nélkül nem csatlakozott, ha az MQTT cím elől hiányzott az `mqtt://` (mérve). | `192.168.1.10` formában megadott címnél. | Az előtagot magától kiegészíti. |
| 11 | Ha az MQTT-kliens indítása nem sikerült, újraindításig nem próbálta újra (mérve). | Hibás címnél vagy kevés memóriánál. | 10 másodpercenként újrapróbálja, és egyszer naplózza. |
| 12 | Az MQTT kikapcsolása vagy a cím cseréje után a Home Assistant továbbra is elérhetőnek mutatta az erősítőt (mérve). | Szabályos bontásnál a bróker nem küldi ki a „végakaratot”. | Bontás előtt kimegy az `offline`. |
| 13 | Hosszú MQTT-kiesés alatt a **legújabb** események vesztek el (mérve). | 16-nál több eseménynél. | A legrégebbi esik ki. |
| 14 | A hangszóróvédő, a tápfigyelés és a hőkapcsoló érzékelői a Home Assistantban maradtak (mérve). | Ha az `AMP_PROTECTION` `true` volt, és `false`-ra váltottál. | A program törli őket. |
| 15 | A heti AI-összefoglaló hibával leállt. | Ha az ESP még egyszer sem küldött állapotot. | A csomag ilyenkor kihagyja a futást. Az AI-nak küldött leírásban a hőkapcsoló iránya is fordítva állt, javítottam. |

### Napló

| # | Mi volt a baj | Mikor jön elő | Javítás |
|---|---|---|---|
| 16 | Az eseménynaplóból (`HOME_ASSISTANT false`) kimaradhatott a második hiba: csak fél óra múlva mentődött, így áramszünetnél elveszett (mérve). | Ha két hiba 30 másodpercen belül jött. | Legkésőbb 30 másodperccel az előző mentés után ez is a flash-be kerül. |
| 17 | A túl hosszú naplósor sortörés nélkül maradt, a következő sor hozzáíródott (mérve). | Hosszú MQTT-címnél, az `s` parancsnál. | A levágott sor vége `...` és sortörés. |

---

## 2. Viselkedésváltozások – ezekre figyelj

- **Kézi kikapcsolás után nincs automatikus visszakapcsolás.** Eddig a sorozatos hálózatkiesés 10 perces nullázása a gombbal kikapcsolt erősítőt is visszakapcsolta, és ezt egy teszt így is várta el. Hibának tekintettem, a tesztet átírtam. Ha szándékos volt, szólj.
- **Az `AMP_PROTECTION` a programban `false`.** Ez a te december 3-i beállításod, nem nyúltam hozzá, de a README és a kapcsolási rajzok a `true` változatot írják le. A kettő lábkiosztása eltér (a gomb D2 vagy D9). A README-be tettem egy figyelmeztetést; **feltöltés előtt nézd meg**.
- `AMP_PROTECTION false` mellett a Home Assistantból eltűnik öt érzékelő (hangszórók, DC, bal és jobb táp, hűtőborda), ha korábban ott voltak. `true`-ra visszaváltva újra megjelennek.
- A túl hosszú beállítást a weboldal és az app elutasítja, nem vágja le.
- A figyelmeztetések szövege „Öregedés” helyett „Figyelmeztetés”, mert a kevés memóriát is ez jelzi. Ha saját automatizálásod erre a szóra keres, írd át.

## 3. Modernizálás, rendbetétel

- **Verziók:** a program a legfrissebb ESP32 core 4.0.0-val fordul. Az iOS-munkafolyamat GitHub Actions-lépései `@v4`-ről `@v7`-re kerültek.
- **Új GitHub-munkafolyamat** (`firmware.yml`): minden programmódosításkor lefuttatja a teszteket, és C3-ra és S3-ra is lefordítja a négy fő változatot. Figyelmeztetésnél is hibát jelez.
- **Fordítói figyelmeztetés:** eddig változattól függően 1–2 volt, most egy sincs.
- **Tesztek:** a `tests/run_all.sh` a jelenlegi, `AMP_PROTECTION false` állású programmal a védelmes változatokat rosszul állította elő, ezért hibásan bukott. Most a kapcsolók állásától függetlenül működik, és párhuzamosan fut: 4 magon 1 perc alatt végez (a soros változat 3,5 perc volt).
- Új tesztek minden fenti programhibára (75-ös csoport), és a véletlenszerű terheléses teszt is figyeli, hogy kézi kikapcsolás után ne kapcsoljon vissza.
- A README, a `tests/README.md`, az ESP-panel rajzának egy megjegyzése és a program lábkiosztás-megjegyzései a mostani alkatrészeket és működést írják le.

## 4. Amit nem változtattam meg, de érdemes eldöntened

1. **Adj meg saját `AP_PASS`-t a `secrets.h`-ban.** A repó nyilvános, az alapjelszó (`erosito123`) benne van. Ezzel a közelben bárki csatlakozhat a beállító hálózathoz, és ha a weboldalnak nincs külön jelszava, kapcsolhatja az erősítőt. **Ezt javaslom elsőként.**
2. **Az áramszünet utáni 2 perces várakozás alatt gombbal nem lehet kikapcsolni.** Ha ez alatt a gombbal bekapcsoltad, a második nyomás hatástalan (a README is így írja; a weboldalról megy). Szerintem a kikapcsolásnak mindig működnie kellene.
3. **Újraindulásnál a kézi kikapcsolás elfelejtődik.** Áramszünet vagy fagyás után aktív triggerre az is bekapcsol, amit előtte kézzel kikapcsoltál. A fagyásra volna egyszerű megoldás (a kikapcsolás megjegyzése az RTC-memóriában).
4. **Az `ESPmDNS` könyvtárat az Arduino IDE nem veszi fel**, mert csak feltételesen szerepel a programban; mindig a beépített válaszoló fut. Ez jól működik és kb. 40 kB-tal kisebb, ezért hagytam. Ha a hivatalos könyvtárat szeretnéd, feltétel nélküli `#include` kell.
5. **Titkosított MQTT (`mqtts://`) nincs.** Otthoni hálózaton nem gond; ha a bróker az interneten van, kellene hozzá a tanúsítvány kezelése.

---

## 5. Ellenőrzés

| Mit | Eredmény |
|---|---|
| Gyors tesztsor | MINDEN TESZT RENDBEN (57 s) |
| Teljes tesztsor (`FULL=1`) | MINDEN TESZT RENDBEN (11 perc): 24 órás véletlen terhelés 5 maggal, 3 újraindulás-okkal és 8 programváltozattal, 28 napos valósághű és 55 napos folyamatos futás, 0 szabálysértés |
| Az új tesztek a régi programon | a „mérve” jelű hibáknál mind elbukik |
| A relék alap-időzítése (19 forgatókönyv × 8 változat) | változatlan |
| Terheléses teszt a kézi kikapcsolás új szabályával | a régi program megsértette, a javított nem |
| Valódi fordítás (core 4.0.0): C3 három, S3 egy változatban | 0 figyelmeztetés; a jelenlegi beállítással 1 270 875 bájt, a hely 64%-a |
| Home Assistant csomag | a sablonok lefutnak, állapot nélkül is |
| Kapcsolási rajzok és README | összevetve, egy elavult megjegyzést javítottam |

**Amit nem tudtam kipróbálni:** valódi ESP-t, relét és hálózati feszültséget, a valódi Home Assistantot és az iPhone-appot. Az első feltöltés után érdemes egyszer végignézni: bekapcsolás triggerrel, kikapcsolás gombbal, és hogy a trigger újraindítására visszakapcsol.
