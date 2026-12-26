# Verktygen

En mapp per sak. Alla körs från projektets rot, till exempel `python3 tools/bilder/bg_vector.py`.

| Mapp | Vad | Filerna |
| --- | --- | --- |
| `bilder/` | Bakgrunderna och Macens bilder | `bg_vector.py` ritar bakgrunderna som SVG och `bg_jul.py` deras julversioner. `bg_blender/` renderar webbens lager i Blender. `capture_art.py` med `capture/capture.html` fångar figurerna och bakgrunderna ur webbsidan till `assets/art/`, och `build_assets.py` gör dem till Macens 8-bitarsbilder. `build_font.py` gör Macens typsnitt. Se [docs/BAKGRUNDER.md](../docs/BAKGRUNDER.md). |
| `banor/` | Banorna | `build_level.py` gör om Tiled-banorna i `assets/levels/` till det binära formatet. Se [docs/LEVEL_FORMAT.md](../docs/LEVEL_FORMAT.md). |
| `prov/` | Provspelning och självtest | `playtest.c` (`msnt_playtest`), `fuzz.c` (`msnt_fuzz`) och `campaign_run.c` (`msnt_campaign`) låter datorspelare spela banorna och kampanjen. `web_selftest.mjs` kör självtestet i WebAssembly. Se [docs/PROVSPELNING.md](../docs/PROVSPELNING.md). |
| `ljud/` | Ljud till WAV | `music_wav.c` och `sfx_wav.c` skriver Macens låt och ljuden som WAV-filer, och `music_hq_wav.c` webbens låtar. Se [docs/MUSIK.md](../docs/MUSIK.md). |
| `mac/` | Macens paket | `binhex.py` gör `.hqx` och `finder_zip.py` zip-filen som Finder packar upp med resursgrenen. |
| `film/` | Filmerna | Filmerna av hela spelet (`make.sh`, `game.mjs`, `film_mac.c`), jämförelsefilmen för 2,5D (`jamfor_25d.mjs`) och filmerna med speakerröst (`make_rost.sh`, `capture.mjs`, `capture_dator.mjs`). Se [docs/FILMER.md](../docs/FILMER.md). |
| `trailer/` | Trailrarna | `trailer.c` och `trailer2.c` spelar klippen och mixar ljudet, `make.sh` och `make_valj_tva.sh` gör trailrarna, `make_papperteatern.sh` med `blender/` och klipplistorna `klipp3.txt`–`klipp7.txt` papperteatern och sagan, och `make_ur_filmen.sh` trailrarna ur filmerna. Se [docs/FILMER.md](../docs/FILMER.md). |
| `relay/` | Reläet för nätspel | `relay.mjs` och dess test (`relay_test.mjs`), och `server/` med installationen på servern. Se [docs/NATVERK.md](../docs/NATVERK.md). |

Det som verktygen gör, filmer och bilder, hamnar i `build/` eller `filmer/`, som git inte tar med.
