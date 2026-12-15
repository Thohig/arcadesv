# Macens egen utgåvelinje

Status: **byggd 2026-12-15**, tidigare än planen sa: inte för att en regel inte längre ryms på en 601, utan för att webben på `main` blev 2,5D ([PLAN_25D.md](PLAN_25D.md)) och SVG-ritningen skulle finnas kvar för korsspelet med Macen. `mac-1` skapades från e32d3ab, där kärnan är densamma som på `main`. Skriven 2026-12-12.

Planen beskriver hur webben kan fortsätta växa medan Macen stannar på en fast version av kärnan, utan att repot delas och utan att korsspelet mellan webb och Mac försvinner.

## Regeln som gäller redan nu

Spelet har två lager, och de får växa olika fort:

| Lager | Vad det är | Får webben gå före Macen? |
| --- | --- | --- |
| **Kärnan** (`core/`) | Regler, fysik, datorspelare, slump och banor | **Nej.** Allt här måste gå på en 601 och räkna exakt lika på alla plattformar, annars kan webben och Macen inte spela ihop. |
| **Presentationen** (`platform/web/`, `platform/mac/`, `platform/sdl/`) | Ritning, effekter, ljud och menyer | **Ja.** Webben kan få fler lager, ljus, partiklar eller WebGL, och Macen visar en enklare bild av samma spel. Julen fungerar redan så (se [PLAN_JUL.md](../JUL.md)). |

En kärnändring provas mot `msnt_bench` och PowerPC-jobbet i CI, och mot uppskattningen i [PRESTANDA.md](../PRESTANDA.md). Webbskalet kan också byta språk eller teknik utan att korsspelet påverkas, så länge det kör samma kärna som WebAssembly. Att skriva om själva kärnan i ett annat språk ger däremot två kärnor att hålla lika för all framtid, eftersom Macen stannar på C (Retro68 är GCC).

## När linjen behövs

Den dag en ändring av spelreglerna inte går att göra billig nog för en 601: fler figurer eller väsen än Macen hinner med, tyngre fysik eller banor som inte ryms i Macens minne. Grafik och ljud är aldrig skäl nog, för de kan skilja sig utan att kärnan ändras.

## Det som redan finns

- **Kärnans fingeravtryck.** `net_fingerprint()` (`platform/net/lockstep.c`) kör ett kort självtest av kärnan. Två spel med olika fingeravtryck spelar inte med varandra (`NET_MISMATCH`), och reläet visar bara lika byggen för varandra i listan (`build=`, se början av `tools/relay/relay.mjs`).
- **Macens uppdateringar.** Pages-bygget skriver `mac/version.txt` (bygge, storlek, CRC-32, fil). Reläet hämtar den var halvtimme och ger nyare versioner till Macar som frågar. Det bryr sig inte om vilken gren filen byggdes från.
- **Ett relä för alla.** Reläet är bakåtkompatibelt, och `tools/relay/relay_test.mjs` provar de gamla anslutningarna mot det nya reläet.

## Så går det till

1. **Gren vid brytpunkten.** Grenen `mac-1` skapas från den sista commit på `main` vars kärna fungerar på Macen. `main` får sedan ändra kärnan fritt.
2. **Två byggen i samma Pages-flöde.** Pages visar bara ett paket åt gången, så `.github/workflows/pages.yml` checkar ut båda grenarna och lägger ihop dem:
   - `main` blir webbversionen i roten, som idag.
   - `mac-1` blir `mac/`: diskavbilden, BinHex-filen, `version.txt`, självtestet och fartmätningen.
   - `mac-1` blir också **den klassiska webbversionen**, under `klassisk/`, med samma kärna och samma fingeravtryck som Macen.
3. **Korsspel genom den klassiska webben.** Den som vill spela med en Mac gör det från `klassisk/`. Den nya webben spelar med andra på den nya webben och med datorn.
   - Guiden **Spela på en gammal Mac** (`platform/web/mac.html`) och titelmenyn länkar till `klassisk/`.
   - När fingeravtrycken skiljer sig och den andra är en Mac ska spelet säga det, till exempel "Medspelaren spelar på en Mac. Öppna den klassiska versionen för att spela med en Mac." i stället för `STR_MENU_NET_OTHER` ("Ladda om sidan på båda datorerna"), som då inte hjälper.
4. **Byggnumret följer grenen.** Idag är Macens bygge `github.run_number`. Byggs Macen från `mac-1` i varje körning ökar numret även när inget har ändrats, och då erbjuder reläet Macarna en "ny" version hela tiden. Numret ska därför räknas ur `mac-1` själv, till exempel antalet commits på grenen (`git rev-list --count mac-1`) plus ett fast tillägg så att det blir större än de byggen som redan finns ute.
5. **Rättelser förs över för hand.** Allt görs först på `main`. Det som också gäller Macen förs över till `mac-1` med `git cherry-pick`:
   - **Ja:** krascher, nätfel, fel i Mac-skalet och reläets protokoll, texter som är fel.
   - **Nej:** nya banor, nya regler och nya bilder eller effekter.
   - Ändras kärnan på `mac-1` får både Macen och den klassiska webben det nya fingeravtrycket samtidigt, eftersom båda byggs från samma gren.
6. **Bildfångsten låses.** Macens bilder fångas från `capture.html` på `mac-1`, så att nya och tyngre webbilder aldrig når Macen av misstag.
7. **Senare linjer.** Ska Macen få nyheter kan en `mac-2` skapas från en nyare punkt på `main`, om den kärnan fortfarande ryms på en 601. Det blir en medveten utgåva, och `klassisk/` och `mac/` byggs då från `mac-2` i stället.

## SDL-skalet (beslut 2026-12-15)

SDL-skalet (`platform/sdl/`) fryses inte. Det är ett verktyg och inte en version som någon spelar, så en frysning skulle inte skydda någon. Det följer `main`:

- **Det används för** att prova kärnan, köra tester, prova nätspel över TCP och bygga trailrar, filmer och `msnt_bench`. Ljud och musik följer med när de ändras på `main`.
- **Det visar inte längre Macen.** Förut var det till för att se Macens 8-bitarsbild utan att starta en Mac. När kärnan på `main` ändras glider SDL:s bild ifrån Macens. Det som ska se ut som Macen byggs från `mac-1`: Macens film (`msnt_film_mac`) och fångsten av Macens bilder (steg 6).
- **Ingen tid på dess bild.** Det nya syns på webben i 2,5D. Saknar `render8` något nytt får det se enkelt ut i SDL. Det behövs inga nya bilder för SDL:s skull.
- **Om det blir en börda** när kärnan och webben ändras mycket kan skalet krympas till ett program utan fönster, för tester, ljud och verktyg.

## Reläet

Reläet är gemensamt och följer `main`. Varje ny funktion där måste fortsätta fungera för Mac-raden och för den klassiska webben. `relay_test.mjs` ska därför också köra anslutningar som de ser ut på `mac-1`.

## Vad det kostar

- CI bygger kärnan, Macen och webben två gånger, så en körning tar ungefär dubbelt så lång tid.
- Rättelser måste föras över för hand. Det är lätt att glömma, så varje commit som rättar något som också finns på `mac-1` bör säga om den har förts över.
- Spelare måste hitta rätt webbversion för att spela med en Mac. Meddelandet i steg 3 och länkarna i guiden är det som gör det begripligt.
- Testerna i CI (`core_selftest`, PowerPC under QEMU och WebAssembly mot den vanliga kärnan) måste köras för båda grenarna, med var sin uppsättning kontrollsummor.

## Att göra när det är dags

- [x] Skapa `mac-1` från rätt commit (e32d3ab). Att skydda grenen på GitHub görs av användaren.
- [x] Bygg `mac-1` i Pages-flödet: `mac/` och `klassisk/` (med Macens filer också i `klassisk/mac/`, dit den klassiska sidans egna länkar går), med testerna (`test`, `powerpc`) för båda grenarna och WebAssembly-provet för den klassiska webben. En push till `mac-1` startar inget eget bygge: kör flödet på `main` (`workflow_dispatch`) efteråt.
- [x] Räkna Macens byggnummer ur grenen: 1000 + antalet commits på `mac-1` (jobbet `mac-build`), över körningarnas nummer före frysningen (högst 171). Macarna erbjuds därför en ny version en gång, med samma innehåll.
- [x] Länka `klassisk/` från guiden och titelmenyn, och meddelandet när den andra är en Mac (`NET_3D_ONLY_WEB` på `main`).
- [ ] Låt `relay_test.mjs` köra anslutningarna som de ser ut på `mac-1`. Behövs först när reläets protokoll ändras på `main`: i dag är anslutningarna desamma på båda grenarna.
- [x] Uppdatera README och [NATVERK.md](../NATVERK.md) med var korsspelet med Macen finns.
