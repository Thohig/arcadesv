# Prestanda på Mac: läge och vad som återstår

Målet är 25 bildrutor per sekund på en PowerPC 601 på 60 MHz, i 640×480 med 256 färger. Spelreglerna körs med 50 steg per sekund oavsett bildfrekvens, så en långsam Mac visar färre bildrutor men spelar samma spel.

Macen byggs från grenen `mac-1` ([UTGAVELINJE.md](planer/UTGAVELINJE.md)), så det här gäller den grenen och SDL-skalet. Webbens ritning i 2,5D mäts för sig, se [PLAN_25D.md](planer/PLAN_25D.md).

Dokumentet beskriver vad en bildruta kostar, vad som har gjorts för att minska kostnaden, vad det borde ge på en 601 och hur det mäts på riktigt. **Ingen mätning på en riktig 601 är gjord ännu.** Infinite Mac kör en emulerad PowerPC i webbläsaren och säger därför inget säkert om farten på en riktig maskin.

## Vad en bildruta kostar

`msnt_bench` (byggs med SDL-skalet, källa `platform/common/bench.c`) spelar en minut av Tjärnen 3-1 med inspelade knapptryck och ritar varannan bildruta, som Mac-versionen vid 25 bilder per sekund. Programmet räknar:
- **byte:** hur mycket som skrivs per bildruta.
- **körningar:** hur många kopieringar eller fyllningar det görs. Varje körning har en fast kostnad på 601:an.
- **rader att kopiera:** hur många rader som måste kopieras till skärmen.

| | Full detalj | Låg detalj |
| --- | ---: | ---: |
| Byte skrivna per bildruta | 757 000 | 505 000 |
| Överritning (gånger skärmen) | 2,5 | 1,6 |
| Körningar per bildruta | 11 900 | 7 800 |
| Rader till skärmen per bildruta | 480 | 480 |

Sedan 2026-12-10 fyller bilden skärmens höjd, med skyltarna ovanpå (se nedan). Hela skärmen kopieras därför varje bildruta, men det skrivs mindre.

```bash
./build/platform/sdl/msnt_bench
```

```bash
./build/platform/sdl/msnt_bench 3000 low
```

Med `ride` mäts färdbanan Bäcken 3-2 i stället, där båda styr från sida till sida och hoppar ibland:

```bash
./build/platform/sdl/msnt_bench 3000 full ride
```

Med `cart` mäts gruvvagnen Berget 5-4: samma perspektiv, men en mörk gång med räls i stället för bäcken och stränderna.

Programmet jämför också varje bildruta med en fullständig omritning och slutar med en kontrollsumma över alla bildrutor. Med 1000 steg är kontrollsummorna:

| Bana | Full detalj | Låg detalj |
| --- | --- | --- |
| Tjärnen 3-1 | `6e795bd6` | `ce1cdba3` |
| Bäcken 3-2 | `903c5a06` | `20415329` |
| Gruvvagnen 5-4 | `96720189` | `96720189` |

De ändrades senast med sagoboksidornas bilder och festens midsommarstång (2026-12-11): de nya bilderna ändrade både den gemensamma paletten och varje regions egen. Regionernas egna block växte då med 50–150 kB var (region 1 är nu 1,28 MB), och det är inte provat på en riktig Mac om de ryms. Före det ändrades de med finalen: gåvorna och Mosslurvens nya bilder (sorgsen, räcker fram speldosan, dansar) ändrade den gemensamma paletten. Marans drömbana ändrade dem inte. Före det ändrades de med de fem bonusbanorna: deras bilder ändrade den gemensamma paletten. Ritten på bäckahästen 4-2 ändrade dem inte: de uppmätta banorna ligger före Myren i listan. De ändrades senast med Glidflykten 2-2 (2026-12-11): banorna efter den flyttade ett steg, så bilderna fångades om. Före det ändrades de med Skottkärran 1-2: banorna efter den flyttade ett steg i listan, och bilderna för varje bana samlas efter plats, så alla bilder fångades om. Fartmätningen väljer nu banorna efter deras fasta id. Före det ändrades de med Mot soluppgången 6-3: högarna runt Mosslurvens bo och hans bild när han sitter är nya delade bilder. Före det ändrades de med Gryningsjakten 6-2: kullens hyllor med stulna saker och sakerna som rasar är nya delade bilder. Före det ändrades de med Kullen 6-1: ställningarna, stolgrinden och högen av saker är nya delade bilder, så den delade paletten blev en annan. Krypandet ändrade dem på samma sätt strax innan. Innan dess ändrades de med Bergtrollet 5-2, eftersom skylten med de stulna ljuden fick en plats till för näverluren. Gruvvagnen ritar ingen himmel, så de båda nivåerna blir likadana. Ändras de, så har bilden ändrats.

I SDL-versionen tar gruvvagnen 70 µs per bildruta, mot 108 för Bäcken och 338 för Tjärnen. Gången ritas mest med enfärgade ytor och linjer, så den är billigare än bäcken. Den är inte mätt på en riktig Mac.

## Vad som har gjorts

1. **Långa körningar.** Bildformatet (`tools/bilder/build_assets.py`) tillåter nu körningar på upp till 65 535 bildpunkter, mot 63 tidigare. Enfärgade partier kortare än 32 bildpunkter ingår i vanliga kopieringar i stället för att bli egna fyllningar. En rad ogenomskinlig bakgrund blir då några få långa kopieringar i stället för tiotals korta.
2. **Dolda rader hoppas över.** Varje bild har uppgiften `solid`: den första raden från vilken bilden täcker hela bredden. Scenen ritar varje bakgrundslager bara ned till den rad där lagren framför, eller marken, täcker hela skärmen.
3. **Himlen högst upp ritas inte om i onödan.** Så var det när bilden täckte 330 av 480 rader och en enfärgad himmel med skyltarna låg ovanför. Sedan bilden fyller hela höjden finns ingen sådan himmel, och skyltarna ritas varje bildruta.
   - Där fylls bara de rader på nytt som något ritades över i förra bildrutan.
   - Skyltarna ritas bara om när något på dem har ändrats, till exempel en dalahäst, en blomma eller fickurets visare.
   - `scene_t.changed` talar om vilka rader som kan ha ändrats. Mac-versionen kopierar bara de raderna till skärmen. Efter en uppdatering från systemet, till exempel när man kommer tillbaka från ett annat program, kopieras allt.
4. **Snabbare kopiering.** Retro68:s `memcpy` kopierar en byte i taget när källa och mål ligger olika i minnet, och det gör de nästan alltid. `copy_run` i `render8.c` flyttar i stället fyra byte per läsning och skrivning. Den bygger på att PowerPC läser ojusterade 32-bitarsord i hårdvaran.
5. **Låg detalj.** På långsamma datorer ritas ett sammanslaget bakgrundslager i stället för himlen och fyra lager: `far`, himlen och lager 0–3, som rör sig med 0,2 av kamerans fart. Lager 4 ritas som vanligt.

   Bilden ser nästan likadan ut, men djupkänslan blir lite grövre.
   - Mac-versionen mäter de första 3 sekunderna av spelet och byter till låg detalj om farten är under 24 bilder per sekund.
   - F2 växlar för hand, både på Mac och i SDL-versionen. Därefter väljer spelet inte längre automatiskt.
   - Med F1 syns "(låg detalj)" i felsökningsraden.

6. **Klippta körningar.** Marken är en bild som är 5 636 bildpunkter bred. Avkodaren gick förut igenom varje bildpunkt i en körning som bara delvis syntes, och marken har körningar över hela bredden. Nu kopieras bara den synliga delen. Bilden blir likadan, men ritningen i SDL-versionen gick från 2 160 till 415 µs per bildruta. Statistiken räknade också de klippta byten, så siffrorna före den 10 december är för höga.

7. **Grottorna (2026-12-12).** Grottans mörka insida ritas med `s8_dither_soft`: rundade övre hörn och ett glesare mönster ytterst, i stället för en rak rektangel. Takets ändar sluttar ner som två trianglar i takets egen färg. Det är några jämförelser till per bildpunkt i grottan. Kostnaden är inte mätt på en riktig Mac, men `MSNTBench` visar den om den märks.

## Uppskattning för en 601 på 60 MHz

Det här är en grov modell, inte en mätning. Den antar:
- att kopiering från bilddata till bildrutan går i ungefär 40 MB/s, eftersom varken källa eller mål ryms i 601:ans cache på 32 kB;
- att varje körning kostar ungefär 1 µs (cirka 60 klockcykler för avkodning, klippning och anrop);
- att kopieringen till skärmminnet också går i ungefär 40 MB/s.

| | Rita | Körningar | Till skärmen | Summa | Bildrutor per sekund |
| --- | ---: | ---: | ---: | ---: | ---: |
| Full detalj | 19 ms | 12 ms | 8 ms | 39 ms | cirka 26 |
| Låg detalj | 13 ms | 8 ms | 8 ms | 29 ms | cirka 34 |

Rita, Körningar och Till skärmen är tid per bildruta.

**Färdbanan** (mätt 2026-12-11, innan gruvvagnen och fler färdbanor bygger på samma perspektiv, se [PLAN_BANOR.md](planer/PLAN_BANOR.md)). Bäcken 3-2 ritas med figurer framför bakgrunden. Per bildruta i 1000 steg:

| | Byte | Körningar | Uppskattat på en 601 | Bildrutor per sekund |
| --- | ---: | ---: | ---: | ---: |
| Tjärnen 3-1, full detalj | 713 000 | 13 000 | 39 ms | cirka 26 |
| Bäcken 3-2, full detalj | 735 000 | 6 200 | 32 ms | cirka 31 |
| Tjärnen 3-1, låg detalj | 448 000 | 8 000 | 27 ms | cirka 37 |
| Bäcken 3-2, låg detalj | 588 000 | 5 100 | 28 ms | cirka 35 |

Enligt modellen kostar färdbanan alltså inte mer än en plattformsbana, och perspektivet kan användas för gruvvagnen. Den låga detaljen sparar däremot mycket mindre i färdbanan: bäcken och stränderna ritas lika med båda nivåerna. Hela skärmen ändras i varje bildruta, så alla 480 rader kopieras. Siffrorna är en modell; MSNTBench mäter nu båda banorna på riktiga Macar.

Enligt modellen klarar en 601 alltså ungefär 25 bilder per sekund med full detalj och har marginal med låg detalj. En 603e, 604 eller G3 klarar full detalj med god marginal. Modellen kan lätt vara fel med en faktor två åt något håll, så de riktiga siffrorna måste komma från en mätning.

## Så mäts det på en riktig Mac

- **MSNTBench** (diskavbilden `mac/msnt-bench.dsk` på Pages, länken "fartmätning" på spelsidan) ritar 500 bildrutor vardera av Tjärnen 3-1, färdbanan Bäcken 3-2 och gruvvagnen Berget 5-4, med full och med låg detalj, och skriver ut tiden per bildruta och tabellen ovan. Ritningen är samma kod som i spelet, men utan kopieringen till skärmen.
- **MSNT timing:** när spelet avslutas med Kommando-Q skrivs filen `MSNT timing` bredvid programmet. Den innehåller:
  - bildfrekvensen;
  - tiden för ritning och för kopiering till skärmen;
  - vilken kopieringsväg som användes, den egna eller CopyBits;
  - vilken detaljnivå spelet valde och farten under de första 3 sekunderna;
  - minnet (2026-12-12): partitionens storlek, hur mycket som var ledigt innan regionernas bilder lästes och som minst under spelet, det största block som gick att få då och på vilken bana;
  - hur mycket bilder som hölls som mest och hur många delar av regionernas bilder som inte gick att läsa. Är det fler än noll räckte inte minnet. Se "Minne på Mac" i [PLAN_SPELET.md](planer/PLAN_SPELET.md).
- **F1** visar bildfrekvensen medan man spelar.

## Om det inte räcker

Åtgärderna är ordnade efter vad de bör ge i förhållande till arbetet:

1. **`dcbz` på bildrutan.** När 601:an skriver till en rad som inte finns i cachen läser den först in hela raden (32 byte) från minnet, och sedan skrivs den tillbaka. Instruktionen `dcbz` nollställer en cacherad utan att läsa in den. Om bakgrundsraderna ritas i hela cacherader kan ungefär en tredjedel av minnestrafiken försvinna. Det kräver lite assembler eller inbyggda funktioner i GCC, och får bara göras mot bildrutan i vanligt minne, aldrig mot skärmminnet.
2. **Ritningen i assembler.** Avkodning och klippning per körning är troligen den största fasta kostnaden.
3. **Färre bakgrundsrader:** till exempel att låta lager 4 vara ogenomskinligt längre ned, eller att låta marken börja högre upp.
4. **Reservplanen 512×384** (designdokumentet). Den kräver nya bilder i en annan skala men ingen ändring i kärnan.
