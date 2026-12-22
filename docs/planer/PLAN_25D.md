# Midsommarnattens tjuv i 2,5D: papperteatern

Status: **byggd 2026-12-15, och standard.** Hela spelet går i 2,5D och är mätt i Chromium och Safari. Macen är fryst på `mac-1`, och SVG-ritningen finns som den klassiska versionen under `klassisk/` (Steg 7). Filmen av hela spelet i 2,5D är gjord och genomgången (steg 9).

## Beslutet (alternativ A)

- 2,5D är bara ett nytt sätt att rita. Kärnan (`core/`), ögonblicksbilden (`SNAP_VERSION` 12), nätspelet, reläet och Mac-versionen ändras **inte** i det här arbetet. Fingeravtrycket (`net_fingerprint`) är oförändrat, så korsspelet med Macen fungerar som i dag i SVG-webben.
- När alla regioner finns i 2,5D fryses Macen på grenen `mac-1`, och den nuvarande SVG-webben blir `klassisk/`, så som [UTGAVELINJE.md](UTGAVELINJE.md) beskriver. Det görs inte nu.
- Fram till dess byggs 2,5D på `main` bakom en egen adress. SVG-ritningen är standard och är reserven där 2,5D inte är klart.

### Stilen: papperteater i 2,5D

- Spelet spelas åt sidan som i dag. Världen ritas med three.js: kulisser i djup, dimma, ljus som är bakat i förväg i Blender och några få ljus i realtid (lyktor, fönster). Kameran får visa djup och svepa lite, men aldrig styras in i bilden.
- Figurerna och väsendena är platta pappersdockor: ettans SVG-ritning görs till bilder med vit klippkant, lite skuggning och papperskorn. De ritas inte om.
- En tunn blyertskontur runt det som är nära, som ettans Blender-bakgrunder.
- Kulisserna kommer från de befintliga SVG-formerna genom Blender (`tools/bilder/bg_blender/regioner.py`), så att ettans stil finns kvar.

### Reglerna

- Ritaren läser samma ögonblicksbild och samma mjuka mellanbilder (`snapBetween`) som SVG-ritningen. Inga regler räknas i ritaren.
- **2,5D spelar inte med Macen**, bara med andra på webben (beslut 2026-12-15). Den som vill spela med en Mac gör det från SVG-webben, och efter frysningen från `klassisk/`. Därför behöver 2,5D inte ta hänsyn till vad Macen ser. (Ersätter den första regeln, att 2,5D i nätspel med en Mac inte fick visa mer än Macen ser.)
- Menyer, sagoboken och skärmtexterna ligger kvar i SVG ovanpå 3D-bilden.
- three.js är en låst version i repot (`platform/web/three/`, 0.187.0), inte en länk till ett CDN.
- Allt som sparas under `msnt-` fungerar precis som i dag. 2,5D sparar ingenting.
- Det ska gå bra på en vanlig laptop. Bildfrekvensen mäts och skrivs ner (nedan).

## Stegen

1. **Provbanan** (byggd): Trädgården 1-1 i 2,5D på `?3d`. Allt annat är oförändrat.
2. **En region i taget** (byggd 2026-12-15, se Steg 2–6 nedan; de numreras efter arbetet, inte efter den här listan). Varje region får sina kulisser i djup, sina ljus och sina väsen som dockor. Tills en region är klar ritar SVG den, också på `?3d`. Föreslagen ordning: Skogen, Tjärnen, Myren, Berget, Kullen, sedan färdbanorna, bonusbanorna, titeln och slutet.
3. **Frysningen** (byggd 2026-12-15, Steg 7) enligt [UTGAVELINJE.md](UTGAVELINJE.md): `mac-1` skapas, och `mac/` och `klassisk/` byggs från den grenen i Pages-flödet.
4. **2,5D som standard** (byggd 2026-12-15, Steg 7). Adressen vänds: `main` ritar i 2,5D, och den som vill se SVG-ritningen öppnar `klassisk/`.
5. **Först därefter** får kärnan ändras på `main`, för saker som bara 2,5D-versionen kan visa. Ändras kärnan får `main` ett annat fingeravtryck än `mac-1`, och då spelar webben i 2,5D inte längre med den klassiska webben heller.

## Så lever 2,5D och SVG sida vid sida

*Sedan steg 7 är 2,5D standard: det som här sägs om `?3d` gäller nu sidan utan adress, och det som sägs om sidan utan adress gäller `?3d=0`.*

- **Adressen.** `?3d=0` slår av 2,5D, på samma sätt som sidans andra adresser (`?jul=0`, `?kod=`, `?capture`, `?trailer`, `?film`). Den kan kombineras, till exempel `?jul=0&3d=0`. Med `?capture` eller `?trailer` slås 2,5D aldrig på, så Macens bilder och trailrarna är oförändrade. `?film` är nu i 2,5D. Jämförelsefilmen (`tools/film/jamfor_25d.mjs`) visar `?film&3d=0` bredvid `?film`.
- **Med `?3d=0`** laddas varken three.js eller ritaren, ingen canvas skapas och CSS-reglerna för 2,5D gäller inte. Ändringen i `index.html` är en flagga, en variabel som minns vilken bakgrund som visas (`bgNow`), ett anrop per bildruta när ritaren finns, och CSS under `#stage.tredee`.
- **Annars** hämtar sidan `tredee/tredee.js` först när kärnan är laddad. Går det inte (ingen WebGL, ett fel) ritar SVG som vanligt. 2,5D är på där bakgrunden är byggd för 2,5D (alla regioner, bonusbanorna, titeln och slutet, midsommar och jul) och bilderna är laddade, och i gruvvagnen (se Steg 5). Inte med `?capture`. Annars ritar SVG, utan att något annat ändras. Byter bakgrunden mitt i en bana (sista banan i en region) går bilden tillbaka till SVG där.
- **Inbjudningslänkar** bär inte med sig `?3d=0`. Var och en väljer själv hur den vill se spelet. Spelet och nätet är desamma.
- **Nätspel i 2,5D bara med webben.** I 2,5D visas inte Macar och SDL-versionen i listorna "Väntar just nu" och "i närheten" (sorten som reläet redan skickar: 0 webben, 1 Mac, 2 SDL). Ansluter de ändå, med en kod eller via snabbspel, avbryter webben med texten "Medspelaren spelar på en Mac eller i en annan version än webben. Den här versionen spelar bara med andra på webben. Öppna den klassiska versionen, thohig.github.io/arcadesv/klassisk/, för att spela med dem." Macen får då samma besked som när medspelaren går. Reläet och kärnan är oförändrade. Snabbspel kan därför fortfarande para ihop en 2,5D-spelare med en Mac, som sedan avvisas. Det går bort först när reläet får veta vilka som spelar i 2,5D.

## Hur provbanan är byggd

Filerna: `platform/web/tredee/tredee.js` (ritaren) och `platform/web/three/` (three.js 0.187.0 med licens och kontrollsummor). `platform/web/CMakeLists.txt` kopierar båda till `site/`. `stamp.cmake` ger `tredee.js` en egen kontrollsumma i adressen, så att en webbläsare aldrig blandar en ny sida med en gammal ritare.

### Spelplanet sitter fast

Spelplanet är den del av världen som SVG-bilden visar (`frameView`). 3D-kameran har en asymmetrisk projektion (ett "fönster"), som gör att just den rektangeln alltid hamnar exakt på samma ställe på skärmen. Ögat får röra sig: lite bakom kamerans rörelse, lite uppåt när spelarna hoppar och en långsam gungning. Då rör sig bara kulisserna bakom planet mot varandra, och spelplanet står still. Därför visar 2,5D i dag aldrig mer av det spelbara än SVG visar. Sedan 2,5D inte längre spelar med Macen är det ett val av stil och inget krav. Steg 3 gav kameran större frihet: se där.

Med ögat stilla är bilden nästan densamma som SVG-bilden, vilket gör det lätt att jämföra.

### Kulisserna

- Himlen (`sky.svg`) och de fem Blender-lagren (`l0.webp`–`l4.webp`) är skivor i djup. Varje skiva står på det avstånd som ger samma parallax som i SVG (8, 16, 28, 42 och 60 % av kameran) och är förstorad så att den täcker samma yta. Sidans egna `#far` och `#near` (stugorna, björkarna och staketet i Trädgården) ritas en gång till bilder och blir två skivor till.
- Skivorna ritas i samma ordning som i SVG, inte efter djup, så att bilden blir densamma.
- Dimma efter djup (mot himlens färg vid horisonten), ett fint papperskorn och stjärnorna från SVG på himlens djup.
- **Ljus i realtid:** stugornas fönster, Tomtens lykta och lyktorna. De lyser upp kulisserna runt sig och flämtar lite. Ljuset räknas som publiken ser det: både ljuset och kulissen projiceras på spelplanet, så att ljuset hamnar där lyktan syns.

### Pappersdockorna

Figurerna stannar i SVG-bildens spelplan, på sin plats bland lagren. De ritas som förut, men med ett SVG-filter som gör dem till pappersdockor:

- Det som är fast (mer än halvt täckande: ett svagt sken, som Tomtens lykta på snön, får ingen kant) får en vit kant på 2,2 enheter, en blyertslinje utanför och en mjuk skugga snett bakom. En figur som har månljuset (`figlit`) får båda i samma filter (`tdPaperLit`), de andra `tdPaper`.
- Filtret ligger på den levande figuren, så varje pose är alltid den rätta. Inga bilder görs eller sparas.
- Gäller Lasse, Majken, Stina, Mosslurven, talgoxen och Tomten, och från steg 2 väsendena (`#enemies`) och Skogsrået med sin tvilling av löv.
- Figurerna har inget eget papperskorn. Kornet (`feTurbulence`) kostade en tredjedel av bildrutorna på en M4 (38–49 bilder/s i stället för 60), och en liten kornbild (`feImage`/`feTile`) var ännu dyrare. Kulisserna har sitt korn.

*Ändrat i steg 2.* I steg 1 gjordes varje pose till en bild med kant, skugga och korn i en arbetstråd, och bilderna sparades. Med väsendena i Skogen hann bilderna inte med: i vissa 5-sekundersperioder visade upp till 74 % av dockorna en gammal pose medan den nya ritades. Det syntes som figurer som hackade eller stod stilla mitt i ett steg. Filtret har inte det felet och är billigare.

### Mätningar

På en MacBook Air med M4 (16 GB), i Claudes inbyggda webbläsare (Chromium), fönstret 1280×720, Trädgården 1-1 med båda spelarna springande åt höger, 5 sekunder per mätning:

| | Bilder/s | 95 % av bildrutorna under | Bildrutor över 20 ms |
| --- | ---: | ---: | ---: |
| 2,5D | 60,1 / 60,0 | 18,0 / 17,4 ms | 3 / 1 av 301 |
| SVG på samma sida | 60,0 / 60,0 | 17,1 / 17,2 ms | 1 / 0 av 301 |

Båda når skärmens tak, 60 bilder/s. Ritaren själv tog 0,6 ms per bildruta. (Mätt med steg 1:s sparade dockbilder; med filtret från steg 2, se Steg 2.)

Safari mättes i steg 6.

**Dockkanten som vektor, provad och förkastad 2026-12-15.** Idén var att rita den vita kanten, blyertsen och skuggan som vanliga ytor i stället för som filter, så att Safari skulle slippa filtren. Att färga om `<use>`-kopior av figuren går inte: kopiorna behåller delarnas egna färger. Det som fungerar är en mask med `mask-type: alpha` över åtta kopior förskjutna runt figuren. Bilden blev som SVG-filtrets, men i Safari (M4, fönstret 1261×622, spelfilmen `?film&fps` 2,5 minuter in, samma ställe) gav CSS-skuggorna 59,0 bilder/s med 12 % av bildrutorna över 20 ms, och vektorkanten 24,5 bilder/s med alla över 20 ms. Safari ritar maskerna långsamt, så CSS-skuggorna står kvar. Koden togs bort.

Fler mätningar (Firefox, en svagare dator) är strukna, beslut 2026-12-15.

### Kontrollerat

- `ctest` (core_tests) går igenom, och `core_selftest` ger samma rader som `tools/prov/web_selftest.mjs` mot WebAssembly (samma jämförelse som CI-jobbet `web`).
- `core.wasm` och `core.js` är byte för byte desamma som när 02ab838 byggs för sig, och fingeravtrycket är `3b10ac42` i båda.
- Sidan utan `?3d` hämtar varken `three/` eller `tredee/`, skapar ingen canvas och visar alla SVG-lager som förut.
- Jämförelsebilderna togs i samma sidladdning med `MSNT_3D.svgOnly(true)`, så att slumpad dekor och figurernas lägen är desamma. Med `MSNT_3D.sweep(x, y)` hålls ögat stilla, och `MSNT_3D.stats()` ger bildfrekvens och ritarens tid. Bilderna checkas inte in.

## Steg 2: Skogen

Skogen 2-1, Glidflykten 2-2 och mötet med Skogsrået 2-3, både julnatt och midsommarnatt, ritas i 2,5D på `?3d`.

- **Lagren i skivor.** `tools/bilder/bg_blender/regioner.py` har fått `--skivor N`. Formerna i ett lager delas i ritordning i N lika stora delar, och varje del renderas för sig med sitt eget bläck: `l0_s0.webp` … `l4_s2.webp` och `skivor.json` som säger hur många. Lagda på varandra blir skivorna samma bild som lagret (i genomsnitt 0,09 av 255 i skillnad per bildpunkt för Skogens l3; kanterna där två skivor möts skiljer sig mest). `l0.webp`–`l4.webp` rörs inte, och utan `--skivor` blir de byte för byte desamma som förut. Skogen är gjord med tre skivor per lager, 30 bilder och 812 kB för båda årstiderna:

      /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P tools/bilder/bg_blender/regioner.py -- skogen båda --lager l0,l1,l2,l3,l4 --skivor 3

- **Djupet.** Ritaren läser `bg/skivor.json`, som bygget samlar ur mapparnas `skivor.json` (`platform/web/skivor.cmake`), så att sidan inte frågar varje mapp och får 404 från dem som saknar skivor. Skivorna i ett lager ställs på djup runt lagrets eget: den mittersta på lagrets avstånd, den bakersta 35 % av vägen mot lagret bakom och den främsta 35 % mot lagret framför (l4 mot 80 %). Dimman följer med. Med ögat stilla rör sig skivorna i ett lager olika fort, så längre in i banan ligger stammarna och granarna inte där de ligger i SVG. Det är själva djupet: kulisserna har ingen bestämd plats i spelet.
- **Dockorna.** Väsendena (bland annat ugglan, grodan och vittran) och Skogsrået är dockor, och alla dockor ritas nu med filtret, se ovan.
- **Mätt** som i steg 1 (MacBook Air M4, 1280×720, datorn spelar, 5 sekunder per mätning, 2,5D före och efter SVG). Trädgården 1-1, Skogen 2-1 och Skogsrået 2-3, midsommarnatt: 2,5D 60 bilder/s med 95 % av bildrutorna under 17,8–18,2 ms och ingen bildruta över 20 ms. SVG 60 bilder/s med 95 % under 17,9–18,0 ms. Ritaren tar 0,3 ms per bildruta.
- **Jämförelsefilm.** `tools/film/jamfor_25d.mjs` gör en film med SVG till vänster och 2,5D till höger: två kopior av sidan med `?film` (datorn spelar från frö 1), med samma klocka och samma slump, så att båda alltid är på samma steg med samma dekor. Den blev `build/film/Forr_och_nu_25D_Skogen.mp4` (1920×1080, 50 bilder/s, ungefär 76 s): Trädgården 1-1, Skogen 2-1 midsommar och jul, Glidflykten 2-2 och Skogsrået 2-3.

      node tools/film/jamfor_25d.mjs <chrome-headless-shell> http://127.0.0.1:8653/ build-web/site build/film/encode_stream filmer/jamforelser/Forr_och_nu_25D_Skogen.mp4

- **Ett fel i ritaren stoppar inte spelet.** Kastar ritaren ett fel tar SVG över för resten av sidladdningen.
- **Kontrollerat** som i steg 1: `ctest`, `core_selftest` mot WebAssembly (samma), `core.wasm` oförändrad (`9ebfd562…`), fingeravtrycket `3b10ac42`, och sidan utan `?3d` hämtar inga skivor och inget av 2,5D.

Inte gjort i Skogen: löven som blåser förbi ligger kvar i spelplanet, inte i djup. Ljus i realtid finns bara från lyktorna och Tomten, eftersom Skogen inte har några fönster. Solstrimmorna i midsommarhimlen är fortfarande en del av himlen.

## Steg 3: en friare kamera

Sedan 2,5D inte spelar med Macen behöver spelplanet inte stå still på skärmen. Kameran styrs fortfarande aldrig av spelarna, men den följer dem som en kamera på en scen:

- **Utsnittet.** Bilden är alltid lite närmare än SVG-bilden: 1,16 gånger när spelarna står still och 1,04 när de springer. Den förs mot spelarna, mot den höjd de är på och lite framåt åt det håll de springer. Utsnittet håller sig alltid innanför det SVG-bilden visar. Därför syns inga tomma kanter, och man ser inget mer av banan än i SVG. Spelplanets grupper (`ride`, `world`, `fg`, `front`, `nightair`, `msgs`) ligger var och en i en egen grupp (`.tdCam`) på sin plats, och den gruppen får utsnittets skala och förflyttning. HUD:en, tonerna och vädret står still.
- **Ögat** sveper upp till 70 enheter åt sidan bakom kamerans rörelse och 24 upp och ner med spelarna (förut 26 och 14).
- **Kulisserna och himlen fortsätter uppåt** med sin översta rad, 160 enheter, så att ett sänkt öga aldrig visar deras överkant. 3D-bilden klipps där scenen slutar (y 0 till 460), och ovanför och nedanför är sidans egen färg som i SVG.
- Har datorn "minska rörelse" påslaget (`prefers-reduced-motion`) står kameran still, och bilden är densamma som SVG-bilden.
- **Mätt** (MacBook Air M4, 1280×720, panelen synlig): Skogen 2-1 och Glidflykten 2-2 60 bilder/s, med enstaka 5-sekundersperioder på 54–59 bilder/s. Lika ofta med fast zoom, och SVG föll själv en gång till 37 bilder/s på samma ställe, så det är något i spelet och inte kameran.
- Jämförelsefilmen gjordes om: `filmer/jamforelser/Forr_och_nu_25D_Skogen_kamera.mp4`.

## Steg 4: alla banor och ljus på figurerna

- **Alla regioner i skivor.** `regioner.py --skivor 3` har gjort l0–l4 i Trädgården, Tjärnen, Myren och Kullen, och l3–l4 i Berget (Bergets l0–l2 är handgjorda i `berget.py` och står som hela lager), midsommar och jul: 136 nya bilder, 4,2 MB med Skogens. Ritaren tar alla regioners bakgrunder och bonusbanornas (de senare utan skivor).
- **Alla sorters banor.** Jakterna, Näcken, ringen, trollet och kullen går i 2,5D. Hästen, Näcken och trollet är dockor. Ringens lyktgubbar är ljus och inte papper: de lyser som i SVG (som dockor kostade de också 8–13 bilder/s).
- **Färdbanorna** (flottarna, båten, skottkärran) går i 2,5D som SVG ritar dem: de bortre lagren lyfts 120 enheter och himlen 60, och de två närmaste döljs. Vagnen i gruvan och på Trädgården 1-2 har ingen bakgrund i SVG och stannar i SVG.
- **Bara figurer som syns är dockor.** Filtret kostar också där det inte syns: Myren har ett tjugotal väsen längs banan, och med alla som dockor gick den i 46–53 bilder/s. Nu får bara figurer inom bilden (och 160 enheter utanför) filtret.
- **Ljus på figurerna.** En figur nära en lykta (Tomtens, handlyktan, banans lyktor) blir ljusare och varmare och fladdrar i takt med ljuset på kulisserna: ett CSS-filter efter pappersfiltret (`brightness`, `sepia`, `saturate`), satt bara när ljuset ändras ett steg (5 %), eftersom varje ändring ritar om figuren. Lyktan lyser 190 enheter.
- **Rättat:** lyktornas läge för ljuset på kulisserna räknas tillbaka från utsnittet (steg 3 hade flyttat ljuset när kameran zoomade).

## Där provbanan skiljer sig från beslutet

Det här är val som gjordes för provbanan. **Beslut 2026-12-15: alla fyra står kvar.**

1. **Dockorna ritas i SVG-bilden, inte i WebGL.** Spelplanet har ett fyrtiotal SVG-lager som ligger både framför och bakom figurerna (marken, plattformarna, buskarna, dimman, skenet). Lades figurerna i WebGL skulle canvasen behöva ligga mellan två SVG-bilder. Som dockor i SVG-bilden får de rätt plats bland lagren och följer samma `frameView`. Det som går förlorat är att ljusen i realtid inte lyser på dem (SVG:ns eget sken gör det som förut) och att de inte kan vridas i djup. Flyttas hela spelplanet till WebGL i en senare region kan dockorna följa med.
2. **Dockorna görs med ett filter på den levande figuren, inte till bilder när sidan laddar.** Figurernas rörelser är steglösa (`pose`, `tomtePose`, `titPose`), så det finns ingen ändlig lista över poser att göra i förväg. Sparade bilder hann inte med (se Pappersdockorna). Med filtret är figuren alltid den rätta, men den har inget papperskorn.
3. **Kulisserna är ettans Blender-lager som de är**, ett lager per skiva. De är inte renderade om i fler skivor. Djupet syns när ögat sveper, men en skiva är fortfarande platt.
4. **Blyertskonturen** finns runt dockorna och i Blender-lagrens bläck. Det finns ingen kontur som räknas fram i bilden.

## Steg 5: titeln, slutet, Marans dröm och gruvvagnen

- **Titeln och slutet** (`titel`, `slut` och deras `_jul`) är kulisser som banornas: Blender-lagren, himlen och sidans egna `#far` och `#near`. Inramningen står still (ingen zoom eller panorering), så att menyn och Mosslurven vid glaset står där SVG har dem. Bara ögat gungar lite.
- **Marans dröm** är banans egna kulisser i drömmens färger. Sidans `#svg.dream` färgar inte canvasen, som ligger bakom SVG-bilden, så ritaren ger canvasen samma CSS-filter. Lyktorna lyser inte i drömmen, varken på kulisserna eller på dockorna: i SVG syns ingen lykta där, och ett ljus från en lykta som inte syntes lyste annars upp en ring mitt i bilden. Drömmens bana är spegelvänd och har egen dekor, så kulisserna görs om när drömmen börjar och slutar.
- **Gruvvagnen.** Tunneln är SVG-bildens egen (Blender, i perspektiv, `cartTunnelBlender`) och täcker allt bakom sig, så inga kulisser ritas där (`bare`). Figurerna är pappersdockor, inramningen följer dem som i de andra färdbanorna, och lyktorna lyser på dockorna.
- **Ett fel i lagren rättat.** Himlen och lagren skulle fortsätta uppåt med sin översta rad (`upTex`), men en `ShaderMaterial` läser inte texturens `repeat`. Hela bilden sträcktes därför ut till 135 % av sin höjd från marken och uppåt, så att hus och träd hamnade för högt och blev för stora, i alla banor sedan steg 1. Nu läser `FLAT_VS` upprepningen som `uvY`, och lagren ligger där de ligger i SVG.
- **Kontrollerat:** titeln (jul), slutet (jul), drömmen i Trädgården 1-1 (midsommar), gruvvagnen (bana 16) och Skogen jämförda med SVG i samma ögonblick. 60 bilder/s i gruvvagnen och 58 i Trädgården (MacBook Air M4). `ctest` går igenom, och kärnan är orörd.

## Steg 6: mätt i Safari, och dockor som Safari orkar med

**Mätaren.** `?fps` visar en ruta i hörnet: om 2,5D eller SVG ritar, vilken sorts dockor, fönstrets storlek, och för de senaste 5 sekunderna och den senaste minuten bilder/s, hur lång 95 % av bilderna högst är, andelen bilder över 20 ms och det längsta stoppet. `?film&fps` startar filmen av sig själv (datorn spelar båda från frö 1) och pausar inte när fönstret tappar fokus, så att en webbläsare som inget verktyg kan trycka tangenter i mäter hela spelet på samma sätt. Läs av rutan en gång efter en minut: en skärmbild av fönstret kostar själv bilder, och tätt tagna skärmbilder sänkte mätningen till ungefär 41 bilder/s också på en sagosida. En sida som inte syns (helskärm på en annan skrivbordsyta) ritas inte alls.

**Dockorna i tre sorter** (`tredee.js`, `paperKind`):
- *SVG-filter* (`tdPaper`, som förut): vit kant med `feMorphology`, blyerts och skugga. Fint och billigt i Chromium, men Safari ritar SVG-filter utan grafikkortet.
- *CSS-skuggor*: fyra hårda `drop-shadow` för den vita kanten, två mjuka för blyertsen och en för skuggan. Nästan samma bild; Safari får dem som standard. En skugga följer allt i figuren, också ett svagt sken, så med CSS-skuggor döljs figurens svaga, breda delar (mindre än halvt täckande och över 12 enheter: Tomtens lyktsken, en lyktas glöd). Annars fick de en vit skiva runt sig. Ljuset på kulisserna finns kvar. Jämförelsebilder i `filmer/jamforelser/Dockor_jamforelse_*.png`.
- *Av*: figurerna som i SVG. Lyktornas ljus på dem finns kvar.

Ligger 2,5D under 45 bilder/s i 4 sekunder slutar dockorna ritas som papper (av) för resten av sidladdningen. Förut stegade de SVG-filter → CSS-skuggor → av, men Chromium ritar CSS-skuggorna 3–10 gånger långsammare än SVG-filtret (2026-12-15, i appens Chromium 573×670: Glidflykten 2-2 54 bilder/s med SVG-filter mot 4,7 med CSS-skuggor, 1-1 54 mot 18, 2-1 40 mot 10), så i Skogen föll farten till 5–25 bilder/s innan dockorna stängdes av. Nu går Safari från CSS-skuggor till av och de andra från SVG-filter till av. De första 8 sekunderna efter att en banas kulisser byggts räknas inte, för då avkodas bilderna fortfarande. `&dockor=svg|css|0` håller en sort (då gäller ingen spärr), och `&dpr=1` sänker canvasens upplösning, för att mäta.

**Mätt** på en MacBook Air M4, Safari, med `?film&fps` från början av jakten (Trädgården 1-1 och skottkärreritten 1-2), midsommarnatt. Fönster 1413×718, helskärm 1470×871, båda med dubbel upplösning:

| | Bilder/s | 95 % under | Över 20 ms |
| --- | ---: | ---: | ---: |
| SVG, fönster | 59–61 | 23–25 ms | 7–10 % |
| 2,5D med SVG-filter, fönster | 48–53 | 23–38 ms | 8–24 % |
| 2,5D med SVG-filter, helskärm, en minut | 10–12 | 137 ms | 92 % |
| 2,5D med CSS-skuggor, helskärm, en minut | 49 | 33 ms | 21 % |
| 2,5D med CSS-skuggor, helskärm, de sista 5 s (ritten 1-2) | 58 | 17 ms | 1 % |
| 2,5D utan dockor, helskärm, en minut | 52–55 | 22–31 ms | 8–9 % |

Mätningarna i fönster gjordes med tätare skärmbilder och är något för låga. I Chromium (Claudes inbyggda webbläsare, samma Mac) går 2,5D med SVG-filtret i 58–60 bilder/s på alla banor. Med den första spärren (som räknade från första bilden) slogs dockorna av i Safari medan bana 1-1 laddades; därav väntetiden.

Fler mätningar (Firefox, en svagare dator, Safari längre in i spelet) är strukna, beslut 2026-12-15. Spärren och `?fps` finns kvar om det behövs.

## Vad som återstår

- [x] Ta ställning till punkterna ovan (alla fyra står kvar, 2026-12-15).
- [x] Låta `regioner.py` dela upp lagren i skivor (steg 2, `--skivor`).
- [x] Göra om Trädgårdens lager i skivor på samma sätt (steg 4, och Tjärnen, Myren, Berget och Kullen).
- [x] Väsendena (`#enemies`) och Skogsrået (`#rade`) som dockor (steg 2).
- [x] Näcken, hästen och trollet som dockor (steg 4).
- [x] Löven i Skogen och julnattens snö i djup (steg 8).
- [x] Stinas lykta och ljusmaskarna i Tjärnen och Myren som ljus (steg 7).
- [x] Irrblossen och ringens lyktgubbar som ljus (steg 8). (Bonusbanorna själva har inga egna ljuskällor utöver lyktorna.)
- [x] Dimman i Tjärnen, Myren och Kullen i lager, och kulisser framför spelplanet i hörnen (steg 8).
- [x] Färdbanorna och bonusbanorna (steg 4).
- [x] Titeln, slutet, Marans dröm och vagnen i gruvan (steg 5).
- [x] Mäta i Safari, i fönster och helskärm (steg 6).
- [x] three.js som minifierade filer (steg 7): 770 kB i stället för 2,1 MB, ungefär 200 kB komprimerade. Hur de är gjorda står i `platform/web/three/README.md`.
- [x] En film av hela spelet i 2,5D att gå igenom efter fel (steg 9).
- [x] ~~En knapp i sagoboken i stället för adressen~~: behövs inte, 2,5D är standard och SVG finns på `klassisk/` (steg 7).
- [x] Frysningen och 2,5D som standard (steg 7).

## Steg 7: fler ljus, frysningen och 2,5D som standard

- **Ljusen har sorter** (`LAMP_KINDS` i `tredee.js`): lyktorna som förut; Stinas lykta, mindre och svagare, med 30 % av styrkan på dagen och full styrka i mörka regioner och på julen; och ljusmaskarna i Tjärnen och Myren, små gula ljus som lyser som de blinkar. Bara de fem klaraste ljusmaskarna lyser, så att de aldrig tränger undan lyktorna bland de tolv ljusen. Med "minska rörelse" fladdrar inget ljus, också på kulisserna. Myren med Lasse och Stina: 8 ljus, 58 bilder/s (MacBook Air M4, Claudes inbyggda webbläsare).
- **Frysningen:** grenen `mac-1` från e32d3ab. Pages-flödet bygger Macen och den klassiska webben (`klassisk/`) från den, och testerna körs för båda grenarna (se [UTGAVELINJE.md](UTGAVELINJE.md)).
- **three.js minifierad:** sajten får bara `three.module.min.js` och `three.core.min.js` (esbuild 0.25.12), 770 kB i stället för 2,1 MB. Originalen ligger kvar i repot för att kunna jämföras med npm.
- **2,5D som standard:** sidan utan adress ritar i 2,5D, `?3d=0` ritar med SVG. Meddelandet till den som får en Mac som medspelare, Mac-sidan i titelmenyn och guiden `mac/` pekar till `klassisk/`.

## Steg 8: fördjupningen

- **Dimman i lager.** SVG:ns `#mist` (två bleka band som driver) dolds i 2,5D utan ersättning. Nu ligger fyra dimband på olika djup (8–60 % av kameran, `MIST` i `tredee.js`) i Tjärnen, Myren, Kullen, titeln och slutet, var och ett med sin egen drift och dimma efter djup. Med "minska rörelse" står de still. Tjärnens dimbankar, som döljer plattformarna, är spelets egna och ligger kvar i spelplanet.
- **Snö och löv i djup.** SVG-vädret ligger kvar framför. Bakom spelplanet faller dessutom snö i julnatten och blåser löv i Skogens vindpustar, i två grupper: mellan lagren l2 och l3, och framför l4. De bortre är mindre, långsammare och närmare dimmans färg.
- **Fler ljus.** Irrblossen och ringens lyktgubbar (Myren 4-3) lyser på kulisserna, kallt gröna; den rätta lyktgubben gyllene (`wisp` och `gold` i `LAMP_KINDS`).
- **Kulisser i hörnen.** Nertill i bildens hörn står papperskulisser i regionens färger: gräs (Trädgården, Kullen), ormbunkar (Skogen), vass med kaveldun (Tjärnen, Myren) och stenar (Berget), med snö på julen. De har dockornas vita klippkant, står på scenen och inte i banan (de rullar inte med) och rör sig bara lite mot ögat. De når ungefär upp till marken och döljer inget av spelet. Grenar som hängde in upptill provades men låg över HUD:ens hästar i hörnen och togs bort.
- **Mätt:** ritaren tar 1,6 ms per bild (CPU) i Skogen med allt på. Bildfrekvensen gick inte att mäta, eftersom Claudes inbyggda webbläsare var strypt (SVG ensamt 5 bilder/s).

## Steg 9: filmen av hela spelet i 2,5D

`filmer/hela-spelet/Midsommarnattens_tjuv_webb.mp4` (2026-12-15): hela jakten i 2,5D, 1610 s, samma spel som SVG-filmen (`…_webb_SVG.mp4`) bild för bild. Den gjordes med Chrome for Testing, som ritar 2,5D med Macens grafikkort (16 bilder/s, ungefär 85 minuter). Det fönsterlösa Chromium-skalet ritar med processorn och hade tagit över åtta timmar. En bild var åttonde sekund gicks igenom och jämfördes med SVG-filmen.

**Rättat:**
- **Lyktornas ljus och dockornas plats** räknades i skärmens bildpunkter i stället för i bildens enheter. `getCTM` tar med skalningen från bildens enheter till bildpunkter. Ljuset på kulisserna och på dockorna hamnade därför för långt åt höger och nedåt, i hela spelet. Värst var det i bonusbanorna, där Pappa tappade pappersklippkanten så fort han gick in i bildens högra halva, eftersom han räknades som utanför bilden. Nu räknas allt i bildens enheter (`toSvgUnits`).
- **De flytande texterna** zoomades med kameran (upp till 16 %) och gled upp i banans namn och i tipsraden, tydligast i bonusbanorna. De står nu utanför kamerans zoom, där sidan lägger dem.

**Som i SVG-filmen, alltså inga 2,5D-fel:** de mörka banden vid bonusbanorna (de är 4:3), irrblossens mörka skivor, grottaket i Berget och de flytande texter som redan i SVG ligger över varandra.

## Förslag till nästa steg

2,5D är standard (steg 7), fördjupad (steg 8) och genomgången på film (steg 9). Kvar är en mätning av bildfrekvensen med steg 8 i ett fönster som syns, och trailern Papperteatern ([PLAN_TRAILER3.md](PLAN_TRAILER3.md)).
