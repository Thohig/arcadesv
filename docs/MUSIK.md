# Musiken

Musiken räknas fram av `platform/common/music.c`, en liten tracker med sex kanaler. Den blandas till 8 bitar mono i 11 kHz, Mac-ljudets eget format, och samma kod ger samma byte på Mac, på webben och i SDL. Ett test kontrollerar det, även på PowerPC.

## Låten

Familjens midsommarvisa från speldosan är en egen melodi i folkviseton, i D-dur och 3/4-takt. Den har 32 takter i formen A1 A2 B A2 och tar knappt en minut innan den börjar om.

| Kanal | Instrument | Hörs |
| --- | --- | --- |
| 1 | Speldosan, melodin | alltid |
| 2 | Speldosan, låga tänder: bas och ackord | alltid |
| 3 | Klockan: ackordets grundton varannan takt | efter jakten 1-3 (Mosslurvens små klockor) |
| 4 | Visselpipan: löpningar i A-delarna, melodin en oktav upp i B | efter lyktgubbarnas ringdans 4-3 |
| 5 | Koskällan på första och tredje slaget | efter mötet med skogsrået 2-3 |
| 6 | Näckens fiol: ett stråkdrag på varje slag, ackordets grundton och sedan två av dess toner | i Tjärnens banor (region 3) där Näcken spelar, och i alla banor efter mötet med Näcken 3-3 |
| 7 | Näverluren: ett långt rop i början av varje fras | efter mötet med bergtrollet 5-2 |
| 8 | Stämmorna: en nynnad stämma under melodin, två toner i takten ur ackordet | en ton till för varje stämma man har vunnit i bonusbanorna och drömmen |

Musiken växer med mötena, inte med antalet ljud man hittat (beslut 2026-12-11): varje bana har fältet `gives` i `assets/levels/levels.c`, och `campaign_instruments` slår ihop det som alla banor före den nuvarande gav. Näverluren efter bergtrollet och speldosans melodi i finalen kommer senare. En kanal som slås på tonas in under ungefär en sekund. Instrumenten är syntetiserade med heltal när spelet startar, så de kostar inget utrymme på disk.

Några ställen spelar musiken på sitt eget sätt (`music_track`):

- **Kullen 6-1:** allt är tyst utom speldosan. Varje ljudställe som spelas slår på sitt instrument för resten av banan.
- **Toppen 6-3:** när Mosslurven sätter sig spelar bara speldosan, och så fortsätter det medan han är sorgsen.
- **Finalen:** när notbladet ges spelas visan på alla instrument, ända tills banan är klar.
- **Marans dröm:** bara speldosan, och raderna spelas bakifrån, så att visan går baklänges (`music_t.reverse`). När drömmen börjar och slutar hoppar låten från där den är.

**Stämmorna** (`progress_t.voices`, 2026-12-11): den nynnade stämman har 64 toner. Varje vunnen stämma slår på en ton till, i en ordning som sprider de första över hela låten (tonerna tas 37 i taget, `voice_rank` i `music.c`). En ton som inte är vunnen är en paus. Med 64 stämmor eller fler hörs hela stämman. Den tystnar i drömmen och medan bara speldosan spelar på toppen.

Med alla kanaler på, och alla stämmor, klipps 0,26 % av samplingarna. Utan luren och stämmorna är det 0,03 %.

## Att ändra låten

Noterna står överst i `music.c`, en textsträng per kanal och en åttondel per ord:

```
a4 . d5 . f#5 . | a5 . . . f#5 g5 |
```

- `a4`, `f#5`: en ton. Bara korsförtecken används, och oktaven räknas som i MIDI, där a4 är 440 Hz.
- `.`: tonen fortsätter.
- `-`: tonen slutar. Visselpipan håller sin ton tills den får ett streck.
- `x`: instrumentets egen ton, för koskällan.
- `|`: markerar takter och läses inte.

En takt har sex ord. Alla kanaler måste vara lika långa. Efter en ändring:

```
cmake --build build && ./build/msnt_music_wav musik.wav   # lyssna
./build/core_tests                                          # skriver den nya kontrollsumman
```

Testet "the music sounds the same everywhere" skriver ut låtens nya kontrollsumma. Den läggs in i `tests/test_music.c`.

## Takten och kärnan

En rad är `MUSIC_STEPS_PER_ROW` = 15 spelsteg (0,3 s, alltså 100 slag i minuten), och står i `core/tuning.h`. Ett slag är två rader och en takt sex. På en bana är musikens rad banans steg delat med 15, så det som spelas följer kärnan.

Näckrosbladen i Tjärnen rör sig i takt utan att kärnan hör ljudet: varje blad går under en gång per takt, på sitt eget slag, samtidigt som fiolen tar ett drag. Det sjunker på 6 steg, ligger under i 8 och flyter upp på 6. Strax innan darrar det. Bladen i en sjö går under två slag efter varandra, så att den som hoppar från blad till blad landar när nästa blad har kommit upp igen. Ett slag efter varandra hinner ingen: ett hopp tar längre tid än ett slag.

- Skalen anropar `music_track` varje bildruta med hur långt fram ljudet ligger: det som redan är köat, och tiden sedan det senaste steget.
- En liten skillnad jämnas ut genom att låtens klocka flyttas en sampling i taget, så att en rad kommer en sampling tidigare eller senare. Tonerna själva ändras inte, så det hörs inte.
- En stor skillnad, till exempel när en bana börjar eller börjar om, gör att låten hoppar dit, med alla toner som fortfarande ska klinga.
- På sagoboksidor och i menyer spelar musiken vidare av sig själv. I pausmenyn står den still.

## Skalen

- **Mac:** en egen ljudkanal med `SndPlayDoubleBuffer`. Avbrottsrutinen kopierar bara från en ring som huvudloopen fyller cirka 0,18 s framåt.
- **Webben:** WebAssembly räknar fram 1 024 samplingar åt gången, och sidan köar dem i Web Audio cirka 0,25 s framåt.
- **SDL:** musik och effekter blandas och köas med `SDL_QueueAudio`. SDL-versionen har därmed också ljud.

"Ljud" i menyerna slår av och på både musik och effekter.

## Inställningen "Musik: ibland"

*Ändrat 2026-12-12.* Med "ibland" spelar musiken de första 15 sekunderna av en bana, 20 sekunder efter att ett nytt instrument har kommit med, och hela tiden i jakterna, mötena, bonusbanorna, drömmen, vid nära-fångsten i slutet och på Tjärnens plattformsbanor (där går näckrosbladen under i takt). Däremellan hörs regionens egna ljud. Förut höll den på i 60 sekunder från början och så länge Mosslurven var inom 420 px, och han retas nästan alltid så nära. Därför tystnade musiken aldrig: mätt med två datorspelare spelade den 100 % av tiden i alla banor. Nu spelar den ungefär 30–60 % av tiden i plattformsbanorna och färdbanorna.
