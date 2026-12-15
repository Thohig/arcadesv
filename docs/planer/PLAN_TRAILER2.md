# Trailer 2: "Midsommarnattens tjuv – Välj två"

Förslag 2026-12-13. Användaren godkände planen samma dag, och den byggdes i grenen `trailer-valj-tva`. Användaren bad också att Blender-scenerna skulle göras här, genom att styra Blender (se nedan).

**Avvikelser från planen:**
- Spelklippen ligger i en egen lista, `trailer2_shots.c`, som `trailer_count`/`trailer_shot` når som version 2. `tools/trailer/trailer2.c` har också lägena `spar` (var figurerna är steg för steg) och `bilder` (stillbilder i Macens bild).
- **Blender-scenerna görs av skript.** `tools/trailer/blender/scener.py` och `rendera.sh` styr Blender från kommandoraden (`-b`). De hämtar figurerna ur `~/blender/Utan titel.blend` utan att ändra filen, bygger kulisserna och renderar i 25 bilder/s.
- Webbens klipp filmas som en film per klipp (`build/trailer2/webb/k07.mp4`), inte som JPEG-filer.
- I den delade bilden visas båda bilderna hela: Macens 4:3 (960×720) och webbens 16:9 (960×540). Webben visar alltså en bredare bit av banan än Macen, men samma steg.
- Flaggan `TF_NO_VEIL`: drömklippet visar den spegelvända banan direkt, utan den mörka övergången med texten.
- Adressen är `thohig.github.io/arcadesv`, och raden under titeln är "Ett plattformsspel för två · Mac OS 7 och webbläsaren".
- Det som syns i klippen kontrolleras av `tests/test_trailer.c`. Den gamla trailerns kontrollsummor är tagna från `main` (c5bdaff), och dess ljud och Mac-bilder gav samma md5 efter ändringen.

**Hittat på vägen, rättat 2026-12-13:** När Stina var spelare 2 och blåste den långa tonen stod det "Piiiip! (har redan)". `whistle_call` i `core/actors.c` skickade spelarens nummer som händelsens `arg`, och webben och `scene.c` läser `arg` 1 som "har redan". Samma fel fanns i 18 andra texter (`actors.c`, `stone.c`, `hinder.c`, `bog.c`), som nu alla skickar 0. Rättelsen ändrar `game_hash` men inte kärnans fingeravtryck, så Macen och webben måste uppdateras samtidigt.

---

Planen som den godkändes:

Det här är en ny trailer på cirka 75 sekunder, som ska finnas bredvid den nuvarande. Den nuvarande (`tools/trailer/trailer.c`, `platform/common/trailer_shots.c`, `tools/trailer/make.sh`) ska göra exakt samma filmer som förut. Den nya blandar klipp ur spelet med 3D-scener från Blender, som levereras som PNG-sekvenser. Jag gör spelklippen, textskyltarna och ljudet, och klipper ihop allt till en MP4.

## Hur trailern görs i dag

- `trailer_shots.c` har en lista med klipp: bana, startpunkt, steg som spelas innan, längd i bilder (25/s), specialläge (`S_PLAY`, `S_DREAM`, `S_FINALE` …), vilka instrument som hörs och en textrad.
- `tools/trailer/trailer.c` (`msnt_trailer`) spelar klippen med två datorspelare (`BOT_EXPERIENCED`) och ritar Macens 8-bitarsbild (`scene.c`, 640×480). Det mixar också musiken (`music.c`) och spelets ljud (`sfx.c`) till `audio.wav`. Med `webb` blir det ett steg per bild (50/s), och då görs bara ljudet.
- Webbsidans trailerläge (`index.html?trailer`, `web_api.c`: `msnt_trailer_*`) spelar samma klipp ur samma kärna. `tools/trailer/record.mjs` styr sidan bild för bild i en huvudlös Chromium och tar en JPEG per steg.
- `encode.swift` gör Macens MP4 och `encode_web.swift` webbens. Båda använder AVFoundation, eftersom ffmpeg inte finns.
- Filmverktygen från 2026-12-13 (`tools/film/`) tillför `encode_stream.swift` (HEVC från en ström av bilder), `mux.swift` (ljud under en färdig film) och en egen JS-klocka i `game.mjs`, som behövs för att Chromium inte ska hänga.

Eftersom kärnan är deterministisk ger samma klipp samma steg på webben och på Macen. Det är det som gör akt 4 (delad bild) möjlig.

## Blender-filen (`~/blender/Utan titel.blend`)

Användaren har lagt figurerna där. Så här ser filen ut i dag:
- Samlingen **Midsommarfigurer**: Pappa Lasse (keps, skägg, nyckelring), Majken (gul klänning, flätor med blommor), Stina (grön klänning, mössa med tofs, lykta) och Mosslurven (mosskropp, svamp på huvudet, svans och **speldosan** i handen). Varje figur är en tom (empty) med delar under sig. Materialen har tecknad kontur (`Kontur`).
- **Äng** (14×14 m), en sol och en punktlampa, en kamera med 38 mm objektiv, och **Kamerasnurr**: en tom med en animering över 240 bilder, som får kameran att snurra runt figurerna.
- Bilden är 1920×1080 med EEVEE och AgX, i **24 bilder/s**.
- **Ingen figur har skelett.** Delarna kan bara animeras var för sig med nyckelbilder.

Det här påverkar planen:
1. **Bildtakten.** Trailern görs i 50 bilder/s, eftersom spelet tar 50 steg per sekund och webbens klipp filmas så. Blender bör rendera i 50 (eller 25, som jag dubblar). Med 24/s måste varje Blender-bild visas olika länge, och då hackar rörelserna. **Förslag:** ställ scenen på 25 bilder/s innan något animeras.
2. **"Figuren snurrar på en stubbe"** (akt 2) passar Kamerasnurr som den är. Det som saknas är en stubbe och att bara en figur syns åt gången.
3. **Mosslurven smyger, tar speldosan och ler snett** (akt 1) och **ansiktena i fönstret** kräver animering av delar, eller ett skelett. Det är det största arbetet på Blender-sidan och påverkar inte mitt arbete. Jag skriver bara ner vad jag behöver få levererat (se nedan).
4. Stugan med fönstret, trappan, tjärnen och datorbordet med Macen och laptopen finns inte i filen ännu.

## Vad Blender ska leverera

Åtta scener, var och en som en mapp med PNG-filer (`0001.png`, `0002.png` …), 1920×1080, i 25 eller 50 bilder/s:

| Mapp | Akt | Längd | Innehåll |
| --- | --- | --- | --- |
| `b1_tjarnen` | 1 | 6 s | Midsommarnatt vid tjärnen, speldosan på trappan |
| `b2_stolden` | 1 | 6 s | Mosslurven smyger fram och tar speldosan |
| `b3_leendet` | 1 | 3 s | Han ler snett mot kameran (skylten läggs på av mig) |
| `b4_fonstret` | 1 | 3 s | Ett fönster tänds, tre ansikten tittar ut |
| `b5_lasse`, `b5_majken`, `b5_stina` | 2 | 3 s var | Figuren snurrar på en stubbe |
| `b6_tre` | 2 | 2 s | De tre på var sin stubbe |
| `b7_datorer` | 4 | 3 s | Beige Mac från 1995 och modern laptop på ett bord; kameran åker in i en skärm |

Mapparna läggs i `build/trailer2/blender/`, eller i den mapp som `BLENDER=` pekar ut. De checkas inte in, eftersom de är för stora. **Saknas en scen gör klippverktyget en mörk platshållare med scenens namn**, så att trailern kan klippas och provas innan Blender-scenerna finns.

## Filer

**Nya**
- `docs/planer/PLAN_TRAILER2.md`: den här planen.
- `platform/common/trailer2_shots.c`: spelklippen i den nya trailern, som en egen lista (`trailer_count`/`trailer_shot` får version 2). Klippen delar `trailer_shot_t` med de gamla.
- `tools/trailer/trailer2.c` → målet `msnt_trailer2`, med tre lägen:
  - `ljud`: hela trailerns ljud, 75 s, också under Blender-scenerna (se Ljudet).
  - `mac <klipp>`: Macens bilder för ett klipp i 50 bilder/s, som BMP-ström till `encode_stream` (som `film_mac.c`). Behövs bara för akt 4.
  - `sok`: hjälp för att hitta klippen. Spelar banorna med varje par och skriver ut steg och x-läge när något särskilt händer: någon sätter sig på axlarna, en sten lyfts, en glidtackling, en kotte träffar, Stina kryper under en gärdesgård, den långa tonen söver ett irrbloss, en fälla, en skata tar en blomma, Mosslurven smiter. Klipplistan fylls sedan i från den utskriften.
- `tools/trailer/make_valj_tva.sh`: gör allt, som `make.sh` men för den nya trailern. Utdata hamnar i `build/trailer2/`.
- `tools/trailer/record2.mjs`: filmar webbens klipp. Det bygger på `record.mjs`, men med JS-klockan från `film/game.mjs` och en bildstorlek per klipp (halv bredd i akt 4).
- `tools/trailer/klipp.txt`: klipplistan, med en rad per segment (start, längd, källa, skylt, övertoning).
- `tools/trailer/compose.swift`: klipper ihop allt efter `klipp.txt`. Det läser PNG (Blender), JPEG (webben) och Macens bilder, gör övertoningar, lägger på skyltar med CoreText (Georgia kursiv, gräddvit, som webbtrailerns), sätter ihop den delade bilden i akt 4, och skriver HEVC eller H.264 med ljudet via AVFoundation.

**Ändrade, utan att den gamla trailern påverkas**
- `trailer_shots.h`: `trailer_shot_t` får tre fält **sist**: `pair` (vilka figurer), `keys` (manus med knapptryck, se nedan) och `flags`. De gamla listorna anger dem inte, så de blir 0, och 0 betyder Lasse och Majken och att datorn spelar. `trailer_start` anropar `game_init_carry` med paret. Enligt `figure.h` ger par 0 samma spel och samma kontrollsumma som `game_init`, så `msnt_trailer` och `?trailer` gör samma filmer som förut.
- `web_api.c` och `index.html`: `msnt_trailer_*` och `MSNT_TRAILER` får ta version 2. Skyltarna ritas inte av sidan i version 2, utan av `compose.swift`.
- `platform/sdl/CMakeLists.txt`: målet `msnt_trailer2`. `platform/web/CMakeLists.txt` behöver bara den nya källfilen.
- `tests/`: ett test som spelar de gamla klippen och kontrollerar att de ger samma kontrollsumma som före ändringen, och ett som kontrollerar att varje nytt klipp visar det det ska (till exempel att Lasse bär någon på axlarna under klippet).

## Hur klippen görs

**Spelets bilder.** Huvudbilden är webbens vektorgrafik i 1920×1080 och 50 bilder/s, eftersom den passar ihop med 3D-scenerna. Macens 8-bitarsbild används bara i akt 4.

**Paren.** Akt 2 visar Lasse+Majken, Lasse+Stina och Majken+Stina, och kräver därför fältet `pair`.

**Manus med knapptryck.** Datorspelarna gör inte alltid det klippet ska visa. Om Stina inte blåser den långa tonen själv (↓ + anfall), eller ingen lyfter en sten i rätt ögonblick, får klippet ett kort manus: från steg N trycker spelare k på bestämda tangenter i M steg, och sedan spelar datorn vidare. Manuset ligger i `trailer2_shots.c`, så att webben och Macen kör samma steg.

**Klippen, ungefär**

| Tid | Källa | Klipp |
| --- | --- | --- |
| 0–15 | Blender | b1–b3. Skylten "Han fuskar." vid 12–15 s |
| 15–18 | Blender | b4. Helt tyst |
| 18–21 / 21–24 | Blender / spelet | Lasse snurrar. Lasse+Majken: Majken på hans axlar, sedan lyfter han en sten (Berget) |
| 24–27 / 27–30 | Blender / spelet | Majken. Glidtackling och slangbellan |
| 30–33 / 33–36 | Blender / spelet | Stina. Kryper under en gärdesgård, och den långa tonen söver ett irrbloss (Myren) |
| 36–38 | Blender | b6 |
| 38–42 | Spelet | Tre klipp på cirka 1,3 s, ett för varje par som samarbetar. Skylten "Välj två av tre." |
| 42–56 | Spelet | Region 1–6, cirka 1,5 s var. Mosslurvens fusk emellan: en fälla, en skata, han smiter. 1 s av Marans spegelvända dröm |
| 56–59 | Blender | b7 |
| 59–68 | Spelet | Delad bild: Macen till vänster och webben till höger, samma klipp och samma steg. Skylten "Spela tillsammans – på samma tangentbord, över nätet, mellan 1995 och i dag." |
| 68–72 | Spelet | Toppen (`S_FINALE`): Mosslurven sätter sig, och speldosan spelar |
| 72–75 | Spelet | Titeln över festen, "Ett plattformsspel för två · Mac OS 7 och webbläsaren" och adressen |

**Den delade bilden.** Varje halva är 960×1080. Macens 640×480 förstoras jämnt till 960×720 med skarpa pixlar (1,5 gånger) och centreras på svart. Webben filmas i ett eget fönster på 960×1080, och samma steg nummer används på båda sidor. En smal ljus linje skiljer halvorna åt, och en liten etikett i varje hörn säger "Mac OS 7, 1995" och "Webbläsaren, i dag".

## Ljudet

Allt ljud mixas i C, som i dag. Därför stämmer musiken och spelets ljud med bilderna på steget.
- **Akt 1:** bara speldosan (melodin och de låga tänderna, utan andra instrument). Vid 15 s tystnar allt helt, och de tre sekunderna med fönstret är tysta.
- **Akt 2:** temat med alla instrument mycket lågt, och spelets ljud från klippen ovanpå.
- **Akt 3:** musiken växer med ett instrument per möte (`music_set_found`, G1 … G5), som i den nuvarande trailern. Drömmen spelas baklänges (`mus.reverse`).
- **Akt 4:** full musik, med ljudet från ett av klippen (de är ju samma).
- **Akt 5:** bara speldosan när han sätter sig, sedan alla instrument och stämman under titeln. De sista två sekunderna tonas ut.

Om Blender-scenerna ska ha egna ljud (steg, ett fönster som tänds) kan de levereras som `ljud.wav` i scenens mapp, och `compose.swift` lägger dem ovanpå. Det är valfritt.

## Ordning

1. Grenen `trailer-valj-tva`. Fälten `pair`, `keys` och `flags` och testet att den gamla trailern ger samma filmer. Kör ctest.
2. `msnt_trailer2 sok`, och klipplistan i `trailer2_shots.c`.
3. Webbens version 2 och `record2.mjs`. Spelklippen filmas.
4. Ljudet (`msnt_trailer2 ljud`).
5. `compose.swift` och `klipp.txt`, med platshållare för Blender-scenerna. Det ger en första hel trailer att titta på.
6. Akt 4: Macens bilder och den delade bilden.
7. `make_valj_tva.sh`. Ctest, commit. Ingen push utan att fråga.
8. När Blender-scenerna kommer: lägg dem i mappen och kör skriptet igen.

## Osäkert och att avgöra

- **Adressen.** Manuset säger `https://thohig.github.io/a`, medan den nuvarande trailern säger `thohig.github.io/arcadesv`. Jag tror att den förra är avklippt och använder `thohig.github.io/arcadesv` om inget annat sägs.
- **"Mac OS 7"** i manuset, och "Mac OS 7–9" i den nuvarande trailern. Jag skriver som manuset.
- **Klippen som datorn spelar.** Det är inte säkert att alla förmågor syns tydligt inom 3 sekunder utan manus med knapptryck. Det visar sökläget (steg 2).
- **Sälgpipan söver irrblosset bara med den långa tonen** (↓ + anfall). Ljudvågen går rakt igenom ett irrbloss (`actors.c`). Klippet visar därför den långa tonen.
- **Webbens bildutsnitt i akt 4.** Ett 960 px brett fönster visar troligen en annan bredd av banan än Macens 640×480. Samma ögonblick syns på båda sidor, men utsnittet kan skilja. Går det att låsa webbens kamera till Macens bredd? Det prövas i steg 6.
- **Bildtakten i Blender-filen** (24/s) bör ändras till 25 eller 50 innan scenerna animeras (se ovan).
- **Längden.** Med Blender-scenernas längder ovan blir det 75 s. Blir de längre eller kortare flyttas bara raderna i `klipp.txt`.
- **Julen.** Trailern görs bara för midsommar. Jultrailern (`jul`) finns inte för den nya.
