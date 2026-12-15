# Trailrar och filmer

De färdiga filmerna hamnar i `filmer/` i projektets rot, som git inte tar med: `filmer/hela-spelet/`, `filmer/trailrar/`, `filmer/forklarar/` och `filmer/jamforelser/`. Arbetsfilerna ligger kvar i `build/`.

Allt här görs ur spelet självt. Spelet är deterministiskt, så samma bygge ger samma film, och den kan göras om efter varje ändring. MP4-filerna görs med macOS egna AVFoundation, så ffmpeg behövs inte.

## Trailern

```bash
tools/trailer/make.sh
```

Gör trailern direkt ur spelet, i två versioner med samma klipp (`platform/common/trailer_shots.c`), var och en lång (69 s) och kort (15 s):

- `filmer/trailrar/trailer_webb.mp4` och `trailer_webb15.mp4`: webbens vektorgrafik i 1920×1080 och 50 bilder i sekunden. Webbsidan har ett trailerläge (`index.html?trailer`) som `tools/trailer/record.mjs` filmar bild för bild i en fönsterlös Chromium. Den Chromium som Playwright har lagt i `~/Library/Caches/ms-playwright` används, eller den som `CHROME` pekar på.
- `filmer/trailrar/trailer.mp4` och `trailer15.mp4`: Macens 8-bitarsbilder i 640×480.

Två vana datorspelare spelar klippen, och `tools/trailer/trailer.c` mixar musiken och ljuden till båda. Spelet är deterministiskt, så samma bygge ger samma trailer, och den kan göras om efter varje ändring. MP4-filerna görs med macOS egna AVFoundation, så ffmpeg behövs inte. Det tar några minuter.

## Trailern "Välj två"

```bash
tools/trailer/make_valj_tva.sh          # allt
tools/trailer/make_valj_tva.sh klipp    # bara klippningen igen
tools/trailer/make_valj_tva.sh snabb    # klippningen i 25 bilder/s, för att titta snabbt
```

En andra trailer på 75 sekunder ([planer/PLAN_TRAILER2.md](planer/PLAN_TRAILER2.md)), som blandar 3D-scener från Blender med spelklipp. Den hamnar i `filmer/trailrar/Midsommarnattens_tjuv_Valj_tva.mp4`. Den första trailern påverkas inte.

- **Klippningen** står i `tools/trailer/klipp.txt`: segmenten i ordning, textskyltarna, titeln och musiken. Ändra där och kör `klipp`.
- **Spelklippen** finns i `platform/common/trailer2_shots.c`. Paren spelar där, och ett klipp kan ha ett manus med knapptryck, som Stinas långa ton. `msnt_trailer2 sok` visar var i banorna något händer, `spar` visar var figurerna är steg för steg, och `bilder` sparar stillbilder av ett klipp i Macens bild.
- **Webbens bild** filmas av `tools/trailer/record2.mjs`, ett klipp i taget. Macens bild till den delade bilden görs av `msnt_trailer2 mac`, och ljudet av `msnt_trailer2 ljud`.
- **Blender-scenerna** görs av `tools/trailer/blender/rendera.sh` från figurerna i `~/blender/Utan titel.blend` (`FIGURER`), och hamnar i `build/trailer2/blender/`. En scen som saknas visas som en platshållare.
- **`tools/trailer/compose.swift`** klipper ihop allt med AVFoundation.

## Trailern "Papperteatern"

```bash
tools/trailer/make_papperteatern.sh          # allt
tools/trailer/make_papperteatern.sh klipp    # bara ljudet och klippningen igen
tools/trailer/make_papperteatern.sh snabb    # klippningen i 25 bilder/s, för att titta snabbt
```

En tredje trailer i julnatten ([planer/PLAN_TRAILER3.md](planer/PLAN_TRAILER3.md)), som visar 2,5D: spelets platta bild blir en papperteater. Själva trailern är 45 sekunder, och efter den kommer två textsidor (19 s) om tekniken bakom 2,5D, över en mjukad bild av festen, alltså 64 sekunder i allt. Den börjar på teatern, utan intoning från svart. Den hamnar i `filmer/trailrar/Midsommarnattens_tjuv_Papperteatern.mp4`. De andra trailrarna påverkas inte. Den nämner inte Macen.

Textsidorna skrivs i klipplistan: `textkort <sek> "<rubrik>"` med `rad "<text>"` och `fotnot "<text>"` under. `compose.swift` ritar dem över den sista bilden före dem, och ljudet räknar dem som svart.

- **Klippningen** står i `tools/trailer/klipp3.txt`, i samma format som `klipp.txt`, med tre sorters segment till: `spel3d` (ett klipp i 2,5D), `djup` (djupet vrids från platt till papperteater medan klippet går) och `svep` (en guldkant sveper från SVG-bilden till 2,5D-bilden av samma steg).
- **Spelklippen** finns i `platform/common/trailer3_shots.c` (version 3), alla i julnatten. `msnt_trailer2 lista 3` visar dem. `tests/test_trailer.c` kontrollerar att ingen bana tar slut mitt i ett klipp.
- **Webbens bild** filmas av `tools/trailer/record2.mjs` med `--version 3` i 2,5D (`?trailer&3d=1&jul=1`). Sidans slump har då ett frö, och varje klipp väntar på banans 2,5D-bilder. Det kräver Chrome for Testing, som ritar med grafikkortet (se nedan). Djupet vrids med `MSNT_3D.depth(k)`, och svepets SVG-bild filmas med `3d=0`.
- **Pappersdockorna** är spelets egna figurer i julkläder med den vita klippkanten, ritade av `tools/trailer/dockor.mjs`. Samma skript fångar fonderna bakom dockorna, spelbilder utan figurer. Ridåns fond är första bilden av djupklippet (`stillbild.swift`), så att övergången från Blender till spelet blir sömlös.
- **Blender-scenerna** byggs av `tools/trailer/blender/papperteater.py` (leksaksteatern, rummet, lyktan, ridån och dockorna på pinnar) och renderas av `tools/trailer/blender/papperteater.sh` till `build/trailer3/blender/`. Ingen figurfil behövs. Ta bort mappen för att göra om dem.
- **Ljudet** görs av `msnt_trailer2 ljud tools/trailer/klipp3.txt`, med julens instrument (raden `jul`).

## Filmerna som förklarar spelet

```bash
tools/film/make_rost.sh /tmp/film telefoner
tools/film/make_rost.sh /tmp/film2 dator
```

Två korta filmer, ungefär en minut var, där en speakerröst förklarar hur man spelar. De hamnar i `filmer/forklarar/telefoner.mp4` och `dator.mp4`. Rösten är macOS svenska röst Alva och läser `tools/film/manus.txt` respektive `manus_dator.txt`.

- **telefoner:** Lasse och Mosslurven spelar med telefonerna som handkontroller, först framför tv:n och sedan framför datorn.
- **dator:** Vid en dator, ensam eller två vid samma tangentbord, med tangenterna utritade. Telefonerna nämns som ett annat sätt att spela.

Figurerna är spelets egna och poseras av spelets egen kod (`MSNT_DEBUG.figure`). Skärmarna i filmen visar bilder som filmats ur spelet (`capture.mjs`, `capture_dator.mjs`). Spelets musik ligger svagt under rösten (`sound.py`). Filmsidan (`telefoner.html`, `dator.html`) ritas bild för bild i en fönsterlös Chromium (`record.mjs`), och `tools/trailer/encode_web.swift` gör MP4-filen. Filmen hamnar i arbetsmappen, som `telefoner.mp4` eller `dator.mp4`.

## Trailrar ur filmerna

```
tools/trailer/make_ur_filmen.sh            # alla tre
tools/trailer/make_ur_filmen.sh natt       # bara en: natt, forr eller kort
```

Tre korta trailrar som klipps direkt ur de två filmerna av hela spelet (nedan). De behöver alltså filmerna först (`tools/film/make.sh`). De hamnar i `filmer/trailrar/` som H.264, så att de går att dela.

- **`Hela_natten_pa_en_minut.mp4`** (1920×1080, 62 s): titeln, sedan hela jakten ungefär 30 gånger snabbare, så att fickurets visare går från månen till solen, slutskärmen i vanlig takt och till sist ett kort med titeln och adressen. Under ligger spelets sång som den låter när de hittade ljuden kommer in ett i taget (`msnt_music_wav`).
- **`Forr_och_nu.mp4`** (1920×1080, 44 s): tolv ögonblick ur jakten. I varje ögonblick sveper en guldkant över bilden. Till vänster om kanten syns Macens 8-bitarsbild och till höger webbens. Inne på banan visar webben Macens del av banan mitt i bilden, med samma höjd (`frameView`, `SEEN_W`). Därför är webbildens mittre 1440×1080 samma bild som Macens, och de passar ihop steg för steg. Ögonblicken ligger mitt i banorna, inte vid deras ändar, inte i bonusbanorna och inte strax före en sagosida, för där skiljer sig bilderna åt.
- **`Kort_1.mp4` … `Kort_4.mp4`** (1080×1920, stående, 13–15 s): ett ögonblick var, för att dela. Titeln står ovanför, spelet (webbens 4:3-mitt) i mitten och "Spela gratis i webbläsaren" med adressen under. Ljudet är filmens eget. Klippen visar Mosslurven på titelskärmen, mardrömmen i 1-1, gruvvagnens slut och festen. Varje klipp slutar med kortet med titeln och adressen.

Ögonblicken och klippen står i `tools/trailer/ur_filmen.swift` (`moments`, `clips`), i sekunder in i Mac- respektive webbfilmen. Spelet är deterministiskt, så tiderna gäller så länge jakten spelas likadant. Ändras kärnan kan de behöva flyttas. Var stegen ligger i filmerna står i filmernas loggar ("första steget i bild"): webbens bild = steg + 2190, Macens = steg + 1867.

## Hela spelet på film

```bash
tools/film/make.sh
```

Två filmer av hela spelet, från titeln och sagoboken till slutskärmen, för att leta fel och se alla delar av spelet: `filmer/hela-spelet/Midsommarnattens_tjuv_webb.mp4` (webben i 2,5D, 1920×1080) och `filmer/hela-spelet/Midsommarnattens_tjuv_Mac.mp4` (Macens bilder, 640×480 förstorade tre gånger). Båda har 50 bilder i sekunden och är ungefär 27 minuter långa. Datorn spelar båda figurerna genom hela jakten (`platform/common/film.c`), sagosidorna står kvar i 8 sekunder och det fuskas: varje regions bonusbana öppnas och varje speldosa hittas. Webben och Macen spelar samma jakt från samma frö, så Mac-filmens ljud (`tools/film/film_mac.c`) läggs också under webbfilmen. När kärnan på `main` har ändrats byggs Mac-filmen från grenen `mac-1` i stället. Då spelar Macen och webben inte längre samma jakt, och webbfilmen behöver få sitt ljud på annat sätt ([UTGAVELINJE.md](planer/UTGAVELINJE.md#sdl-skalet-beslut-2026-12-15)). Webbsidan filmas med `index.html?film` i en fönsterlös Chromium (`tools/film/game.mjs`), där sidans klocka går 20 ms per bild. Mac-filmen tar några minuter och webbfilmen ungefär en och en halv timme. För 2,5D behövs den hela Chromium som Playwright hämtar (Chrome for Testing), som ritar med Macens grafikkort; `make.sh` tar den först. Den fönsterlösa Chromium-skalet ritar 2,5D med processorn och skulle ta över åtta timmar.
