# Midsommarnattens tjuv

Ett 2D-plattformsspel för två spelare på samma tangentbord, för Mac OS 7 på PowerPC och för webbläsaren.

**Spela testversionen:** https://thohig.github.io/arcadesv/

Planen finns i [docs/PLAN.md](docs/PLAN.md) och designen i [docs/Arcade Sverige - designdokument.md](docs/Arcade%20Sverige%20-%20designdokument.md).

## Struktur

| Mapp | Innehåll |
| --- | --- |
| `core/` | Spelkärnan i C99 med 16.16 fixpunkt och fast tidssteg (50 steg/s). Ingen plattformskod och inga flyttal. |
| `platform/common/` | Ritning till en 8-bitars bildbuffert med palett, gemensam för alla plattformar. |
| `platform/sdl/` | Skal för datorn (SDL2) och för webben (Emscripten med SDL2). |
| `platform/web/` | HTML-sidan runt webbversionen. |
| `tools/` | Banverktyg (`build_level.py`) och typsnittsverktyg (`build_font.py`). |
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

**Webbversionen:**

```bash
emcmake cmake -S . -B build-web -DMSNT_TESTS=OFF -DCMAKE_BUILD_TYPE=Release && cmake --build build-web
```

```bash
python3 -m http.server 8642 --directory build-web/platform/sdl
```

Öppna sedan http://localhost:8642.

**Mac OS 7:** kommer i steg 9 i planen (Retro68).

Varje push till `main` kör testerna och publicerar webbversionen på GitHub Pages, men bara om testerna går igenom.

## Kontroller

| | Pappa Lasse | Majken |
| --- | --- | --- |
| Gå (håll in för att springa) | A / D | ← / → |
| Hoppa | W | ↑ |
| Attack | E: stålnyckel | Enter: slangbella |
| Ner | S i luften: magplask | ↓ i spring: glidtackling |
| Special | S + E: fickuret | ↓ + Enter: maskrosblås |

Mellanslag startar, Esc pausar, R börjar om och F1 visar felsökningsinformation.
