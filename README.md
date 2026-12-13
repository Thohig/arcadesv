# Midsommarnattens tjuv

Ett 2D-plattformsspel för två spelare, för Mac OS 7 på PowerPC och för webbläsaren. Man spelar två vid samma tangentbord, ensam med datorn som den andra figuren, eller över nätet med en kod, också mellan webben och en Mac. På webben och på Macen kan man också hitta en medspelare man inte känner, med Snabbspel eller i listan över dem som väntar.

**Spela testversionen:** https://thohig.github.io/arcadesv/

## Tre figurer, välj två

Före jakten väljer man två av tre i sagoboken som **Spela** öppnar (se nedan): Pappa Lasse, storasyster Majken och lillasyster Stina. Spelet är alltid för två, så nätspelet och korsspelet med Macen fungerar med alla tre paren.

| | Pappa Lasse | Majken | Stina |
| --- | --- | --- | --- |
| Roll | närkamp | allround | distans |
| Vapen | stålnyckeln, som slås nära framför honom | slangbellan, som skjuter kottar | sälgpipan, en ljudvåg rakt fram |
| Kan | bära den andra på axlarna, lyfta stenar, tränga sig genom buskar, stå emot väsen framifrån | krypa, glidtackla, skjuta stenar | krypa, också under gärdesgårdar; gungflyet bär henne; hennes lykta viker undan dimman |
| Special | fickuret och magplasket | maskrosfrön som söver | en lång ton som skrämmer fåglar och söver irrbloss |

Saknar paret någon som bär, tar den större över: med Majken + Stina bär Majken Stina på ryggen och lyfter stenarna. En fastkilad sten slås då loss med Majkens glidtackling, och Näcken träffas med kottar och ljudvågor. Tomtens tips, sagosidorna och deras bilder och *Så spelar man* följer paret som spelar (`core/strings_sv_pair.c`). Planen, matrisen över figurerna och provspelningen per par finns i [docs/PLAN_STINA.md](docs/PLAN_STINA.md).

## Banorna

Spelet har alla sina arton banor, i sex regioner:

| Region | Banor |
| --- | --- |
| 1. Trädgården | 1-1 Trädgården med Tomten, 1-2 skottkärran nerför backen, 1-3 jakten över ängen |
| 2. Skogen | 2-1 Skogen med skogsrået, 2-2 glidflykten över trädtopparna, 2-3 mötet med skogsrået |
| 3. Tjärnen | 3-1 Tjärnen, 3-2 färdbanan Bäcken, 3-3 mötet med Näcken |
| 4. Myren | 4-1 Myren i mörker, 4-2 ritten på bäckahästen, 4-3 lyktgubbarnas ringdans |
| 5. Berget | 5-1 Berget med stenar och grottor, 5-2 mötet med bergtrollet, 5-3 gruvvagnen |
| 6. Kullen | 6-1 Mosslurvens kulle i gryningen, där de återfunna ljuden väcker de stulna sakerna, 6-2 Gryningsjakten upp mot toppen, 6-3 Mot soluppgången, där Mosslurven till sist sätter sig, och finalen, där man ger honom en av tre gåvor och han dansar på midsommarfesten |

Den som klarar en bana med fem sorters blommor öppnar regionens bonusbana: en minut med smultron i en bild som loopar. Alla sex finns: "Kring midsommarstången" i Trädgården (kransarna och Tomtens katt), "I grantopparna" i Skogen (frön och uppvindar), "Näckrosdansen" i Tjärnen (bladen i dubbel takt), "Irrblossens smultron" i Myren (mörker och gungfly), "Stentrappan" i Berget (stenar, klippor och ras) och "Bland de stulna sakerna" på Kullen (hyllorna och vittrorna). En öppnad bonusbana kan spelas igen från sagoboken. Står båda stilla för länge i en plattformsbana kommer Maran, en gång per region, och rider in dem i en dröm. Där är banan spegelvänd, och en större och mörkare Mosslurv jagar dem tillbaka till banans början. Den som kommer fram får en drömstämma, och den som blir tagen vaknar utan att förlora något.

Varje region har dessutom sitt eget väsen eller hinder: grävlingen som gräver hål i Trädgården, ugglan som dyker mot den som står still i Skogen, dimbanken vid Tjärnen där den som går först visar vägen, gungflyn på Myren, vättarna som rullar ihop sig till sten på Berget och skatorna och Mosslurvens fällor på Kullen. Mötena har två faser och färdbanorna har något som följer efter. Planen för det finns i [docs/PLAN_VARIATION.md](docs/PLAN_VARIATION.md).

Plattformsbanorna har också hinder som går igen genom spelet (`core/hinder.c`). Den som landar ovanpå ett väsen söver det och studsar upp, och flugsvamparna kastar högt. Fågelholkar ger något när man slår huvudet i dem underifrån, och i grävlingsgryt kryper den lilla ner med ↓ och kommer upp längre fram. Somliga stockar åker fram och tillbaka, och de murkna rasar en stund efter att någon ställt sig på dem. Det finns klyftor att hoppa över, stenar som kommer rullande, grankottar som faller på den som står under och gungbrädor som kastar den andra högt. Smultron i bågar visar vägen för ett hopp. Tomten lär ut hindren i Skogen 2-1, Tjärnen 3-1 och Berget 5-1, och på Kullen kommer allt tillsammans.

Varje region har en egen bit av natten. Hinner man inte igenom den kallnar spåret, och regionen börjar om. Musiken växer med ett instrument för varje möte. På Mosslurvens kulle är allt tyst utom speldosan, tills spelarna spelar de återfunna ljuden vid ställningarna. Majken och Stina kan krypa genom springor där pappa är för stor. Planen finns i [docs/PLAN.md](docs/PLAN.md), det som återstår i [docs/PLAN_SPELET.md](docs/PLAN_SPELET.md), planen för de återstående banorna i [docs/PLAN_BANOR.md](docs/PLAN_BANOR.md) och designen i [docs/Arcade Sverige - designdokument.md](docs/Arcade%20Sverige%20-%20designdokument.md).

## Struktur

| Mapp | Innehåll |
| --- | --- |
| `core/` | Spelkärnan i C99 med 16.16 fixpunkt och fast tidssteg (50 steg/s). Ingen plattformskod och inga flyttal. |
| `platform/common/` | Ritning till en 8-bitars bildbuffert med palett, som Mac-versionen ska visa. |
| `platform/sdl/` | Utvecklingsskal för datorn (SDL2). Visar samma 8-bitarsbild som Mac-versionen. |
| `platform/web/` | Webbversionen: kärnan som WebAssembly (`web_api.c`) och en sida som ritar allt som vektorgrafik (SVG), med mjuka mellanbilder mellan kärnans steg. |
| `platform/mac/` | Mac OS 7.5–9 (Retro68). Regionernas bilder ligger som `'ARTR'`-resurser i delar och läses en region i taget (`art_res.c`). |
| `platform/net/` | Nätspel i låst takt: AppleTalk mellan Macar, och ett relä (`tools/relay/`) mellan webb och Mac. Se [docs/NATVERK.md](docs/NATVERK.md). |
| `assets/art/` | Figurerna och bakgrunderna fångade från webbsidans SVG (`tools/capture_art.py`) och kodade till 256 färger (`tools/build_assets.py`). |
| `assets/backgrounds/` | Bakgrunderna som vektorgrafik, en himmel och fem lager per region, plus bonusbanornas smultronvarianter och titelns och slutets gård vid tjärnen. De ritas av `tools/bg_vector.py`. |
| `tools/` | Banverktyg (`build_level.py`), bakgrunderna (`bg_vector.py`, vinterbakgrunderna `bg_jul.py`), bildfångst för Macen (`capture_art.py`, `build_assets.py`), typsnittsverktyg (`build_font.py`), självtest för WebAssembly (`web_selftest.mjs`), provspelning (`playtest.c`), trailern (`trailer.c`, `trailer/`), filmerna med speakerröst (`film/`), reläet för nätspel (`relay/`) och ljud till WAV (`music_wav.c`, `sfx_wav.c`). |
| `assets/levels/` | Banor i Tiled-format. Se [docs/LEVEL_FORMAT.md](docs/LEVEL_FORMAT.md). |
| `tests/` | Tester av kärnan som körs utan grafik. |

## Bygga

Du behöver CMake, en C-kompilator och Python 3. På en Mac:

```bash
brew install cmake sdl2 emscripten
```

**Tester:**

```bash
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
```

**Utvecklingsskalet (SDL2):** bygg som ovan och starta sedan:

```bash
./build/platform/sdl/msnt
```

Med `MSNT_SHOT=bild.bmp` ritar skalet en enda bild och skriver den till filen i stället för att öppna ett fönster. Andra variabler väljer vad som syns, till exempel:

| Variabel | Vad |
| --- | --- |
| `MSNT_SHOT_LEVEL=n` | banan med index `n` i listan (0 är 1-1) |
| `MSNT_SHOT_STEPS=n` | spelar `n` steg innan bilden tas |
| `MSNT_SHOT_PAGE=n` | sagosidan `n` (`story_page` i `core/campaign.h`); bilden syns bara när `MSNT_SHOT_LEVEL` är en bana i sidans region |
| `MSNT_SHOT_PAIR=0–2` | paret: Lasse + Majken, Lasse + Stina eller Majken + Stina, med deras texter och sagobilder |
| `MSNT_SHOT_JUL=1` | julnatten, vilket datum det än är |
| `MSNT_SHOT_MENU=n`, `MSNT_SHOT_BOOK=n` | en meny, eller sagoboken med svaret `n` på hur många (0 två, 1 en, 2 nätet); `MSNT_SHOT_SEL` väljer rad och `MSNT_SHOT_BLANK=1` visar den som första gången |
| `MSNT_SHOT_NIGHT=procent`, `MSNT_SHOT_DREAM=1` | hur långt natten har gått, och Marans spegelvända dröm |

`sips -s format png bild.bmp --out bild.png` gör om bilden till PNG. Fler variabler finns i `scripted_frames` i `platform/sdl/main.c`.

**Webbversionen:**

```bash
emcmake cmake -S . -B build-web -DMSNT_TESTS=OFF -DCMAKE_BUILD_TYPE=Release && cmake --build build-web
```

```bash
python3 -m http.server 8642 --directory build-web/site
```

Öppna sedan http://localhost:8642.

**Mac OS 7.5–9 (PowerPC):** kräver [Retro68](https://github.com/autc04/Retro68), byggt med `build-toolchain.bash --no-68k --no-carbon`.

```bash
cmake -S . -B build-mac -DMSNT_TESTS=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$HOME/Retro68-build/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake && cmake --build build-mac
```

Resultatet hamnar i `build-mac/platform/mac/`: `MSNT.dsk` är en diskavbild med programmet och `MSNT.bin` är programmet i MacBinary. `MSNTSelftest` skriver ut samma kontrollsummor som `core_selftest`. CI bygger samma filer och lägger dem på Pages under `mac/`. Diskavbilden får där också filen *Läs mig först* (`platform/mac/las-mig-forst.txt`), och programmet görs också som BinHex (`tools/binhex.py`), som överlever flytten till en riktig gammal Mac. `mac/version.txt` talar om byggets nummer för uppdateringarna via reläet.

Programmet ber om 8 MB minne och nöjer sig med 7 MB. Regionernas bilder läses från resursfilen i delar, så att Macen bara håller det den visar: regionens bilder, julens i julen och sagobilderna för det par som spelar. Som mest är det 2,8 MB (Skogen). *MSNT timing* visar hur mycket minne som var kvar, men det är inte provat på en riktig Mac om 7 MB räcker.

Mac-versionen ställer om skärmen till 256 färger och döljer menyraden medan den körs. Med Kommando-Q avslutar du. Då skrivs bildfrekvensen, tiden för ritning och blittning och hur mycket minne som var kvar till filen `MSNT timing` bredvid programmet. F1 visar bildfrekvensen i spelet.

Om spelet går långsammare än 24 bilder per sekund under de första 3 sekunderna byter det till låg detalj. Då används tre sammanslagna bakgrundslager i stället för sex. F2 växlar detaljnivå för hand. `MSNTBench` mäter hur lång tid det tar att rita en bildruta på den egna Macen, och lokalt gör `build/platform/sdl/msnt_bench` samma sak. Mätningar, uppskattningar för en 601 och vad som återstår finns i [docs/PRESTANDA.md](docs/PRESTANDA.md).

Varje push till `main` kör testerna och publicerar webbversionen på GitHub Pages, men bara om testerna går igenom.

## Trailern

```bash
tools/trailer/make.sh
```

Gör trailern direkt ur spelet, i två versioner med samma klipp (`platform/common/trailer_shots.c`), var och en lång (69 s) och kort (15 s):

- `build/trailer/trailer_webb.mp4` och `trailer_webb15.mp4`: webbens vektorgrafik i 1920×1080 och 50 bilder i sekunden. Webbsidan har ett trailerläge (`index.html?trailer`) som `tools/trailer/record.mjs` filmar bild för bild i en fönsterlös Chromium. Den Chromium som Playwright har lagt i `~/Library/Caches/ms-playwright` används, eller den som `CHROME` pekar på.
- `build/trailer/trailer.mp4` och `trailer15.mp4`: Macens 8-bitarsbilder i 640×480.

Två vana datorspelare spelar klippen, och `tools/trailer.c` mixar musiken och ljuden till båda. Spelet är deterministiskt, så samma bygge ger samma trailer, och den kan göras om efter varje ändring. MP4-filerna görs med macOS egna AVFoundation, så ffmpeg behövs inte. Det tar några minuter.

### Trailern "Välj två"

```bash
tools/trailer/make_valj_tva.sh          # allt
tools/trailer/make_valj_tva.sh klipp    # bara klippningen igen
tools/trailer/make_valj_tva.sh snabb    # klippningen i 25 bilder/s, för att titta snabbt
```

En andra trailer på 75 sekunder (`docs/PLAN_TRAILER2.md`), som blandar 3D-scener från Blender med spelklipp. Den hamnar i `build/trailer2/Midsommarnattens_tjuv_Valj_tva.mp4`. Den första trailern påverkas inte.

- **Klippningen** står i `tools/trailer/klipp.txt`: segmenten i ordning, textskyltarna, titeln och musiken. Ändra där och kör `klipp`.
- **Spelklippen** finns i `platform/common/trailer2_shots.c`. Paren spelar där, och ett klipp kan ha ett manus med knapptryck, som Stinas långa ton. `msnt_trailer2 sok` visar var i banorna något händer, `spar` visar var figurerna är steg för steg, och `bilder` sparar stillbilder av ett klipp i Macens bild.
- **Webbens bild** filmas av `tools/trailer/record2.mjs`, ett klipp i taget. Macens bild till den delade bilden görs av `msnt_trailer2 mac`, och ljudet av `msnt_trailer2 ljud`.
- **Blender-scenerna** görs av `tools/trailer/blender/rendera.sh` från figurerna i `~/blender/Utan titel.blend` (`FIGURER`), och hamnar i `build/trailer2/blender/`. En scen som saknas visas som en platshållare.
- **`tools/trailer/compose.swift`** klipper ihop allt med AVFoundation.

## Filmerna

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

## Julnatten

Från 1 november till 6 januari är spelet en julnatt: **Julnattens tjuv**. Det blir snö och norrsken, en julgran i stället för midsommarstången, pepparkakshästar, lussekatter, julblommor och Jultomten med säck. Musiken spelas med celesta och slädbjällror. Under den tiden börjar sagobokssidan med raden *"Det var* **julnatt** *"*, och där kan man byta till **midsommarnatt** om man hellre vill ha sommar.

Julen är bara bilder, ljud och ord, så korsspelet påverkas inte. Stugorna har snö på taken, fönstersken och rök, och figurerna lämnar fotspår och andas moln i kylan. Med `?jul=1` eller `?jul=0` i webbadressen väljs läget direkt. Vinterbakgrunderna görs med `python3 tools/bg_jul.py`. Macens julbilder fångas med `capture.html?jul` i `tools/capture_art.py`. Mer finns i [docs/PLAN_JUL.md](docs/PLAN_JUL.md).

## Korsspel och determinism

Webben och Mac OS 7 kör samma C-kärna, så samma frö och samma knapptryckningar ger exakt samma spel. `core_selftest` spelar varje bana i två minuter med slumpade knapptryckningar för fem frön, med de tre paren i tur och ordning, och skriver ut en kontrollsumma av tillståndet. CI kör samma test i WebAssembly (`node tools/web_selftest.mjs`) och på 32-bitars big-endian PowerPC under QEMU, med samma byteordning som Mac-versionen. Utskrifterna måste vara identiska, annars publiceras ingenting. Mac-programmet `MSNTSelftest` ska ge samma utskrift.

Webbens grafik får gå före Macens, men kärnan måste rymmas på en PowerPC 601. Den dag en regeländring inte gör det kan Macen få en egen utgåvelinje med en klassisk webbversion för korsspel. Planen finns i [docs/UTGAVELINJE.md](docs/UTGAVELINJE.md).

## Kontroller

Standardtangenterna gäller platserna: den första i paret har den vänstra uppsättningen och den andra den högra. Stina är alltid den andra, och med Majken + Stina har Majken den vänstra.

| | Pappa Lasse | Majken |
| --- | --- | --- |
| Gå (håll in för att springa) | A / D | ← / → |
| Hoppa | W | ↑ |
| Attack | E: stålnyckel | Enter: slangbella |
| Ner | S i luften: magplask | ↓ i spring: glidtackling |
| Special | S + E: fickuret | ↓ + Enter: maskrosblås |
| Axlarna | E kastar upp Majken när hon sitter på hans axlar | hoppa ner på pappas axlar; ↑ hoppar högt därifrån, ↓ tar henne ner |
| Stina | | Enter: ljudvåg i sälgpipan, ↓ + Enter: lång ton, ↓ vid en springa eller gärdesgård: kryp |
| Sten (Berget) | S bredvid en sten lyfter den, E kastar, S ställer ner, S i luften släpper | |

Lyktan i Myren tas av den som går fram till den, och attack ställer ner den; bäraren kan inte kasta eller skjuta. Maskrosfröet i Skogen tas på samma sätt: håll in hopp i luften för att glida, och attack släpper det. Smultron ger tillbaka en dalahäst, och med alla sju sorters blommor får båda alla hästar tillbaka. I finalen på kullens topp tar man en gåva genom att stanna vid den en kort stund och bär den sedan fram till Mosslurven. Den som står helt stilla för länge i en plattformsbana kan få besök av Maran.

I hörnen syns figurerna och deras tre dalahästar. Fickuret i mitten visar natten, med en ljus kil för regionens del av den, och ringen blinkar rött när tiden håller på att ta slut. De sju blommorna sitter i en krans under uret och säcken med de återfunna ljuden bredvid. Banans namn syns de första sekunderna och i pausmenyn.

På webben fyller spelet hela webbläsarfönstret. Spelar man över nätet och den andra kan vara en Mac visar webben samma del av banan som Macen. Guiden **Spela på en gammal Mac** finns i titelmenyn, och som egen sida på `…/arcadesv/mac/` (`platform/web/mac.html`). Den visar vägen efter vad man har: ingen gammal Mac (Infinite Mac i webbläsaren), en emulator (diskavbilden) eller en riktig gammal Mac (BinHex-filen, som den gamla Macens egen webbläsare kan hämta från reläet över vanlig http). På en telefon spelar man en figur med knappar på skärmen i liggande läge, och datorn spelar den andra. Hålls telefonen på höjden fortsätter himlen ovanför bilden och marken under den; titeln säger att spelet fungerar bäst på en dator med tangentbord. Två datorspelare kan provspela banorna: `./build/msnt_playtest 200 rapport.md`. Se [docs/PROVSPELNING.md](docs/PROVSPELNING.md).

Titelskärmen visar Mosslurven som retas med kameran och knackar på glaset. Titeln är en kort meny: **Spela**, **Ljud**, **Musik**, på webben **Spela på en gammal Mac** och (på Mac och i SDL) **Avsluta**. Det finns ingen skärm med inställningar: det som fanns där frågar Tomten om i sagoboken, och resten sköts av tangenter. Piltangenterna eller W och S väljer, mellanslag, Enter eller E bekräftar och Esc går tillbaka. **Spela** slår upp sagobokssidan *Innan natten börjar*, där Tomten frågar och svaren fylls i som en saga: om man fortsätter där man somnade, börjar om vid grinden eller plockar smultron i en öppnad bonusbana först, vilka två som smyger ut, om man är två vid samma tangentbord, en med datorn eller två vid varsin dator (och på webben framför tv:n med telefoner), vem man själv är, var kompisen finns, hur modiga man känner sig (lätt läge) och om talgoxen ska viska ett råd när man kör fast (hjälpen). I jultiden frågar han först om det är julnatt eller midsommarnatt. ← → byter ordet, och **Vänd blad** börjar. Bredvid Vänd blad finns **Tangentkort**, där man ser och byter tangenterna. Första gången är raderna tomma tills man svarat; sedan minns spelet svaren, så det räcker att trycka Enter. Bilden bredvid visar de två vid grinden. Hur man spelar lär man sig i spelet: Tomten visar tangenterna i 1-1, och i Trädgården förklaras fickuret, dalahästarna och blommorna första gången de dyker upp. Pausmenyn har **Tangentkort**, **Ljud**, **Musik** och **Hjälp**. På tangentkortet kan var och en välja egna tangenter; tabellen ovan visar standardtangenterna, och Tomtens tips i första banan nämner de tangenter man har valt. På sagoboksidorna vänder hopp eller attack bladet. Esc öppnar pausmenyn, R börjar om banan och F1 visar felsökningsinformation. Detaljnivån väljs av sig själv på Mac och i SDL-versionen: går de första sekunderna av spelet under 24 bilder i sekunden blir den låg. F2 växlar den för hand. M slår av och på ljudet, också i menyerna. F (på webben också dubbelklick) ger helskärm på webben och i SDL-versionen, och SDL-versionen minns det till nästa gång. Längst ner på sagobokssidan står vilka av de tangenterna som finns. Spelet pausar av sig självt när fönstret tappar fokus. Ljudeffekterna och musiken är desamma som på Mac. De räknas fram av `platform/common/sfx.c` och `platform/common/music.c` i WebAssembly och spelas med Web Audio. `./build/msnt_sfx_wav ljud.wav` skriver alla ljudeffekterna till en WAV-fil. Om musiken och hur man ändrar låten: [docs/MUSIK.md](docs/MUSIK.md).
