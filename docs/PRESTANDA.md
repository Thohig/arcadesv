# Prestanda på Mac: läge och vad som återstår

Målet är 25 bildrutor per sekund på en PowerPC 601 på 60 MHz, i 640×480 med 256 färger. Spelreglerna körs med 50 steg per sekund oavsett bildfrekvens, så en långsam Mac visar färre bildrutor men spelar samma spel.

Dokumentet beskriver vad en bildruta kostar, vad som har gjorts för att minska kostnaden, vad det borde ge på en 601 och hur det mäts på riktigt. **Ingen mätning på en riktig 601 är gjord ännu.** Infinite Mac kör en emulerad PowerPC i webbläsaren och säger därför inget säkert om farten på en riktig maskin.

## Vad en bildruta kostar

`msnt_bench` (byggs med SDL-skalet, källa `platform/common/bench.c`) spelar en minut av Tjärnen 3-1 med inspelade knapptryck och ritar varannan bildruta, som Mac-versionen vid 25 bilder per sekund. Programmet räknar:
- **byte:** hur mycket som skrivs per bildruta.
- **körningar:** hur många kopieringar eller fyllningar det görs. Varje körning har en fast kostnad på 601:an.
- **rader att kopiera:** hur många rader som måste kopieras till skärmen.

| | Före | Full detalj | Låg detalj |
| --- | ---: | ---: | ---: |
| Byte skrivna per bildruta | 1 394 000 | 916 000 | 816 000 |
| Överritning (gånger skärmen) | 4,5 | 3,0 | 2,7 |
| Körningar per bildruta | 44 700 | 19 000 | 14 400 |
| Rader till skärmen per bildruta | 480 | 341 | 341 |

Siffrorna gäller **Före** steg 10 och efter.

```bash
./build/platform/sdl/msnt_bench
```

```bash
./build/platform/sdl/msnt_bench 3000 low
```

Programmet jämför också varje bildruta med en fullständig omritning och slutar med en kontrollsumma över alla bildrutor. Kontrollsummorna är `77f74880` för full detalj och `693c5b79` för låg (sedan fas A, då nära-fångsten ändrade spelet). Ändras de, så har bilden ändrats.

## Vad som har gjorts

1. **Långa körningar.** Bildformatet (`tools/build_assets.py`) tillåter nu körningar på upp till 65 535 bildpunkter, mot 63 tidigare. Enfärgade partier kortare än 32 bildpunkter ingår i vanliga kopieringar i stället för att bli egna fyllningar. En rad ogenomskinlig bakgrund blir då några få långa kopieringar i stället för tiotals korta.
2. **Dolda rader hoppas över.** Varje bild har uppgiften `solid`: den första raden från vilken bilden täcker hela bredden. Scenen ritar varje bakgrundslager bara ned till den rad där lagren framför, eller marken, täcker hela skärmen.
3. **Himlen högst upp ritas inte om i onödan.** Ovanför bakgrundsbilderna finns 153 rader enfärgad himmel med skyltarna ovanpå.
   - Där fylls bara de rader på nytt som något ritades över i förra bildrutan.
   - Skyltarna ritas bara om när något på dem har ändrats, till exempel en dalahäst, en blomma eller fickurets visare.
   - `scene_t.changed` talar om vilka rader som kan ha ändrats. Mac-versionen kopierar bara de raderna till skärmen. Efter en uppdatering från systemet, till exempel när man kommer tillbaka från ett annat program, kopieras allt.
4. **Snabbare kopiering.** Retro68:s `memcpy` kopierar en byte i taget när källa och mål ligger olika i minnet, och det gör de nästan alltid. `copy_run` i `render8.c` flyttar i stället fyra byte per läsning och skrivning. Den bygger på att PowerPC läser ojusterade 32-bitarsord i hårdvaran.
5. **Låg detalj.** Två sammanslagna bakgrundslager fångas från prototypen och används i stället för fem på långsamma datorer:
   - `far`: himlen och lager 0–1, som rör sig med 0,12 av kamerans fart.
   - `mid`: lager 2–3, som rör sig med 0,35.

   Bilden ser nästan likadan ut, men djupkänslan blir lite grövre.
   - Mac-versionen mäter de första 3 sekunderna av spelet och byter till låg detalj om farten är under 24 bilder per sekund.
   - F2 växlar för hand, både på Mac och i SDL-versionen. Därefter väljer spelet inte längre automatiskt.
   - Med F1 syns "(låg detalj)" i felsökningsraden.

## Uppskattning för en 601 på 60 MHz

Det här är en grov modell, inte en mätning. Den antar:
- att kopiering från bilddata till bildrutan går i ungefär 40 MB/s, eftersom varken källa eller mål ryms i 601:ans cache på 32 kB;
- att varje körning kostar ungefär 1 µs (cirka 60 klockcykler för avkodning, klippning och anrop);
- att kopieringen till skärmminnet också går i ungefär 40 MB/s.

| | Rita | Körningar | Till skärmen | Summa | Bildrutor per sekund |
| --- | ---: | ---: | ---: | ---: | ---: |
| Före | 35 ms | 45 ms | 8 ms | 88 ms | cirka 11 |
| Full detalj | 23 ms | 19 ms | 5 ms | 47 ms | cirka 21 |
| Låg detalj | 20 ms | 14 ms | 5 ms | 39 ms | cirka 25 |

Rita, Körningar och Till skärmen är tid per bildruta.

Enligt modellen klarar en 601 alltså ungefär 25 bilder per sekund med låg detalj, utan marginal. En 603e, 604 eller G3 klarar full detalj med god marginal. Modellen kan lätt vara fel med en faktor två åt något håll, så de riktiga siffrorna måste komma från en mätning.

## Så mäts det på en riktig Mac

- **MSNTBench** (diskavbilden `mac/msnt-bench.dsk` på Pages, länken "fartmätning" på spelsidan) ritar 500 bildrutor med full och med låg detalj och skriver ut tiden per bildruta och tabellen ovan. Ritningen är samma kod som i spelet, men utan kopieringen till skärmen.
- **MSNT timing:** när spelet avslutas med Kommando-Q skrivs filen `MSNT timing` bredvid programmet. Den innehåller:
  - bildfrekvensen;
  - tiden för ritning och för kopiering till skärmen;
  - vilken kopieringsväg som användes, den egna eller CopyBits;
  - vilken detaljnivå spelet valde och farten under de första 3 sekunderna.
- **F1** visar bildfrekvensen medan man spelar.

## Om det inte räcker

Åtgärderna är ordnade efter vad de bör ge i förhållande till arbetet:

1. **`dcbz` på bildrutan.** När 601:an skriver till en rad som inte finns i cachen läser den först in hela raden (32 byte) från minnet, och sedan skrivs den tillbaka. Instruktionen `dcbz` nollställer en cacherad utan att läsa in den. Om bakgrundsraderna ritas i hela cacherader kan ungefär en tredjedel av minnestrafiken försvinna. Det kräver lite assembler eller inbyggda funktioner i GCC, och får bara göras mot bildrutan i vanligt minne, aldrig mot skärmminnet.
2. **Ritningen i assembler.** Avkodning och klippning per körning är troligen den största fasta kostnaden.
3. **Färre bakgrundsrader:** till exempel att låta lager 4 vara ogenomskinligt längre ned, eller att låta marken börja högre upp.
4. **Reservplanen 512×384** (designdokumentet). Den kräver nya bilder i en annan skala men ingen ändring i kärnan.
