# Midsommarnattens tjuv i 2,5D: papperteatern

Status: **steg 1 byggt 2026-12-15** (provbanan, Trädgården 1-1, på adressen `?3d`). Resten är plan.

## Beslutet (alternativ A)

- 2,5D är bara ett nytt sätt att rita. Kärnan (`core/`), ögonblicksbilden (`SNAP_VERSION` 12), nätspelet, reläet och Mac-versionen ändras **inte** i det här arbetet. Fingeravtrycket (`net_fingerprint`) är oförändrat, så korsspelet med Macen fungerar som i dag.
- När alla regioner finns i 2,5D fryses Macen på grenen `mac-1`, och den nuvarande SVG-webben blir `klassisk/`, så som [UTGAVELINJE.md](UTGAVELINJE.md) beskriver. Det görs inte nu.
- Fram till dess byggs 2,5D på `main` bakom en egen adress. SVG-ritningen är standard och är reserven där 2,5D inte är klart.

### Stilen: papperteater i 2,5D

- Spelet spelas åt sidan som i dag. Världen ritas med three.js: kulisser i djup, dimma, ljus som är bakat i förväg i Blender och några få ljus i realtid (lyktor, fönster). Kameran får visa djup och svepa lite, men aldrig styras in i bilden.
- Figurerna och väsendena är platta pappersdockor: ettans SVG-ritning görs till bilder med vit klippkant, lite skuggning och papperskorn. De ritas inte om.
- En tunn blyertskontur runt det som är nära, som ettans Blender-bakgrunder.
- Kulisserna kommer från de befintliga SVG-formerna genom Blender (`tools/bg_blender/regioner.py`), så att ettans stil finns kvar.

### Reglerna

- Ritaren läser samma ögonblicksbild och samma mjuka mellanbilder (`snapBetween`) som SVG-ritningen. Inga regler räknas i ritaren.
- I nätspel där en Mac kan vara med visar 2,5D inte mer av det spelbara än Macen ser (`frameView`).
- Menyer, sagoboken och skärmtexterna ligger kvar i SVG ovanpå 3D-bilden.
- three.js är en låst version i repot (`platform/web/three/`, 0.187.0), inte en länk till ett CDN.
- Allt som sparas under `msnt-` fungerar precis som i dag. 2,5D sparar ingenting.
- Det ska gå bra på en vanlig laptop. Bildfrekvensen mäts och skrivs ner (nedan).

## Stegen

1. **Provbanan** (byggd): Trädgården 1-1 i 2,5D på `?3d`. Allt annat är oförändrat.
2. **En region i taget.** Varje region får sina kulisser i djup, sina ljus och sina väsen som dockor. Tills en region är klar ritar SVG den, också på `?3d`. Föreslagen ordning: Skogen, Tjärnen, Myren, Berget, Kullen, sedan färdbanorna, bonusbanorna, titeln och slutet.
3. **Frysningen** enligt [UTGAVELINJE.md](UTGAVELINJE.md), när alla regioner finns: `mac-1` skapas, och `mac/` och `klassisk/` byggs från den grenen i Pages-flödet.
4. **2,5D som standard.** Adressen vänds: `main` ritar i 2,5D, och den som vill se SVG-ritningen öppnar `klassisk/`.
5. **Först därefter** får kärnan ändras på `main`, för saker som bara 2,5D-versionen kan visa.

## Så lever 2,5D och SVG sida vid sida

- **Adressen.** `?3d` slår på 2,5D, på samma sätt som sidans andra adresser (`?jul=0`, `?kod=`, `?capture`, `?trailer`, `?film`). Den kan kombineras, till exempel `?jul=0&3d`. Med `?capture`, `?trailer` eller `?film` slås den aldrig på, så Macens bilder, trailrarna och filmerna är som förut.
- **Utan adressen** laddas varken three.js eller ritaren, ingen canvas skapas och CSS-reglerna för 2,5D gäller inte. Ändringen i `index.html` är en flagga, en variabel som minns vilken bakgrund som visas (`bgNow`), ett anrop per bildruta när ritaren finns, och CSS under `#stage.tredee`.
- **Med adressen** hämtar sidan `tredee/tredee.js` först när kärnan är laddad. Går det inte (ingen WebGL, ett fel) ritar SVG som vanligt. 2,5D är på bara där allt följande gäller: bakgrunden är byggd för 2,5D (nu `tradgarden` och `tradgarden_jul`), en plattformsbana (inte en färdbana), inte titeln eller sagoboken, inte Marans dröm och bilderna är laddade. Annars ritar SVG, utan att något annat ändras. Byter bakgrunden mitt i en bana (sista banan i en region) går bilden tillbaka till SVG där.
- **Inbjudningslänkar** bär inte med sig `?3d`. Var och en väljer själv hur den vill se spelet. Spelet och nätet är desamma.

## Hur provbanan är byggd

Filerna: `platform/web/tredee/tredee.js` (ritaren) och `platform/web/three/` (three.js 0.187.0 med licens och kontrollsummor). `platform/web/CMakeLists.txt` kopierar båda till `site/`. `stamp.cmake` ger `tredee.js` en egen kontrollsumma i adressen, så att en webbläsare aldrig blandar en ny sida med en gammal ritare.

### Spelplanet sitter fast

Spelplanet är den del av världen som SVG-bilden visar (`frameView`). 3D-kameran har en asymmetrisk projektion (ett "fönster"), som gör att just den rektangeln alltid hamnar exakt på samma ställe på skärmen. Ögat får röra sig: lite bakom kamerans rörelse, lite uppåt när spelarna hoppar och en långsam gungning. Då rör sig bara kulisserna bakom planet mot varandra, och spelplanet står still. Därför kan 2,5D aldrig visa mer av det spelbara än SVG visar, och regeln i `frameView` om en Mac i nätspelet gäller oförändrad.

Med ögat stilla är bilden nästan densamma som SVG-bilden, vilket gör det lätt att jämföra.

### Kulisserna

- Himlen (`sky.svg`) och de fem Blender-lagren (`l0.webp`–`l4.webp`) är skivor i djup. Varje skiva står på det avstånd som ger samma parallax som i SVG (8, 16, 28, 42 och 60 % av kameran) och är förstorad så att den täcker samma yta. Sidans egna `#far` och `#near` (stugorna, björkarna och staketet i Trädgården) ritas en gång till bilder och blir två skivor till.
- Skivorna ritas i samma ordning som i SVG, inte efter djup, så att bilden blir densamma.
- Dimma efter djup (mot himlens färg vid horisonten), ett fint papperskorn och stjärnorna från SVG på himlens djup.
- **Ljus i realtid:** stugornas fönster, Tomtens lykta och lyktorna. De lyser upp kulisserna runt sig och flämtar lite. Ljuset räknas som publiken ser det: både ljuset och kulissen projiceras på spelplanet, så att ljuset hamnar där lyktan syns.

### Pappersdockorna

Figurerna stannar i SVG-bildens spelplan, på sin plats bland lagren, men visas som bilder:

- Första gången en pose behövs ritas figurens SVG (med månljuset `figlit`) till en bild. En arbetstråd (`OffscreenCanvas`) klipper ut den: en vit kant runt det som är fast (ett svagt sken, som Tomtens lykta på snön, får ingen kant), en blyertslinje utanför, en mjuk skugga och papperskorn. Bilden sparas.
- En pose känns igen på figurens vridningar avrundade till 3° (6° på Tomten och talgoxen) och förflyttningar till en enhet. Högst 360 bilder sparas per figur.
- Tills en figurs första bild är klar ritas den som förut. En figur som klipps av världen (Mosslurven som sjunker i mossan) ritas också som förut.
- Gäller Lasse, Majken, Stina, Mosslurven, talgoxen och Tomten.

### Mätningar

På en MacBook Air med M4 (16 GB), i Claudes inbyggda webbläsare (Chromium), fönstret 1280×720, Trädgården 1-1 med båda spelarna springande åt höger, 5 sekunder per mätning:

| | Bilder/s | 95 % av bildrutorna under | Bildrutor över 20 ms |
| --- | ---: | ---: | ---: |
| 2,5D | 60,1 / 60,0 | 18,0 / 17,4 ms | 3 / 1 av 301 |
| SVG på samma sida | 60,0 / 60,0 | 17,1 / 17,2 ms | 1 / 0 av 301 |

Båda når skärmens tak, 60 bilder/s. Ritaren själv tar 0,6 ms per bildruta. En ny dockbild tar ungefär 5–6 ms på huvudtråden (SVG-figuren görs till en bitmapp), resten i arbetstråden. Nya poser kommer mest de första sekunderna och när någon gör något nytt. Efter en halv minuts spel hade ungefär 500 bilder gjorts.

Inte mätt: en svagare laptop, Safari och Firefox, och en hel 2560×1664-skärm. Det bör göras innan steg 2 är klart.

### Kontrollerat

- `ctest` (core_tests) går igenom, och `core_selftest` ger samma rader som `tools/web_selftest.mjs` mot WebAssembly (samma jämförelse som CI-jobbet `web`).
- `core.wasm` och `core.js` är byte för byte desamma som när 02ab838 byggs för sig, och fingeravtrycket är `3b10ac42` i båda.
- Sidan utan `?3d` hämtar varken `three/` eller `tredee/`, skapar ingen canvas och visar alla SVG-lager som förut.
- Jämförelsebilderna togs i samma sidladdning med `MSNT_3D.svgOnly(true)`, så att slumpad dekor och figurernas lägen är desamma. Med `MSNT_3D.sweep(x, y)` hålls ögat stilla, och `MSNT_3D.stats()` ger bildfrekvens, ritarens tid och antalet dockbilder. Bilderna checkas inte in.

## Där provbanan skiljer sig från beslutet

Det här är val som gjordes för provbanan. Användaren bör säga om de ska stå kvar:

1. **Dockorna ritas i SVG-bilden, inte i WebGL.** Spelplanet har ett fyrtiotal SVG-lager som ligger både framför och bakom figurerna (marken, plattformarna, buskarna, dimman, skenet). Lades figurerna i WebGL skulle canvasen behöva ligga mellan två SVG-bilder. Som dockbilder i SVG-bilden får de rätt plats bland lagren och följer samma `frameView`. Det som går förlorat är att ljusen i realtid inte lyser på dem (SVG:ns eget sken gör det som förut) och att de inte kan vridas i djup. Flyttas hela spelplanet till WebGL i en senare region kan dockorna följa med.
2. **Poserna görs när de först behövs, inte alla när sidan laddar.** Figurernas rörelser är steglösa (`pose`, `tomtePose`, `titPose`), så "alla poser" är inte en ändlig lista utan att poserna avrundas. Avrundningen och sparandet gör att resultatet blir detsamma efter de första sekunderna. Att göra de vanligaste poserna i förväg när sidan laddar går att lägga till.
3. **Kulisserna är ettans Blender-lager som de är**, ett lager per skiva. De är inte renderade om i fler skivor. Djupet syns när ögat sveper, men en skiva är fortfarande platt.
4. **Blyertskonturen** finns runt dockorna och i Blender-lagrens bläck. Det finns ingen kontur som räknas fram i bilden.

## Vad som återstår

- [ ] Ta ställning till punkterna ovan.
- [ ] Låta `regioner.py` dela upp de nära lagren (l3, l4) i flera skivor i djup, till exempel en per träd eller hus, och rendera djupet som en egen kanal, så att kulisserna får riktiga mellanrum.
- [ ] Väsendena som dockor: `#enemies`, Skogsrået (`#rade`), Näcken, hästen, trollet. De finns inte i 1-1.
- [ ] Ljus från fler källor: Stinas lykta, ljusmaskarna i Tjärnen och Myren, bonusbanornas ljus.
- [ ] Färdbanorna, bonusbanorna, titeln, slutet och Marans dröm.
- [ ] Göra de vanligaste poserna i förväg när en bana laddas.
- [ ] Mäta på en svagare laptop, i Safari och Firefox, och i helskärm. Sänka upplösningen på canvasen om det behövs.
- [ ] three.js som minifierad fil (2,1 MB i dag, ungefär 450 kB komprimerat), om Pages-bygget ska vara mindre.
- [ ] En knapp i sagoboken i stället för adressen, när det finns nog att visa.

## Förslag till nästa region: Skogen

Skogen (region 2) är den som vinner mest på djup: lager av granar och björkar som ska kunna ses mellan. Den kräver också det som provbanan saknar: väsendena som dockor (Skogsrået och skogens väsen), löven som blåser förbi i djup, och färdbanan Glidflykten 2-2, som ses från sidan och använder regionens lager. Det mesta av maskineriet återanvänds. Det nya är att `regioner.py` delar upp lagren i fler skivor.
