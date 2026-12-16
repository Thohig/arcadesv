# Midsommarnattens tjuv

Ett 2D-plattformsspel för två spelare, för Mac OS 7 på PowerPC och för webbläsaren. Man spelar två vid samma tangentbord, ensam med datorn som den andra figuren, eller över nätet med en kod, också mellan webben och en Mac. På webben och på Macen kan man också hitta en medspelare man inte känner, med Snabbspel eller i listan över dem som väntar.

**Spela testversionen:** https://thohig.github.io/arcadesv/ (i 2,5D). Den klassiska versionen, som ritar som förut och spelar med Macarna över nätet: https://thohig.github.io/arcadesv/klassisk/

## Spelet

Mosslurven har stulit farmors speldosa och ljuden ur trädgården, och familjen följer hans spår genom en midsommarnatt: tjugo banor i sex regioner, från Trädgården till Mosslurvens kulle. Alla tre är med, Pappa Lasse, Majken och lillasyster Stina, och datorn styr dem som ingen person styr. Från 1 november till 6 januari är det i stället en julnatt.

- [docs/SPELA.md](docs/SPELA.md): figurerna, banorna, tangenterna, sagoboken och menyerna
- [docs/FIGURER.md](docs/FIGURER.md): vad varje figur kan och hur paren fungerar
- [docs/NATVERK.md](docs/NATVERK.md): nätspel, också med någon man inte känner
- [docs/README.md](docs/README.md): all dokumentation, med vad som gäller nu och vad som är planer och historik

## Struktur

| Mapp | Innehåll |
| --- | --- |
| `core/` | Spelkärnan i C99 med 16.16 fixpunkt och fast tidssteg (50 steg/s). Ingen plattformskod och inga flyttal. |
| `platform/common/` | Ritning till en 8-bitars bildbuffert med palett, som Mac-versionen ska visa. |
| `platform/sdl/` | Utvecklingsskal för datorn (SDL2), inte en version för spelare. Följer `main` och används för att prova kärnan, köra tester och bygga trailrar, filmer och fartmätningen. Det ritar i 8 bitar som Macen, men Macens egen bild finns på grenen `mac-1` ([UTGAVELINJE.md](docs/planer/UTGAVELINJE.md)). |
| `platform/web/` | Webbversionen: kärnan som WebAssembly (`web_api.c`) och en sida som ritar allt som vektorgrafik (SVG), med mjuka mellanbilder mellan kärnans steg. |
| `platform/mac/` | Mac OS 7.5–9 (Retro68). Regionernas bilder ligger som `'ARTR'`-resurser i delar och läses en region i taget (`art_res.c`). |
| `platform/net/` | Nätspel i låst takt: AppleTalk mellan Macar, och ett relä (`tools/relay/`) mellan webb och Mac. Se [docs/NATVERK.md](docs/NATVERK.md). |
| `assets/art/` | Figurerna och bakgrunderna fångade från webbsidans SVG (`tools/bilder/capture_art.py`) och kodade till 256 färger (`tools/bilder/build_assets.py`). |
| `assets/backgrounds/` | Bakgrunderna som vektorgrafik, en himmel och fem lager per region, plus bonusbanornas smultronvarianter och titelns och slutets gård vid tjärnen. De ritas av `tools/bilder/bg_vector.py`. Webben visar dem renderade i Blender (`l0.webp`–`l4.webp` bredvid SVG-filerna), Macen fångar SVG-filerna ([docs/BAKGRUNDER.md](docs/BAKGRUNDER.md)). |
| `tools/` | Verktygen, en mapp per sak: `bilder/` (bakgrunderna, Blender-lagren, bildfångsten och typsnitten för Macen), `banor/`, `prov/` (provspelning och självtest), `ljud/`, `mac/` (Macens paket), `film/`, `trailer/` och `relay/` (reläet för nätspel). Se [tools/README.md](tools/README.md). |
| `assets/levels/` | Banor i Tiled-format. Se [docs/LEVEL_FORMAT.md](docs/LEVEL_FORMAT.md). |
| `tests/` | Tester av kärnan som körs utan grafik. |
| `docs/` | Dokumentationen: hur spelet fungerar nu, planerna och det som fanns före koden. Se [docs/README.md](docs/README.md). |
| `build/`, `build-*/` | Byggen och verktygens arbetsfiler. Checkas inte in. |
| `filmer/` | De färdiga filmerna, trailrarna och jämförelsebilderna (`hela-spelet/`, `trailrar/`, `forklarar/`, `jamforelser/`). Checkas inte in. Se [docs/FILMER.md](docs/FILMER.md). |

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

Resultatet hamnar i `build-mac/platform/mac/`: `MSNT.dsk` är en diskavbild med programmet och `MSNT.bin` är programmet i MacBinary. `MSNTSelftest` skriver ut samma kontrollsummor som `core_selftest`. CI bygger samma filer och lägger dem på Pages under `mac/`. Diskavbilden får där också filen *Läs mig först* (`platform/mac/las-mig-forst.txt`), och programmet görs också som BinHex (`tools/mac/binhex.py`), som överlever flytten till en riktig gammal Mac. `mac/version.txt` talar om byggets nummer för uppdateringarna via reläet.

Programmet ber om 8 MB minne och nöjer sig med 7 MB. Regionernas bilder läses från resursfilen i delar, så att Macen bara håller det den visar: regionens bilder, julens i julen och sagobilderna för det par som spelar. Som mest är det 2,8 MB (Skogen). *MSNT timing* visar hur mycket minne som var kvar, men det är inte provat på en riktig Mac om 7 MB räcker.

Mac-versionen ställer om skärmen till 256 färger och döljer menyraden medan den körs. Med Kommando-Q avslutar du. Då skrivs bildfrekvensen, tiden för ritning och blittning och hur mycket minne som var kvar till filen `MSNT timing` bredvid programmet. F1 visar bildfrekvensen i spelet.

Om spelet går långsammare än 24 bilder per sekund under de första 3 sekunderna byter det till låg detalj. Då används tre sammanslagna bakgrundslager i stället för sex. F2 växlar detaljnivå för hand. `MSNTBench` mäter hur lång tid det tar att rita en bildruta på den egna Macen, och lokalt gör `build/platform/sdl/msnt_bench` samma sak. Mätningar, uppskattningar för en 601 och vad som återstår finns i [docs/PRESTANDA.md](docs/PRESTANDA.md).

Varje push till `main` kör testerna och publicerar webbversionen på GitHub Pages, men bara om testerna går igenom.

**Provspelning och ljud:** två datorspelare provspelar banorna med `./build/msnt_playtest 200 rapport.md` ([docs/PROVSPELNING.md](docs/PROVSPELNING.md)). `./build/msnt_sfx_wav ljud.wav` skriver alla ljudeffekterna till en WAV-fil, och [docs/MUSIK.md](docs/MUSIK.md) berättar hur man ändrar låten.

## Korsspel och determinism

Webben och Mac OS 7 kör samma C-kärna, så samma frö och samma knapptryckningar ger exakt samma spel. `core_selftest` spelar varje bana i två minuter med slumpade knapptryckningar för fem frön, med de tre paren i tur och ordning, och skriver ut en kontrollsumma av tillståndet. CI kör samma test i WebAssembly (`node tools/prov/web_selftest.mjs`) och på 32-bitars big-endian PowerPC under QEMU, med samma byteordning som Mac-versionen. Utskrifterna måste vara identiska, annars publiceras ingenting. Mac-programmet `MSNTSelftest` ska ge samma utskrift.

Macen är fryst på grenen `mac-1` sedan 2026-12-15 (se [docs/planer/UTGAVELINJE.md](docs/planer/UTGAVELINJE.md)). Pages-flödet bygger Mac-versionen och den klassiska webbversionen under `klassisk/` från den grenen, med samma kärna. Webben på `main` ritar i 2,5D och spelar bara med andra på webben; korsspelet med Macen går genom `klassisk/`. Rättelser som också gäller Macen förs över till `mac-1` med `git cherry-pick`.

## Trailrar och filmer

`tools/trailer/make.sh` gör trailern, `tools/trailer/make_valj_tva.sh` trailern "Välj två" och `tools/film/make.sh` filmerna, också två filmer av hela spelet för felgenomgång. Se [docs/FILMER.md](docs/FILMER.md).

## Licens

Midsommarnattens tjuv © 2026 Thohig. Spelet, både koden och bilder, musik och texter, får användas, ändras och spridas enligt GNU General Public License version 3 eller senare ([LICENSE](LICENSE)). Den som sprider spelet, ändrat eller inte, ska ge med källkoden under samma licens. Det kommer utan någon garanti.

Två delar kommer från andra och har egna licenser:

| Del | Licens |
| --- | --- |
| Menyikonerna, "Fantasy Icons" av CoMiGo ([assets/icons/LICENS.txt](assets/icons/LICENS.txt)) | CC0 |
| three.js ([platform/web/three/LICENSE](platform/web/three/LICENSE)) | MIT |

Macens typsnitt görs av Aileron Regular (CC0) med `tools/bilder/build_font.py`.
