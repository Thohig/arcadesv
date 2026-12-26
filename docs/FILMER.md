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
- **Spelklippen** finns i `platform/common/trailer2_shots.c`. Paren spelar där, och ett klipp kan ha ett manus med knapptryck, som när Stina blåser i pipan mot irrbloss eller Majken hoppar upp på pappas axlar. `msnt_trailer2 sok` visar var i banorna något händer, `spar` visar var figurerna är steg för steg, och `bilder` sparar stillbilder av ett klipp i Macens bild.
- **Webbens bild** filmas av `tools/trailer/record2.mjs`, ett klipp i taget. Macens bild till den delade bilden görs av `msnt_trailer2 mac`, och ljudet av `msnt_trailer2 ljud`.
- **Blender-scenerna** görs av `tools/trailer/blender/rendera.sh` från figurerna i `~/blender/Utan titel.blend` (`FIGURER`), och hamnar i `build/trailer2/blender/`. En scen som saknas visas som en platshållare.
- **`tools/trailer/compose.swift`** klipper ihop allt med AVFoundation.

## Trailern "Papperteatern"

```bash
tools/trailer/make_papperteatern.sh          # allt
tools/trailer/make_papperteatern.sh klipp    # bara ljudet och klippningen igen
tools/trailer/make_papperteatern.sh snabb    # klippningen i 25 bilder/s, för att titta snabbt
```

En tredje trailer i julnatten ([planer/PLAN_TRAILER3.md](planer/PLAN_TRAILER3.md)), 66 sekunder, bara Blender-scener och inget spelklipp. En leksaksteater står i ett mörkt rum, lyktan tänds och ridån går upp. Sedan berättar Lasse, Majken och Stina som pappersdockor om den nya grafiken (2,5D) i pratbubblor. Mosslurven kommer förbi, de springer efter honom, och titeln kommer över den stängda ridån. Den börjar på teatern, inte på svart. Den hamnar i `filmer/trailrar/Midsommarnattens_tjuv_Papperteatern.mp4`. De andra trailrarna påverkas inte, och den nämner inte Macen.

- **Klippningen och manuset** står i `tools/trailer/klipp3.txt`: två Blender-scener (`p1_teatern` och `p5_samtal`) och en rad `bubbla <från> <till> <docka> "<text>"` per replik. Blender-skriptet läser samma rader, så att den som pratar gungar på sin pinne och kameran vänder sig lite mot den. Byts en replik eller en tid ska `p5_samtal` renderas om.
- **Pratbubblorna** ritas av `compose.swift` över dockans huvud. Blender skriver huvudenas plats i bilden, bild för bild, till `build/trailer3/blender/p5_samtal/ankare.json`.
- **Pappersdockorna** är spelets egna figurer i julkläder med den vita klippkanten, ritade av `tools/trailer/dockor.mjs`. Samma skript fångar fonden, en spelbild utan figurer, som står längst bak på scenen.
- **Blender-scenerna** byggs av `tools/trailer/blender/papperteater.py` (leksaksteatern, rummet, lyktan, ridån, kulisserna och dockorna på pinnar) och renderas av `tools/trailer/blender/papperteater.sh` till `build/trailer3/blender/`. Samtalet är 1550 bilder. Ta bort en scens mapp för att göra om den.
- **Ljudet** görs av `msnt_trailer2 ljud tools/trailer/klipp3.txt`. Raden `nymusik` gör att webbens nya musik (`platform/common/music_hq.c`) spelas i stereo i stället för Macens 8-bitarsmusik. Det är familjens visa med celesta, eftersom raden `jul` ger julens instrument. Musikraderna väljer fortfarande instrument och volym, och `compose.swift` tar in ljudet i stereo när filen är det.
- **Samma trailer om spelet** görs med `tools/trailer/make_papperteatern.sh spelet` och hamnar i `filmer/trailrar/Midsommarnattens_tjuv_Papperteatern_spelet.mp4`. Där berättar dockorna om stölden av ljuden, de sex regionerna, väsen, figurerna, hur man spelar två (tangentbord, tv med telefoner, nätet), var spelet finns och gryningen. Klipplistan är `tools/trailer/klipp4.txt`. Den har samma bubbeltider och talare som `klipp3.txt`, så att Blender-scenen `p5_samtal` delas och inte renderas om. Byts tiderna i den ena ska de bytas i den andra.
- **Två trailrar om spelet som det är nu** görs med `tools/trailer/make_papperteatern.sh tre` (svenska, `klipp5.txt`, i `filmer/trailrar/Midsommarnattens_tjuv_Papperteatern_tre.mp4`) och `make_papperteatern.sh tre_en` (engelska, `klipp5_en.txt`, i `filmer/trailrar/The_Thief_of_Christmas_Night_Paper_Theatre.mp4`). Dockorna berättar att alla tre är med, vad var och en gör, att datorn spelar dem som ingen styr och att tomten frågar hur mycket den ska hjälpa, och att banorna är tjugo. De har samma tider och talare som `klipp3.txt`, så `p5_samtal` delas. Raden `namn "<text>"` byter namnet i titeln (den engelska visar "The Thief of Christmas Night"). Teaterns guldskylt i Blender har kvar det svenska namnet. Med ett andra ord `snabb` blir det en snabbversion i 25 bilder/s (2026-12-17).
- **En kort trailer** (19 s) görs med `make_papperteatern.sh kort` (svenska, `klipp6.txt`, i `filmer/trailrar/Midsommarnattens_tjuv_Papperteatern_kort.mp4`) och `kort_en` (engelska, `klipp6_en.txt`, i `filmer/trailrar/The_Thief_of_Christmas_Night_Paper_Theatre_short.mp4`). Efter teatern kommer två egna Blender-scener: `p6_attacker`, där Lasse svingar stålnyckeln (en gyllene båge), Majken blåser maskrosfrön och Stina ringer i bjällran (gyllene ringar som vidgas), en i taget med en skylt var, och `p7_jakten`, där de tre springer efter Mosslurven över scenen och kameran följer med från sidan tills ridån går ner för titeln. Mosslurven säger "Fånga mig om ni kan!" i en pratbubbla. Scenerna renderas av skriptet om de saknas, ungefär 14 och 12 minuter (2026-12-17).
- **Sagan** (79 s, bara Blender) berättar hela sagan på leksaksteatern: `make_papperteatern.sh saga` (svenska, `klipp7.txt`, i `filmer/trailrar/Midsommarnattens_tjuv_Sagan.mp4`) och `saga_en` (engelska, `klipp7_en.txt`, i `filmer/trailrar/The_Thief_of_Christmas_Night_The_Story.mp4`). Kulisserna är spelets egna bakgrunder, regionernas fem lager (`assets/backgrounds/<region>_jul/l0–l4.webp`) på olika djup och himlen ur `sky.svg`, så att de glider mot varandra när dockorna vandrar. Scenerna är `s1_julafton` (Mosslurven smyger iväg med speldosan), `s2_sparet` (familjen hittar spåret av mossa), `s3_resan` (de sex regionerna; vid varje byte sjunker kulisserna ner genom scengolvet och de nya stiger upp, och en not kommer tillbaka), `s4_kullen` (Kullen i gryningen, där Mosslurven sätter sig) och `s5_fest` (festen med ljusslinga och noter, och ridån går ner). En berättare står i skyltarna och dockorna pratar i bubblor. Scenerna tar ungefär 2,5 timmar att rendera (2026-12-17).
- **En del av en scen** renderas om med `papperteater.py … --bilder 1-110`. De andra bilderna i mappen står kvar.
- **Det som inte längre används:** de första versionerna hade spelklipp i 2,5D, med segmenten `spel3d`, `djup`, `svep` och `textkort`. `compose.swift`, `record2.mjs` och `platform/common/trailer3_shots.c` kan fortfarande göra dem, och scenerna `p2_ridan`, `p3_dockorna` och `p4_mosslurven` finns kvar i Blender-skriptet.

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

- **`Hela_natten_pa_en_minut.mp4`** (1920×1080, 62 s, klipps efter var slutskärmen kommer i webbfilmen: `endAt` i `build/film/webb/bild.mp4.json`, eller `SLUT=<bild>`; finns ingetdera hoppar skriptet över den här trailern, gör de andra och slutar med fel): titeln, sedan hela jakten ungefär 30 gånger snabbare, så att fickurets visare går från månen till solen, slutskärmen i vanlig takt och till sist ett kort med titeln och adressen. Under ligger spelets sång som den låter när de hittade ljuden kommer in ett i taget (`msnt_music_wav`).
- **`Forr_och_nu.mp4`** (1920×1080, 44 s): tolv ögonblick ur jakten. I varje ögonblick sveper en guldkant över bilden. Till vänster om kanten syns Macens 8-bitarsbild och till höger webbens. Inne på banan visar webben Macens del av banan mitt i bilden, med samma höjd (`frameView`, `SEEN_W`). Därför är webbildens mittre 1440×1080 samma bild som Macens, och de passar ihop steg för steg. Ögonblicken ligger mitt i banorna, inte vid deras ändar, inte i bonusbanorna och inte strax före en sagosida, för där skiljer sig bilderna åt.
- **`Kort_1.mp4` … `Kort_4.mp4`** (1080×1920, stående, 13–15 s): ett ögonblick var, för att dela. Titeln står ovanför, spelet (webbens 4:3-mitt) i mitten och "Spela gratis i webbläsaren" med adressen under. Ljudet är filmens eget. Klippen visar Mosslurven på titelskärmen, mardrömmen i 1-1, gruvvagnens slut och festen. Varje klipp slutar med kortet med titeln och adressen.

Ögonblicken och klippen står i `tools/trailer/ur_filmen.swift` (`moments`, `clips`), i sekunder in i Mac- respektive webbfilmen. Spelet är deterministiskt, så tiderna gäller så länge jakten spelas likadant. Ändras kärnan kan de behöva flyttas. Var stegen ligger i filmerna står i filmernas loggar ("första steget i bild"): webbens bild = steg + 2190, Macens = steg + 1867.

## Hela spelet på film

```bash
tools/film/make.sh
```

Två filmer av hela spelet, från titeln och sagoboken till slutskärmen, för att leta fel och se alla delar av spelet: `filmer/hela-spelet/Midsommarnattens_tjuv_webb.mp4` (webben i 2,5D, 1920×1080) och `filmer/hela-spelet/Midsommarnattens_tjuv_Mac.mp4` (Macens bilder, 640×480 förstorade tre gånger). Båda har 50 bilder i sekunden och är ungefär 27 minuter långa. Datorn spelar alla tre figurerna genom hela jakten (`platform/common/film.c`), sagosidorna står kvar i 8 sekunder och det fuskas: varje regions bonusbana öppnas och varje speldosa hittas. Webben och Macen spelar samma jakt från samma frö, så Mac-filmens ljud (`tools/film/film_mac.c`) läggs också under webbfilmen. När kärnan på `main` har ändrats byggs Mac-filmen från grenen `mac-1` i stället. Då spelar Macen och webben inte längre samma jakt, och webbfilmen behöver få sitt ljud på annat sätt ([UTGAVELINJE.md](planer/UTGAVELINJE.md#sdl-skalet-beslut-2026-12-15)). Webbsidan filmas med `index.html?film` i en fönsterlös Chromium (`tools/film/game.mjs`), där sidans klocka går 20 ms per bild. Mac-filmen tar några minuter och webbfilmen ungefär en och en halv timme. För 2,5D behövs den hela Chromium som Playwright hämtar (Chrome for Testing), som ritar med Macens grafikkort; `make.sh` tar den först. Den fönsterlösa Chromium-skalet ritar 2,5D med processorn och skulle ta över åtta timmar.
