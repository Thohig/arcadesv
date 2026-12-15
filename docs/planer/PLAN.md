# Plan: Midsommarnattens tjuv – teknisk grund och Tjärnen 3-1

Status: **godkänd 2026-12-09** med rekommendationerna i fråga 1–6. Steg 0–5 är klara: kärnan, testerna och ett spelbart skal med platshållargrafik som publiceras på https://thohig.github.io/arcadesv/.

Källor: `docs/ursprung/DESIGNDOKUMENT.pdf` (designdokumentet) och `docs/ursprung/PROTOTYP.html` (facit för känslan). När de säger olika saker gäller uppdraget först, sedan prototypen och sist PDF:en, om inget annat beslutas i avsnitt 8. (Designdokumentet finns sedan 2026-12-11 också som [DESIGNDOKUMENT.md](../ursprung/DESIGNDOKUMENT.md), som är nyare än PDF:en och är den som gäller.)

---

## 1. Vad prototypen faktiskt innehåller

Det här har jag läst ut ur prototypens kod. Det är grunden för kärnan.

| Område | I prototypen |
| --- | --- |
| Koordinater | Världen ritas i en vy på 900×460. Marken ligger på y = 380 och banan är 4200 px lång. |
| Fysik | Variabelt `dt`, högst 33 ms. Acceleration 520 på mark och 300 i luft. Inbromsning 700 på mark och 200 i luft. Gravitation 980. Spring efter 0,55 s. |
| Hopp | Hopphöjd v²/2g: Lasse ≈ 56 px, Majken ≈ 70 px, Mosslurven ≈ 56 px. |
| Plattformar | Tio stockar med fast läge, som bara bär ovanifrån (med 4 px marginal). |
| Mosslurven | Jämför med den spelare som ligger längst fram. Under 70 px skuttar han i 1,2 s i 1,25 × springfart och tappar ett ljud. Över 300 px väntar han. Under 160 px springer han, under 240 px går han lite fortare. Han hoppar ibland på måfå. Vid banans slut står det "Han slapp undan igen …". |
| Nyckeln | Kastas i 430 px/s, vänder efter 0,42 s och söker sig tillbaka i 520 px/s. Den försvinner efter 2,5 s. |
| Kottar | Skjuts i 560 px/s med gravitation 500, högst tre åt gången. |
| Magplask | Vy = 760 nedåt. Stöten verkar inom 150 px och får väsen att ramla i 1,8 s. Mosslurven skräms inom 160 px. |
| Fickur | Allt utom spelarna står still i 3 s. Natten går fram 8 procentenheter. |
| Maskrosblås | 14 frön. Väsen som träffas sover i 3,5 s. |
| Glidtackling | 0,5 s i 1,15 × springfart. Väsen som träffas skräms bort. |
| Väsen | Placeras slumpvis. Vittror går i 40 px/s, grodor hoppar var 1,4 s och kråkor flyger i 70 px/s i en sinusvåg. Ett skrämt väsen tappar en blomma i 60 % av fallen. |
| Skada | Spelaren knuffas bakåt med 220 px/s och har 0,9 s skydd efteråt. När hästarna tar slut dyker figuren upp vid den andra och tappar en blomma. |
| Natten | Går från 0 till 100 % på 600 s (dt/6). Etiketterna är Skymning, Midnatt, Sen natt och Gryning. |
| Bakgrund | "Månsken vid tjärnen" består av en himmel och fem förrenderade PNG-lager, var och en 1800×460 och upprepade. Parallaxfaktorerna är 0,08, 0,16, 0,28, 0,42 och 0,6. Ovanpå ligger en blå ton (#0e1e44, 40 %). |
| Figurer | Skelettfigurer i SVG (ben, armar, bål och huvud) som poseras med rotationer i `pose()`. |

**Att ändra mot prototypen:**
- Prototypen använder `Math.random` för väsenplacering, Mosslurvens hopp och dekor. Kärnan använder i stället `rng.h` med frö, och väsen placeras i Tiled.
- Variabelt `dt` byts mot fast tidssteg. Därför blir hopphöjderna någon pixel lägre än prototypens. Testerna tål ±2 px.
- Prototypen har "tapped" knappar som nollställs per bildruta. Kärnan räknar ut tryck per steg ur föregående stegs indata.

---

## 2. Arkitektur och mappstruktur

```
core/                    portabel C99, ingen float, ingen plattformskod
  fixed.h                16.16 fixpunkt, mul/div via 64-bitars mellanled, isqrt, sin-tabell
  rng.h / rng.c          xorshift32 med frö, ett tillstånd i game_state
  input.h                struct per spelare: left, right, jump, down, attack (bitmask)
  tuning.h               alla värden från prototypen, i world units och fixpunkt
  physics.c/.h           rörelse, gravitation, hopp, landning, stockar ovanifrån
  actors.c/.h            Lasse, Majken, Mosslurven, väsen, projektiler, föremål
  game.c/.h              game_step(state, inputs[2]): regler, kamera, natt, blommor, hästar
  level.c/.h             läser binär bana från minnesbuffert (ingen fil-I/O i kärnan)
  events.h               händelsekö ut ur kärnan: ljud, textbubblor, skakning
  strings_sv.h           alla svenska texter, via sträng-id
platform/
  common/                delad renderingslogik: sprite-ark, kamera till skärm, gränssnitt
  sdl/                   SDL2: fönster, ritning, ljud, tangentbord (utvecklingsskal)
  web/                   Emscripten (se fråga 4), canvas 640×480, Web Audio
  macos7/                Toolbox, GWorld, blitter, Sound Manager, GetKeys, resurser
tools/
  build_assets.py        SVG → PNG → palett → maskar → Mac-resurser och PNG-ark
  build_level.py         Tiled (.tmx/.json) → .lvl
  pose.py                Python-port av prototypens pose() för att rendera animationsrutor
  requirements.txt       Pillow, resvg/cairosvg, numpy
assets/
  svg/characters/        lasse, majken, mosslurven (delar och poser)
  svg/creatures/         vittra, groda, kraka
  svg/items/             blommor (7), dalahäst, smultron, nyckel, kotte, frö, ljud (3)
  svg/gui/               skyltar, tulpan, rosett, fickur, ansikten
  backgrounds/moonlight/ himmel och lager 0–4 (PNG ur prototypen)
  levels/tjarnen_3_1.tmx
  palettes/              genererade .act/.json per region
tests/                   C-tester utan grafik, körs med ctest
docs/
build/                   genererat, inte versionshanterat
```

**Gränssnittet mellan kärna och skal:**
- `game_init(state, level_blob, seed)`
- `game_step(state, const input_t in[2])`: ett steg på 20 ms
- Ritningen ligger i `platform/common/scene.c`. Den läser tillståndet men ändrar det aldrig, och ritar till en 8-bitars bildbuffert med palett. SDL och webben visar bufferten genom paletten, och Mac-skalet ska lämna den till ett GWorld. Alla plattformar visar därför samma pixlar.
- `game_events(state)`: ljud och textbubblor som skalet tar hand om

Kärnan rör aldrig `malloc` under spel. Allt ligger i fasta arrayer i `game_state`. Då går tillståndet att kopiera, jämföra och hasha, vilket behövs för determinismtester, nätverksspel och återspelning.

**Tidssteg:** 50 steg per sekund. Skalet kör `game_step` så många gånger som verklig tid kräver, med en ackumulator, och högst 5 steg per bildruta. Vid 25 bildrutor per sekund på Mac blir det två steg per bildruta. Kärnan interpolerar inte, utan ritar senaste tillståndet. Det räcker vid 25 fps och håller saken enkel.

**Byggsystem:** CMake för allt. Retro68 levererar en CMake-toolchainfil för PowerPC, och Emscripten har `emcmake`. Samma `core/CMakeLists.txt` används av alla fyra målen (SDL, webb, Mac och tester).

---

## 3. Bildflöde

1. **Ur prototypen:** ett engångsskript (`tools/extract_prototype.py`) kör prototypens SVG-funktioner (figurer, väsen, blommor, dalahäst, gränssnitt) och sparar dem som SVG-filer i `assets/svg/`. Bakgrundslagren för Månsken plockas ur base64 till PNG. Därefter är filerna i `assets/` källan, och prototypen behövs inte längre. *(Byggdes aldrig så: figurerna ritas i stället i webbsidan och fångas till `assets/art/` med `tools/bilder/capture_art.py`, se [BAKGRUNDER.md](../BAKGRUNDER.md).)*
2. **Animationsrutor:** `pose.py` är en port av `pose()`. Den sätter rotationerna på delarna (`legF`, `armFk` och så vidare) och skriver en SVG per ruta: gå 8, spring 6, hopp 3 (upp, topp, ner), attack 3, glid, magplask, skrämd, ont och stå/andas 2.
3. **Rasterisering:** med resvg (`brew install resvg`) eller cairosvg i målstorlek (se fråga 1 om skala).
4. **Palett per region:** 256 platser.
   - 0 är vit och 255 svart (Mac-krav).
   - 16 platser är reserverade för tusch och mörka toner.
   - 64 platser går till figurer, väsen, föremål och gränssnitt. De är gemensamma för alla regioner, så att figurerna aldrig byter färg.
   - Resten (cirka 170) går till regionens bakgrund. Paletten tas fram med median cut eller k-means på bakgrundslagren.
5. **Maskar:** alfa ≥ 50 % blir 1, annars 0. Kanterna klipps hårt, eftersom tuschlinjen redan ger en ren kontur.
6. **Packning:**
   - **Mac:** ett eget spriteformat i resurser (`SPRT`: bredd, höjd, radlängd, 8-bitars pixlar och 1-bitars mask). Det blir snabbare att blitta än PICT och mindre än en GWorld per figur. Bakgrunder ligger som PICT eller rå 8-bitarsdata (`BGLY`). Paletten ligger som `clut` och `pltt`.
   - **Webb och SDL:** PNG-ark plus en JSON- eller binär atlas med samma sprite-id:n.
7. **Bakgrund på Mac:** prototypens fem lager slås ihop till högst tre (fjärran, mellan och nära). Se avsnitt 6.

---

## 4. Banformat

- **Tiled:** banan ritas i Tiled som objektlager: `platforms` (rektanglar, bara ovansidan räknas), `spawns` (lasse, majken, mosslurven), `creatures` (typ och eventuell stock), `pickups` (blommor, smultron), `decor` och `end`. Tjärnen 3-1 börjar som en exakt kopia av prototypens bana: tio stockar, längd 4200, 7 blommor och smultron på prototypens platser. Väsen läggs ut med fast placering i stället för slump.
- **Binärt `.lvl`:** big-endian, eftersom PPC läser det direkt och webben byter byteordning vid laddning. Filen börjar med magic `MSNT`, version och längd. Sedan följer sektioner med typ och längd, och alla tal är int16 eller int32. Mac lägger filen som resurs `LEVL`, webben som fil.

---

## 5. Leveranser i ordning

Varje steg avslutas med något som går att köra. Jag visar resultatet innan nästa steg.

**Webben och Mac är likvärdiga mål.** Webbversionen kör exakt samma kärna som Mac-versionen och är den som används för att testa spelmekaniken. Från steg 5 publiceras varje ändring automatiskt på https://thohig.github.io/arcadesv/. Mac-skalet ändrar aldrig spelreglerna, eftersom de bara finns i `core/`. Därför gäller det som testas på webben även på Mac.

| # | Steg | Klart när |
| --- | --- | --- |
| 0 | ~~`git init`, publikt repo och tom Pages-sida~~ (klart), CMake-skelett och tom `ctest` | `cmake --build` och `ctest` går igenom, lokalt och i GitHub Actions |
| 1 | `fixed.h`, `rng`, `input.h`, `tuning.h` och tester för fixpunkt och rng | Fixpunkttester passerar, samma frö ger samma sekvens |
| 2 | `physics.c`: gå, spring, hopp, landning och stockar | Test: hopphöjd ±2 px, spring efter 0,55 s (±1 steg), genom stocken nedifrån och landning ovanifrån |
| 3 | `actors.c` och `game.c`: attacker, väsen, Mosslurven, liv, blommor, natt och ljud | Test: bumerangen vänder och kommer tillbaka, högst en nyckel och tre kottar, fickuret fryser och natten +8. Mosslurven kan inte fångas med skriptad indata (10 000 slumpade körningar och spelaren som springer rakt fram) |
| 4 | `level.c` och `build_level.py` med Tjärnen 3-1 i Tiled | Test: banan laddas och ger samma stockar som prototypen. Determinism: två körningar med 5 minuter inspelad indata ger samma hash |
| 5 | SDL-skal med platshållargrafik (rektanglar), byggt både lokalt och med Emscripten. Actions kör testerna och publicerar webbversionen på Pages vid varje push till `main` | Två spelare kan spela hela banan på Mac-datorn **och på thohig.github.io/arcadesv**. Härifrån testas mekaniken på Pages. |
| 6 | ~~Bildflöde: extract, pose, rasterisering, palett och maskar~~ (klart 2026-12-09: prototypen ritas i en webbläsare av `tools/bilder/capture_art.py`, `tools/bilder/build_assets.py` gör palett och RLE) | Figurer, väsen och gränssnitt syns med 256-färgspaletten, lokalt och på Pages |
| 7 | ~~Bakgrund och gränssnitt~~ (klart 2026-12-09, alla fem lagren) | Tjärnen 3-1 ser ut och känns som prototypen på Pages. **Avstämning med dig.** |
| 8 | ~~Webbens finputs: ljud via Web Audio, skalning av canvas, fokus och tangentbord i webbläsaren, laddtid~~ (klart 2026-12-09) | Webbversionen är lika bra som Mac-versionen |
| 9 | ~~Retro68-installation och Mac-skal: GWorld, blitter, GetKeys, palett och `snd `~~ (klart 2026-12-09, startar i Infinite Mac med prototypens grafik) | Startar i SheepShaver, Lasse går, springer och hoppar. Bildfrekvensen mäts |
| 10 | ~~Prestandaarbete på Mac och README~~ (byggt 2026-12-09, ännu inte uppmätt på en riktig 601: se [PRESTANDA.md](../PRESTANDA.md)) | 25 fps, eller ett dokument över vad som saknas |

Steg 9 (Retro68) kan installeras i bakgrunden redan under steg 1–4, eftersom bygget tar ungefär en timme.

---

## 6. Prestanda på Mac: risker och upplägg

En snabb uppskattning visar att det här är uppdragets största risk.

- **Datamängd:** en hel skärm i 640×480 och 8 bitar är 300 KB. Eftersom bakgrunden scrollar med parallax ändras hela skärmen i varje bildruta när kameran rör sig. "Rita bara ändrade rektanglar" hjälper bara när kameran står still.
- **Budget:** vid 25 fps blir det 7,5 MB/s bara för CopyBits till skärmen. Lägg till komposition av 2–3 parallaxlager och sprites i GWorld. En 6100 delar minnesbussen med videon, och en 601 på 60 MHz klarar i praktiken 20–40 MB/s för enkel minneskopiering.

**Upplägg för att klara det:**
1. **Egen blitter med 32-bitars ord.** Stora ogenomskinliga block (himlen och det bakersta lagret) kopieras med `double`-laddning och lagring, vilket är 8 byte per instruktion på 601. Maskade lager kopieras med run-length-kodade "spann" i stället för en mask per pixel. Då hoppas genomskinliga partier över helt.
2. **Himlen ritas inte om varje bildruta.** Den har lägst parallax (0,08) och flyttar sig sällan en hel pixel. När den rör sig ritas en remsa.
3. **Tre lager på Mac:** himmel och fjärran ihop, mellan och nära. Det lägsta parallaxlagret ritas ihop med himlen i bygget.
4. **Spelplanen under skyltarna.** Gränssnittet ligger ovanpå spelet enligt uppdraget, men skyltarna ritas bara om när något ändras.
5. **Reservplan** om 640×480 inte räcker: PDF:en föreslår 512×384 för 601-maskiner. Det går att lägga till utan att ändra kärnan, eftersom bara kamerans vy och skalan påverkas.

**Mätning:** SheepShaver kör PPC-kod med JIT och är mycket snabbare än en 601, så bildfrekvensen där säger lite. Jag lägger in en räknare i Mac-skalet som mäter tid per del (logik, komposition, CopyBits) med `Microseconds()`. Jag provar också DingusPPC, som siktar på att emulera just 6100-familjen. Där är tiderna mer rättvisande, men det är ett ungefärligt mått. Det riktiga beskedet ger bara en 6100. Om vi inte når 25 fps i emulatorn dokumenterar jag mätningen och vad som återstår, som uppdraget tillåter.

---

## 7. Verktyg som behöver installeras

| Verktyg | Varför | Hur |
| --- | --- | --- |
| SDL2 | utvecklingsskal | `brew install sdl2` |
| Emscripten | webbskal | `brew install emscripten` |
| resvg eller cairosvg | SVG till PNG | `brew install resvg` |
| Pillow, numpy | bildverktyg | `python3 -m venv .venv` och `pip install -r tools/requirements.txt` |
| Tiled | rita banor (inte nödvändigt för bygget) | `brew install --cask tiled` |
| Retro68 | PowerPC-korskompilator | bygg från källkod i `~/Retro68-build`. Beroenden: `brew install boost gmp mpfr libmpc bison texinfo` |
| SheepShaver | testa på Mac OS 7.5 | Färdigbyggd app. **Kräver en Old World-ROM och en installationsskiva för System 7.5.x som du själv har eller skaffar.** Jag laddar inte ner ROM-filer. |
| DingusPPC (valfritt) | tidsmätning nära en 6100 | bygg från källkod, kräver ROM för 6100 |

Jag frågar innan jag installerar något.

---

## 8. Öppna frågor (svar behövs innan kod)

**1. Skala: prototypens värld är 900×460, Mac-skärmen 640×480.** Det här beslutet är svårast att ändra senare, eftersom alla hastigheter, sprite-storlekar och banor hänger på det.
- **A (rekommenderas):** kärnan räknar i prototypens enheter (1 enhet = 1 prototyp-pixel). Skalen ritar i skala 640/900 ≈ 0,71. Lasse blir ungefär 60 px hög. Alla värden i uppdraget gäller oförändrade, och känslan blir densamma eftersom man ser lika mycket bana framåt. Vyn blir 900×675 enheter, så himlen måste förlängas uppåt med cirka 215 enheter (bakgrundslagren är 460 höga) eller kameran sänkas.
  - *Ändrat 2026-12-10:* Mac och SDL ritar nu i skala 480/460 ≈ 1,04, så att bilden fyller skärmens höjd. Skyltarna ligger ovanpå bilden. Man ser 613 enheter av banan i bredd, mitt i kärnans vy på 900 enheter, och bubblan räknar med den smalare bilden.
  - *Ändrat 2026-12-10:* Webben visar samma utsnitt, 613 enheter i bredd, i fönstrets fulla höjd. Ett bredare fönster visar mer vid sidorna, men tonat mörkare så att man ser var spelytan slutar. Skyltarna ligger över spelytan, som på Mac.
- **B:** 1 enhet = 1 skärmpixel. Vyn blir 640×480, och man ser 30 % mindre bana framåt. Mosslurven på 300 px avstånd hamnar nära kanten. Figurerna blir stora (Lasse cirka 85 px), vilket ger tyngre sprites att blitta.

**2. Palett: en per region (uppdraget) eller en för hela spelet (PDF:en, för att slippa palettblink mellan banor).** Jag föreslår *en per region*, med en gemensam del för figurer och gränssnitt (avsnitt 3). Bytet görs bakom en svart sagoboksida, så det inte blinkar.

**3. Tangenter: uppdraget och prototypen säger W hoppa, E attack, Enter för Majkens attack. PDF:en säger Control/Tab och Return/numeriska tangentbordet.** Jag följer uppdraget som standard. Problemet med PDF:ens anmärkning är att Enter på en PowerBook bara finns på numeriska tangentbordet, medan Return är en annan tangent. Förslag: Majkens attack är Return *och* Enter. Tangenterna kan ändras i en preferensfil, och en dialog för det kommer senare.

**4. Webbskalet (ändrat 2026-12-09):** webbversionen på Pages ritar nu som prototypen, med dess SVG-figurer, bakgrunder och gränssnitt. Reglerna räknas fortfarande av C-kärnan, kompilerad till WebAssembly, så korsspel med Mac OS 7 fungerar. CI kontrollerar att WebAssembly och den vanliga versionen räknar bit för bit lika. SDL-skalet finns kvar för datorn och visar Mac-versionens 8-bitarsbild. Det ursprungliga förslaget löd:

**4. Webbskalet: eget Emscripten-skal mot canvas och Web Audio, eller samma SDL2-skal kompilerat med Emscriptens SDL2-port.** Jag rekommenderar *SDL2-porten*. Då delar webb och utveckling all kod, och det blir ett skal mindre att underhålla. Nackdelen är en något större wasm-fil (cirka 300 KB).

**5. Vad är "Tjärnen 3-1" i den här omgången?** Designdokumentet beskriver tjärnen som en vattenbana med näckrosblad i takt med Näckens fiol. Uppdraget lägger Näcken utanför. Mitt förslag är prototypens bana med månskensbakgrunden: marken, stockarna, väsen, blommor och smultron. Näckrosblad och vatten tas inte med nu. Stämmer det?

**6. Ljudeffekter:** prototypen har inga ljud. Jag föreslår enkla syntetiserade platshållare (hopp, kast, träff, "Nästan!", blomma), skapade av ett Python-skript som 22 kHz 8-bit. De kan bytas mot riktiga ljud senare. Eller har du egna ljud?

**7. Git och GitHub Pages:** *Besvarad.* Repot är det publika `Thohig/arcadesv`. Pages publiceras med GitHub Actions på https://thohig.github.io/arcadesv/, och just nu finns där en platshållarsida.

**8. Emulator:** *Besvarad, du har ingen emulator.* Förslag:
- **Utveckla mot Infinite Mac** (infinitemac.org). Den kör System 7.5 och Mac OS 8/9 på PowerPC direkt i webbläsaren, med ROM och system inkluderade, och man drar in sina egna filer. Den räcker för att se att bygget startar, men inte för att mäta hastighet.
- **SheepShaver lokalt** kräver en ROM-fil och en systemskiva som du måste ha eller skaffa själv.
- Mac-skalet byggs ändå med Retro68 utan emulator. Testen att det startar, och mätningen av bildfrekvensen, väntar tills vi har en körmiljö.

**9. Mindre saker där jag följer prototypen om du inte säger annat:**
- Glidtacklingen skrämmer bort väsen, och magplasket i luften gör det också vid direkt träff.
- Natten tar 10 minuter från 0 till 100 %. Vad som händer vid 100 % finns inte i prototypen. Förslag: "Gryningen kom …" och banan börjar om.
- Spelare utanför bild svävar tillbaka i en bubbla (PDF:en). Det finns inte i prototypen. Förslag: vänta till nästa omgång.

---

## 9. Nya frågor efter steg 0–5

**10. Mosslurvens gummiband går inte att komma nära.** Prototypen gör så här: när spelarna är inom 160 px springer Mosslurven i 240 px/s, medan Majken bara kommer upp i 215. Därför kommer ingen närmare än cirka 145 px. Det är uppmätt både i kärnan och i en kopia av prototypens kod. "Nästan!" händer bara vid banans slut, eller när fickuret har fryst honom. Kärnan gör likadant som prototypen. Om jakten ska kännas som designdokumentets "alltid nästan" behöver han till exempel springa i högst spelarnas fart nära dem, eller tröttna en stund efter varje skutt. Vilket vill du ha?
*Besvarad 2026-12-10: han tröttnar efter varje skutt.* Efter ett hopp eller ett "Nästan!" springer han i högst 165 px/s i 2,6 sekunder medan spelarna är nära, så de hinner ikapp. Han tappar ett stulet ljud vid "Nästan!" högst var 20:e sekund. Ingen kommer ändå närmare än 70 px.

**11. Nyckeln och kottarna missar väsen på marken på nära håll.** Nyckeln flyger 70 px ovanför fötterna, så den går över vittror och grodor och träffar bara kråkor och väsen högre upp. Kottarna sjunker ner till väsenhöjd först efter cirka 330 px. Kärnan gör likadant som prototypen. Ska det vara så?
*Besvarad 2026-12-10: nej, de ska träffa.* Nyckeln kastas nu 32 px över fötterna och kottarna 28 px, så båda träffar vittror och grodor även på nära håll. Kråkor träffar man som förut genom att hoppa.

**12. Designdokumentet säger emot sig självt:**
- Under "Attacker" står det att ett väsen *inte* tar ett liv, men uppdraget, prototypen och avsnittet om gränssnittet säger att det tar en dalahäst. Kärnan följer uppdraget. *Besvarad 2026-12-10: ett väsen tar en dalahäst.*
- "Tre kast per region" med stålnyckeln finns inte i prototypen eller uppdraget. Kärnan har ingen sådan gräns. *Besvarad 2026-12-10: ingen gräns.*
- Fickurets sista etikett heter "Gryning" i prototypen och "Snart gryning" i dokumentet. Kärnan använder prototypens.
- *Besvarad 2026-12-09: spelet behåller prototypens stil och figurer, se [PLAN_SPELET.md](PLAN_SPELET.md).* Mosslurven har en ny utformning (Bauer-trollet) och stilen är nu "vuxen, målerisk" med små mörka ögon, medan prototypen har den runda figuren med stora vita ögon. Bildflödet i steg 6 utgår från prototypens SVG. Ska det i stället vänta på nya teckningar i den nya stilen?

---

Fortsättningen, resten av spelet efter steg 0–10, finns i [PLAN_SPELET.md](PLAN_SPELET.md).

Om Macen en dag behöver stanna på en äldre kärna medan webben går vidare: se [UTGAVELINJE.md](UTGAVELINJE.md).
