# The Thief of Midsummer Night

*Midsommarnattens tjuv* — a cooperative 2D platformer for up to three players, made for the web browser and for classic Mac OS 7 on PowerPC. One C core runs on both, step for step.

**▶ Play it in your browser:** https://thohig.github.io/arcadesv/

**Try the Mac OS 7 version** in an emulated Power Mac, also in the browser, on [Infinite Mac](https://infinitemac.org/1996/System%207.5.3%20-%20PowerPC?infinite_hd=false&saved_hd=false&disk_url=https%3A%2F%2Fthohig.github.io%2Farcadesv%2Fmac%2Femu%2Fmidsommarnattens-tjuv.zip), or download it for a real old Mac from the [latest release](https://github.com/Thohig/arcadesv/releases/latest).

The game is in English and Swedish: a browser set to Swedish starts in Swedish, every other one in English, and the story book has a row to switch.

![The family as paper-theatre puppets: Majken blows dandelion seeds, Stina rings her sleigh bell](docs/bilder/papperteatern.gif)

## The story

Mosslurk has stolen Grandma's music box and all the sounds of the garden, and the family follows his trail of moss through one Midsummer night: twenty levels in six regions, from the Garden to Mosslurk's hill. Dad, big sister Majken and little sister Stina are always all three there, and the computer plays whoever no person does. From 1 November to 6 January it is a Christmas night instead, with snow on the roofs.

![Dad, Majken and Stina follow the moss trail past the maypole in the Garden](docs/bilder/tradgarden.jpg)

![The story book: the Gnome waits by the gate with his lantern](docs/bilder/sagobok.jpg)

## What's in it

- **One, two or three players.** Two at one keyboard (a game pad for Stina), alone with the computer playing the other two, or over the internet with a four-digit code. On a TV the phones can be the game pads.
- **Find a stranger to play with.** *Quick game* or the list of players who are waiting, all from the game's own menu.
- **A story book instead of a title menu.** You answer the story's questions (how many of you, who you are, how brave) and the book becomes your settings.
- **Three characters who need each other.** Dad carries Majken on his shoulders and throws her high; the smallest crawls through badger setts. Each has one attack: a key, a dandelion, a willow whistle.
- **Folk-tale creatures from Swedish folklore,** music per region with nyckelharpa, and backgrounds painted as vectors and rendered in Blender, drawn in 2.5D with three.js.
- **A real Mac OS 7 version** (PowerPC, 256 colours, 8 MB of memory) that once played over the network with the web, now frozen on the `mac-1` branch.

## Under the hood

| Folder | What |
| --- | --- |
| `core/` | The game core in C99: 16.16 fixed point, a fixed time step (50 steps/s), no platform code and no floating point. |
| `platform/web/` | The web version: the core as WebAssembly (`web_api.c`) and a page that draws in 2.5D (three.js) or SVG, with smooth frames between the core's steps. |
| `platform/mac/` | Mac OS 7.5–9 (Retro68). Region art is stored as `'ARTR'` resources and loaded one region at a time. |
| `platform/sdl/` | A development shell (SDL2) for testing the core, running tests and making trailers and films. Not a version for players. |
| `platform/common/` | Drawing to an 8-bit palette frame buffer, as the Mac shows it. |
| `platform/net/` | Lockstep netplay: AppleTalk between Macs, and a relay (`tools/relay/`) for the web and the Mac. |
| `assets/` | Levels (Tiled format), backgrounds as vector art, characters, icons. |
| `tools/` | Background drawing, Blender layers, art capture, levels, playtesting, sound, the Mac package, films, trailers and the relay. See [tools/README.md](tools/README.md). |
| `tests/` | Headless tests of the core. |
| `docs/` | The documentation (in Swedish). Start at [docs/README.md](docs/README.md). |

### Same game everywhere: determinism

Because the web and Mac OS 7 run the same C core, the same seed and the same key presses give exactly the same game. `core_selftest` plays every level for two minutes with random input for five seeds and prints a checksum of the state. CI runs the same test natively, in WebAssembly (`node tools/prov/web_selftest.mjs`) and on 32-bit big-endian PowerPC under QEMU, the Mac's byte order. If the outputs differ, nothing is published.

## Building

You need CMake, a C compiler and Python 3. On a Mac:

```bash
brew install cmake sdl2 emscripten
```

**Tests:**

```bash
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
```

**The development shell (SDL2):** build as above, then:

```bash
./build/platform/sdl/msnt
```

With `MSNT_SHOT=picture.bmp` it draws a single frame to the file instead of opening a window; `MSNT_SHOT_LEVEL`, `MSNT_SHOT_STEPS`, `MSNT_SHOT_PAIR`, `MSNT_SHOT_JUL` and more choose what is shown (see `scripted_frames` in `platform/sdl/main.c`).

**The web version:**

```bash
emcmake cmake -S . -B build-web -DMSNT_TESTS=OFF -DCMAKE_BUILD_TYPE=Release && cmake --build build-web
```

```bash
python3 -m http.server 8642 --directory build-web/site
```

Then open http://localhost:8642. Add `?lang=en` or `?lang=sv` to choose the language, `?jul=0` or `?jul=1` for Midsummer or Christmas, and `?3d=0` for the flat SVG drawing.

**Mac OS 7.5–9 (PowerPC):** needs [Retro68](https://github.com/autc04/Retro68), built with `build-toolchain.bash --no-68k --no-carbon`. The Mac version lives on the `mac-1` branch.

```bash
cmake -S . -B build-mac -DMSNT_TESTS=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$HOME/Retro68-build/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake && cmake --build build-mac
```

The result is in `build-mac/platform/mac/`: `MSNT.dsk` is a disk image and `MSNT.bin` the program in MacBinary. CI also makes a BinHex copy that survives the trip to a real old Mac, and publishes them on Pages under `mac/`. Measurements and what a 601 can do are in [docs/PRESTANDA.md](docs/PRESTANDA.md).

Every push to `main` runs the tests and, only if they pass, publishes the web version to GitHub Pages. The classic SVG web version from `mac-1`, which plays over the network with the Mac, is at https://thohig.github.io/arcadesv/klassisk/.

**Playtesting and sound:** `./build/msnt_playtest 200 report.md` lets two computer players play through the levels, and `./build/msnt_sfx_wav sounds.wav` writes all sound effects to a WAV file.

## Licence

The Thief of Midsummer Night © 2026 Thohig. The game, both the code and the pictures, music and texts, may be used, changed and shared under the GNU General Public License version 3 or later ([LICENSE](LICENSE)). Whoever shares the game, changed or not, must share the source under the same licence. It comes with no warranty.

Two parts come from others and have their own licences:

| Part | Licence |
| --- | --- |
| The menu icons, "Fantasy Icons" by CoMiGo ([assets/icons/LICENS.txt](assets/icons/LICENS.txt)) | CC0 |
| three.js ([platform/web/three/LICENSE](platform/web/three/LICENSE)) | MIT |

The Mac's typeface is made from Aileron Regular (CC0) with `tools/bilder/build_font.py`.
