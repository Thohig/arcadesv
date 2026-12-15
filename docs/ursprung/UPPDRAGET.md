# Uppdrag: Midsommarnattens tjuv – teknisk grund och första spelbara bana

Du ska bygga grunden till ett 2D-plattformsspel för **Mac OS 7 på PowerPC** som också ska gå att köra i webbläsaren. Spelet är redan designat. I mappen `docs/` finns designdokumentet (`Arcade Sverige - spelideer for Mac OS 7 PPC.pdf`) och en spelbar webbprototyp (`Midsommarnattens tjuv - prototyp.html`). Prototypen är facit för hur spelet ska kännas: rörelser, hastigheter, attacker, väsen, Mosslurvens jakt, blommor, dalahästar och gränssnitt. Läs båda innan du börjar.

Arbeta i små steg. Börja med att skriva en plan i `docs/planer/PLAN.md` och visa den för mig innan du skriver kod. Fråga mig innan du tar beslut som är svåra att ändra senare, till exempel filformat, mappstruktur eller verktygskedja.

## Spelet i korthet

- **Story:** på midsommaraftonskvällen stjäl Mosslurven, ett ensamt troll, farmors speldosa. Pappa Lasse och dottern Majken jagar honom genom nordisk folktro och måste hinna före gryningen. Spelarna kommer hela tiden nästan fram men lyckas aldrig fånga honom förrän i finalen.
- **Två spelare på samma tangentbord**, i samarbete på delad skärm.
- **Stil:** tecknad tusch och lavering för figurer och föremål, förrenderade parallaxbakgrunder med silhuettgranar, gränssnitt i svensk allmogestil.
- **Första bana att bygga:** Tjärnen 3-1, med månskensbakgrunden från prototypen.

## Krav på målplattformarna

**Mac OS 7**
- System 7.5 eller senare, PowerPC-native (CFM). Målmaskin: Power Macintosh 6100 med PowerPC 601 på 60 MHz och 8–16 MB RAM.
- 640×480 i 256 färger, med en palett per region via Palette Manager.
- Mål: minst 25 bildrutor per sekund på en 601.
- Bygg med **Retro68** (korskompilator för PowerPC), så att allt kan byggas från en modern dator. Testa i SheepShaver eller QEMU och sedan på riktig hårdvara.
- Rita till ett offscreen-GWorld med en egen blitter för sprites med 1-bitarsmask, rita bara om ändrade rektanglar och kopiera till skärmen med CopyBits.
- Ljud via Sound Manager med `snd `-resurser i 22 kHz 8-bit.
- Tangentbord via `GetKeys` varje bildruta, aldrig via keyDown-händelser.

**Webb**
- Samma spelkärna kompilerad med Emscripten till WebAssembly, ritad på en canvas i 640×480.
- Ska fungera som statisk sida på GitHub Pages.

## Arkitektur

```
core/         Spelkärna i portabel C (C99), ingen plattformskod
  fixed.h       16.16 fixpunkt, ingen float någonstans i kärnan
  rng.h         Deterministisk slumpgenerator med frö
  input.h       Abstrakt indata per spelare: vänster, höger, hopp, ner, attack
  physics.c     Gravitation, acceleration, hopp, landning, plattformar (bara ovansidan)
  actors.c      Pappa Lasse, Majken, Mosslurven, små väsen, projektiler
  game.c        Bana, kamera, regler, poäng, natten, blommor, dalahästar
  level.c       Laddar banor från binärt format
platform/
  macos7/     Toolbox, GWorld, blitter, Sound Manager, GetKeys, resurser
  web/        Emscripten, canvas, Web Audio, tangentbord
  sdl/        Valfritt: SDL2-skal för snabb utveckling på en modern dator
tools/        Python-verktyg för grafik och banor
assets/       Källfiler: SVG, PNG, banor i Tiled-format
tests/        Tester av kärnan som körs utan grafik
docs/
```

- **Kärnan ska vara deterministisk:** samma indata ger alltid samma resultat på alla plattformar. Det krävs för nätverksspel senare.
- **Fast tidssteg:** till exempel 50 steg per sekund i kärnan, oberoende av hur snabbt plattformen ritar.
- **Plattformsskalen** sköter bara fönster, ritning, ljud och indata. All spellogik ligger i `core/`.
- Kod, filnamn och kommentarer på engelska. Alla texter i spelet på svenska, samlade i en strängfil så att en engelsk version går att lägga till.

## Spelregler att bygga (värden från prototypen)

**Rörelse**

| Figur | Gå | Spring | Hopp |
| --- | --- | --- | --- |
| Pappa Lasse | 95 px/s | 185 px/s | 330 |
| Majken | 110 px/s | 215 px/s | 370 |
| Mosslurven | 100 px/s | 240 px/s | 330 |

- Gravitation 980 px/s².
- Gå blir spring om riktningen hålls i 0,55 sekunder.
- Mjuk acceleration: 520 px/s² på marken och 300 i luften.
- Plattformar är timmerstockar som bara bär ovanifrån.

**Kontroller**

| | Pappa Lasse | Majken |
| --- | --- | --- |
| Gå | A / D | ← / → |
| Hoppa | W | ↑ |
| Ner | S | ↓ |
| Attack | E | Enter |

Tangenterna ska kunna ändras, och undvik Shift och Command som speltangenter.

**Attacker** (skrämmer bort väsen, dödar inte)
- **Lasse, stålnyckelkast:** nyckeln flyger som en bumerang och vänder efter 0,42 sekunder. Bara en i luften åt gången.
- **Lasse, magplask:** ner i luften. Snabb landning som ger en stöt som får väsen inom 150 px att ramla.
- **Lasse, farfars fickur:** ner + attack på marken. Allt utom spelarna står still i 3 sekunder, men natten går 8 procent närmare gryningen.
- **Majken, slangbella:** kottar, högst tre i luften.
- **Majken, glidtackling:** ner när hon springer.
- **Majken, maskrosblås:** ner + attack på marken. Fröna söver väsen i 3,5 sekunder.

**Små väsen**
- **Vittror** patrullerar mark och stockar.
- **Grodor** hoppar.
- **Kråkor** flyger i vågor.
- Träffas de skräms de bort och tappar ibland en blomma.
- Rör en spelare vid ett väsen förlorar spelaren en dalahäst och knuffas bakåt.

**Mosslurven:** kan aldrig skadas. Han håller sig strax framför spelarna med ett gummiband:
- Kommer spelarna inom 70 px skuttar han undan, det står "Nästan!" och han tappar ett stulet ljud.
- Kommer de efter mer än 300 px stannar han och väntar.
- Träffas han av stål eller en kotte blir han skrämd och tappar ett ljud.

**Liv och föremål**
- Tre dalahästar per spelare.
- Smultron ger tillbaka en dalahäst.
- När hästarna tar slut dyker figuren upp bredvid den andra spelaren och tappar en blomma.
- **Sju sorters blommor:** prästkrage, rödklöver, blåklocka, midsommarblomster, humleblomster, kråkvicker och käringtand. När alla sju är plockade får båda alla dalahästar tillbaka.
- **Stulna ljud** räknas.
- **Natten** går från 0 till 100 procent och visas med farfars fickur.

**Gränssnitt:** tre smala allmogeskyltar ovanpå spelet, ungefär 45 pixlar höga:
- vänster: Lasse med dalahästar och nyckel
- mitten: blommor, fickur och stulna ljud
- höger: Majken med dalahästar och slangbella

Ingen egen rad för gränssnittet.

## Grafik och bildflöde

- Ta fram figurerna, väsen, blommorna, dalahästen och gränssnittets delar ur prototypens SVG-kod och spara dem som SVG-källfiler i `assets/`.
- Skriv `tools/bilder/build_assets.py` som:
  1. rasteriserar SVG till PNG i rätt storlek
  2. kvantiserar till regionens 256-färgspalett, med plats reserverad för tuschfärgen
  3. skapar 1-bitarsmasker
  4. packar allt till PICT eller ett eget spriteformat som resurser för Mac och som PNG-ark för webben
- Animationer som spriteark: gå 8 rutor, spring 6, hopp 3, attack 3, plus egna rutor för glidtackling, magplask och skrämd.
- Rendera prototypens skelettfigurer till rutor i stället för att animera med rotation på Mac.
- Bakgrunden **Månsken vid tjärnen** byggs som 5 lager i prototypen men får bli 2–3 lager på Mac om prestandan kräver det.
- Banor ritas i Tiled och konverteras till ett kompakt binärt format med `tools/banor/build_level.py`.

## Leveranser i den här omgången

1. **Plan:** `docs/planer/PLAN.md` med steg, filstruktur och öppna frågor. Vänta på mitt godkännande.
2. **Kärnan och tester:** `core/` med fixpunkt, fysik, figurer och regler enligt ovan, plus tester i `tests/` som kör kärnan utan grafik. Testa till exempel hopphöjder, att gå blir spring, bumerangens retur, att Mosslurven aldrig kan fångas och att samma indata ger samma tillstånd.
3. **Utvecklingsskal:** SDL2 eller webb, så att Tjärnen 3-1 är spelbar på en modern dator med två spelare.
4. **Bildflöde:** `tools/` som bygger figurer, bakgrund och gränssnitt från `assets/`.
5. **Mac OS 7-skal:** Retro68-bygge som startar på System 7.5 i en emulator, visar banan och låter pappa Lasse gå, springa och hoppa.
6. **Webbskal:** Emscripten-bygge och ett GitHub Actions-flöde som publicerar på GitHub Pages.
7. **Dokumentation:** `README.md` med hur man bygger för Mac, webb och utvecklingsskalet.

## Klart när

- Alla tester i `tests/` passerar.
- Tjärnen 3-1 går att spela med två spelare i utvecklingsskalet och känns som prototypen.
- Mac-bygget startar i en emulator och pappa Lasse rör sig i minst 25 bildrutor per sekund vid emulerad 601-hastighet, eller så dokumenterar du vad som saknas för att nå dit.
- Webbversionen går att öppna från GitHub Pages.

## Utanför den här omgången

Nätverksspel (AppleTalk och korsspel med webben), de övriga regionerna, Näcken som boss, musik med stulna ljud, sagoboksidor och Mosslurvens finalscen. Designa koden så att de går att lägga till, men bygg dem inte nu.
