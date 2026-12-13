# Trailrar och filmer

Allt här görs ur spelet självt. Spelet är deterministiskt, så samma bygge ger samma film, och den kan göras om efter varje ändring. MP4-filerna görs med macOS egna AVFoundation, så ffmpeg behövs inte.

## Trailern

```bash
tools/trailer/make.sh
```

Gör trailern direkt ur spelet, i två versioner med samma klipp (`platform/common/trailer_shots.c`), var och en lång (69 s) och kort (15 s):

- `build/trailer/trailer_webb.mp4` och `trailer_webb15.mp4`: webbens vektorgrafik i 1920×1080 och 50 bilder i sekunden. Webbsidan har ett trailerläge (`index.html?trailer`) som `tools/trailer/record.mjs` filmar bild för bild i en fönsterlös Chromium. Den Chromium som Playwright har lagt i `~/Library/Caches/ms-playwright` används, eller den som `CHROME` pekar på.
- `build/trailer/trailer.mp4` och `trailer15.mp4`: Macens 8-bitarsbilder i 640×480.

Två vana datorspelare spelar klippen, och `tools/trailer.c` mixar musiken och ljuden till båda. Spelet är deterministiskt, så samma bygge ger samma trailer, och den kan göras om efter varje ändring. MP4-filerna görs med macOS egna AVFoundation, så ffmpeg behövs inte. Det tar några minuter.

## Trailern "Välj två"

```bash
tools/trailer/make_valj_tva.sh          # allt
tools/trailer/make_valj_tva.sh klipp    # bara klippningen igen
tools/trailer/make_valj_tva.sh snabb    # klippningen i 25 bilder/s, för att titta snabbt
```

En andra trailer på 75 sekunder ([planer/PLAN_TRAILER2.md](planer/PLAN_TRAILER2.md)), som blandar 3D-scener från Blender med spelklipp. Den hamnar i `build/trailer2/Midsommarnattens_tjuv_Valj_tva.mp4`. Den första trailern påverkas inte.

- **Klippningen** står i `tools/trailer/klipp.txt`: segmenten i ordning, textskyltarna, titeln och musiken. Ändra där och kör `klipp`.
- **Spelklippen** finns i `platform/common/trailer2_shots.c`. Paren spelar där, och ett klipp kan ha ett manus med knapptryck, som Stinas långa ton. `msnt_trailer2 sok` visar var i banorna något händer, `spar` visar var figurerna är steg för steg, och `bilder` sparar stillbilder av ett klipp i Macens bild.
- **Webbens bild** filmas av `tools/trailer/record2.mjs`, ett klipp i taget. Macens bild till den delade bilden görs av `msnt_trailer2 mac`, och ljudet av `msnt_trailer2 ljud`.
- **Blender-scenerna** görs av `tools/trailer/blender/rendera.sh` från figurerna i `~/blender/Utan titel.blend` (`FIGURER`), och hamnar i `build/trailer2/blender/`. En scen som saknas visas som en platshållare.
- **`tools/trailer/compose.swift`** klipper ihop allt med AVFoundation.

## Filmerna som förklarar spelet

```bash
tools/film/make.sh /tmp/film telefoner
tools/film/make.sh /tmp/film2 dator
```

Två korta filmer, ungefär en minut var, där en speakerröst förklarar hur man spelar. Rösten är macOS svenska röst Alva och läser `tools/film/manus.txt` respektive `manus_dator.txt`.

- **telefoner:** Lasse och Mosslurven spelar med telefonerna som handkontroller, först framför tv:n och sedan framför datorn.
- **dator:** Vid en dator, ensam eller två vid samma tangentbord, med tangenterna utritade. Telefonerna nämns som ett annat sätt att spela.

Figurerna är spelets egna och poseras av spelets egen kod (`MSNT_DEBUG.figure`). Skärmarna i filmen visar bilder som filmats ur spelet (`capture.mjs`, `capture_dator.mjs`). Spelets musik ligger svagt under rösten (`sound.py`). Filmsidan (`telefoner.html`, `dator.html`) ritas bild för bild i en fönsterlös Chromium (`record.mjs`), och `tools/trailer/encode_web.swift` gör MP4-filen. Filmen hamnar i arbetsmappen, som `telefoner.mp4` eller `dator.mp4`.

## Hela spelet på film

```bash
tools/film/make.sh
```

Två filmer av hela spelet, från titeln och sagoboken till slutskärmen, för att leta fel och se alla delar av spelet: `build/film/Midsommarnattens_tjuv_webb.mp4` (webben, 1920×1080) och `build/film/Midsommarnattens_tjuv_Mac.mp4` (Macens bilder, 640×480 förstorade tre gånger). Båda har 50 bilder i sekunden och är ungefär 27 minuter långa. Datorn spelar båda figurerna genom hela jakten (`platform/common/film.c`), sagosidorna står kvar i 8 sekunder och det fuskas: varje regions bonusbana öppnas och varje speldosa hittas. Webben och Macen spelar samma jakt från samma frö, så Mac-filmens ljud (`tools/film_mac.c`) läggs också under webbfilmen. Webbsidan filmas med `index.html?film` i en fönsterlös Chromium (`tools/film/game.mjs`), där sidans klocka går 20 ms per bild. Mac-filmen tar några minuter och webbfilmen ungefär en och en halv timme.
