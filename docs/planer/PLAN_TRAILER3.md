# Trailer 3: "Midsommarnattens tjuv – Papperteatern"

Förslag 2026-12-15, **godkänt samma dag** med besluten nedan. **Byggd 2026-12-15:** `tools/trailer/make_papperteatern.sh` gör den till `filmer/trailrar/Midsommarnattens_tjuv_Papperteatern.mp4` (se [FILMER.md](../FILMER.md)). Kvar är punkt 4 i ordningen: användaren tittar och säger vad som ska ändras.

**Beslut 2026-12-15:**
- **45 sekunder**, inte 60.
- **Julnatten.** Hela trailern utspelar sig i julnatten: snö på djupet, julgranen där majstången stod, Tomten och julens instrument. Då blandas inga årstider, och den kan visas nu, i december.
- **Spelets egna figurer** som pappersdockor.
- **Macen nämns inte.** Trailern visar bara webben.

En trailer på 45 sekunder som visar det nya med 2,5D ([PLAN_25D.md](PLAN_25D.md)): att spelets platta bild har blivit en papperteater med kulisser på djupet, ljus som lyser på dem och dimma, snö och löv mellan lagren. Den finns bredvid de andra trailrarna, som inte ändras. Den görs med samma maskineri som "Välj två" ([PLAN_TRAILER2.md](PLAN_TRAILER2.md)): en klipplista, spelklipp som datorspelare spelar ur kärnan, Blender-scener och `compose.swift`.

## Idén

Trailern berättar en enda sak: *samma natt, nu med djup*. Den börjar i den gamla platta bilden och låter den bli en teater. Den visar alltså inte spelets regler, som "Välj två" gör, utan hur det ser ut.

## Akterna

| Akt | Tid | Bild | Ljud | Skylt |
| --- | --- | --- | --- | --- |
| 1. Teatern | 0–7 s | **Blender:** en leksaksteater i trä i ett mörkt rum, med snöfall utanför fönstret. En lykta tänds bredvid (Stinas), och ridån går upp. Bakom den står spelets julbild, platt som en målad fond. | Speldosan ensam, från början | – |
| 2. Lagren lossnar | 7–15 s | **Spel:** samma bild, och lagren lossnar: djupet vrids från 0 till 1 medan snön börjar falla mellan kulisserna. Sedan ett svep med guldkant från SVG till 2,5D i Skogen. | Speldosan, och julens instrument tonar in | "Samma natt." |
| 3. Ljuset | 15–32 s | **Spel, 2,5D, julnatt:** snö på djupet i Skogen, Stinas lykta i Tjärnen, dimband och irrbloss i Myren, lyktgubbarnas ringdans och det gyllene ljuset, Tomten. Kulisserna i hörnen med snö. | Mötenas lägen, i julens instrument | "Nu med djup." |
| 4. Dockorna | 32–39 s | **Blender:** teatern närmare. Lasse, Majken och Stina som pappersdockor på pinnar, med spelets vita klippkant. Mosslurven förs över scenen med speldosan. | Drömläget, sedan alla | – |
| 5. Avslutning | 39–45 s | **Spel:** julens titelbild i 2,5D, med den tända granen. Titel, raden under och adressen. | Speldosan från början, sedan festen | "Spela gratis i webbläsaren" |

Tiderna är ett första förslag. Klipplistan avgör, och den kan ändras och klippas om utan att något annat görs om.

## Vad som måste byggas

### 1. Trailerläget i 2,5D

I dag slås 2,5D av med `?trailer` (`TREDEE` i `index.html`), så att de gamla trailrarna blir som förut. Det ändras så att `?trailer&3d=1` ger trailerläget i 2,5D. Utan `3d=1` är allt som förut.

2,5D-ritaren slumpar med `Math.random`: fönstrens flimmer, snöflingorna och löven (`tredee.js`). För att samma klipp ska bli samma film varje gång byter inspelningen ut `Math.random` mot en slump med frö, som jämförelsefilmen redan gör (`jamfor_25d.mjs`). `record2.mjs` styr redan sidans klocka.

Julnatten slås på med `jul=1`. Ljudet görs av `msnt_trailer2 ljud`, som får julläget som `msnt_trailer` redan har: julens instrument (`music_set_jul`).

### 2. Djupet som ratt

En ny funktion, `MSNT_3D.djup(k)`, med k mellan 0 och 1. Den skalar avståndet mellan lagren (`depthOf`), så att k = 0 ger en platt bild som SVG:ns och k = 1 papperteatern som den är. Dimman, vädret på djupet och kulisserna i hörnen tonas in med k. Den används bara av trailern och påverkar inte spelet.

### 3. Klipplistan och klippningen

`tools/trailer/klipp3.txt` med samma format som `klipp.txt`, och tre nya sorters segment:

- `spel3d <klipp> <sek> [från <sek>]`: klippet i 2,5D.
- `djup <klipp> <sek> <från k> <till k>`: klippet i 2,5D medan djupet vrids.
- `svep <klipp> <sek>`: SVG-bilden och 2,5D-bilden av samma steg, med en guldkant som sveper från den ena till den andra. Kärnan är deterministisk, så båda visar exakt samma ögonblick. Svepet finns redan i `ur_filmen.swift`, mellan Macen och webben.

`compose.swift` lär sig de tre, och `record2.mjs` filmar varje klipp i det läge segmentet behöver. Ljudet görs som förut av `msnt_trailer2 ljud`.

### 4. Spelklippen

En egen lista, `platform/common/trailer3_shots.c`, version 3, på samma sätt som `trailer2_shots.c`. Ett tiotal klipp, alla i julnatten (`jul=1`):
- Skogens lövpust,
- Tjärnen med Stinas lykta,
- Myrens dimma och irrbloss,
- ringdansen,
- titeln.

Var i banorna sakerna händer tas fram med `msnt_trailer2 sok`, som för "Välj två". `tests/test_trailer.c` kontrollerar att det som ska synas i varje klipp händer.

### 5. Blender-scenerna

Fyra scener, gjorda av skript som "Välj två" (`tools/trailer/blender/`):

| Mapp | Akt | Längd | Innehåll |
| --- | --- | --- | --- |
| `p1_teatern` | 1 | 4 s | Leksaksteatern i ett mörkt rum, snöfall utanför fönstret. Lyktan tänds. |
| `p2_ridan` | 1 | 3 s | Ridån går upp. Bakom den står spelets bild som en platt fond. |
| `p3_dockorna` | 4 | 4 s | De tre figurerna som pappersdockor på pinnar. |
| `p4_mosslurven` | 4 | 3 s | Mosslurven förs över scenen, och en kuliss skjuts in. |

**Pappersdockorna** görs av spelets egna figurer, inte av 3D-figurerna i `~/blender/Utan titel.blend`. Webbsidan ritar varje figur som PNG i hög upplösning (`MSNT_DEBUG.figure`), i julkläderna, med den vita klippkanten. Blender sätter bilderna på tunna skivor med en pinne under. Då ser dockorna ut precis som i spelet, och ingen figur behöver animeras del för del. **Fonden** i `p2_ridan` är en bild ur samma klipp som akt 2 börjar med, så att övergången från Blender till spelet blir sömlös.

### 6. Skriptet

`tools/trailer/make_papperteatern.sh` gör allt, som `make_valj_tva.sh`, och lägger trailern i `filmer/trailrar/Midsommarnattens_tjuv_Papperteatern.mp4`. Den behöver Chrome for Testing, som ritar 2,5D med grafikkortet (se [FILMER.md](../FILMER.md)). Läget `snabb` klipper i 25 bilder/s för att titta snabbt.

## Så blev det

- **Omgjord 2026-12-15 (den som gäller):** allt från själva spelet är struket. Trailern är bara Blender-scener, 66 s: teatern och lyktan (4 s), och `p5_samtal` (62 s). I samtalet går ridån upp, Lasse, Majken och Stina berättar om den nya grafiken i pratbubblor (13 repliker i `klipp3.txt`), Mosslurven kommer förbi, och ridån går ner under titeln. Punkterna nedan beskriver de första versionerna.

- **Tillägg 2026-12-15:** efter titeln kommer två textsidor om tekniken bakom 2,5D ("Så är 2,5D byggt" 9 s, "Dockor, ljus och kamera" 10 s) till speldosan, så filmen är 64 s. Första bilden är teatern: Blender-scenen tonas inte längre in från svart.

- **Spelklippen** (`trailer3_shots.c`): Skogen 2-1 från början (djupet vrids), Skogen 2-1 längre in (svepet), skogsråets glänta 2-2 i snö, Tjärnen 3-1 under norrskenet, Myren 4-1 i mörker med Stinas långa ton, lyktgubbarnas ringdans 4-2, Tomten vid kullen 6-1, Trädgården 1-1 i snö och festen runt granen på kullens topp 6-3. Trädgården har ingen gran: granen står där majstången stod på kullens topp, och den syns i avslutningen.
- **Trailerläget** fick `MSNT_TRAILER.prepare()` och `ready()`: inspelningen ritar klippets första bild utan att spela ett steg, tills 2,5D-bilderna har laddats. Flytande texter från förra klippet töms när ett klipp börjar.
- **Leksaksteatern** är byggd i Blender av lådor och kartongformer: en röd front med guldlister och spelets namn i guld på gaveln, en veckad sammetsridå som rullas upp, kulisser av granar i kartong med snö och en fond. Rummet har ett bord, en mörk vägg och ett fönster där snön faller. Lyktan är en trälykta på bordet.
- **Ridåns sista bild** är fonden som fyller bilden, och fonden är första bilden av djupklippet. Övergången till spelet är sömlös: medelskillnaden mot spelets bild är 1,4 av 255.
- **Avslutningen** har titeln med raden "Ett plattformsspel för två · i julnatten" och skylten "Spela gratis i webbläsaren", ovanpå festen. Spelets eget titelkort i trailerläget, som nämner Macen, används inte.

## Ordningen

1. Trailerläget i 2,5D och fröet (1), och djupratten (2). Prova i webbläsaren.
2. Klipplistan med platshållare för Blender (3), och de första spelklippen (4). En första klippning utan Blender finns då.
3. Blender-scenerna (5).
4. Musiken, skyltarna och tiderna. Användaren tittar och säger vad som ska ändras.
5. Skriptet och dokumentationen ([FILMER.md](../FILMER.md)).
