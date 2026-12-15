# Musiken

Det finns två musikmotorer:

- **Webben** spelar sin egen musik från `platform/common/music_hq.c`, byggd 2026-12-15 efter [PLAN_LJUD.md](planer/PLAN_LJUD.md). Den räknar i flyttal och stereo i sidans egen takt, har en låt för varje region och spelar på folkinstrument. Den beskrivs under [Webbens musik](#webbens-musik).
- **Macen och SDL** spelar `platform/common/music.c`, en liten tracker med åtta kanaler. Den blandas till 8 bitar mono i 11 kHz, Mac-ljudets eget format, och samma kod ger samma byte överallt. Ett test kontrollerar det, även på PowerPC. Macen själv byggs från grenen `mac-1`.

Vad som spelas när bestäms på samma ställe för båda, i `music_track` i `music.c`: vilka instrument mötena har gett, stämmorna, Näckens fiol, drömmen och "Musik: ibland". Webben läser de besluten ur en `music_t` som den aldrig spelar.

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

## Webbens musik

`platform/common/music_hq.c` (2026-12-15). Allt räknas fram i flyttal som WebAssembly, i stereo och i sidans egen takt (44,1 eller 48 kHz). Det finns inga ljudfiler.

### Låtarna

| Låt | Var | Form och tonart | Melodin på |
| --- | --- | --- | --- |
| Familjens visa | Trädgården, sagoboken, titeln, slutet och finalen på Kullen | visa, D-dur | speldosa (celesta på julnatten) |
| Skogsråets vallåt | Skogen | vallåt som blir polska, E-dorisk | spilåpipa |
| Näckens polska | Tjärnen | polska, D-dorisk | hardingfele |
| Lyktgubbarnas ringdans | Myren | långsam ringdans, A-mixolydisk med neutral ters | låg nyckelharpa över en mungiga |
| Bergtrollets marsch | Berget | marsch i 6/8, G-mixolydisk | svensk säckpipa |
| Mosslurvens polska | Kullen | polska, D-dorisk | nyckelharpa |

**Julnatten** (ändrat 2026-12-15) spelar regionernas låtar med julklang: bjällrorna ringer hela tiden, och en celesta spelar melodin svagt en oktav upp. Hemma, i sagoboken och på titeln spelar visan på celesta och bjällror, som förut.

Alla låtar har 32 takter i 3/4 (Berget i 6/8, som också är sex åttondelar), så näckrosbladen, ringen och gruvans takt följer dem precis som förut. Polskorna har en lätt polskrytm: andra slaget kommer lite sent och tredje lite tidigt. Taktstrecken ligger kvar, så kärnans rader påverkas inte. När låten byts tonas den gamla ut och den nya in på knappt två sekunder.

Låtarna står överst i `music_hq.c` i samma format som visan, med några tillägg: `d5,e5` är två sextondelar på en rad, `^d5` har ett förslag ovanifrån, `bb4` är ett b-förtecken och `c+5` en kvartston upp, alltså den neutrala tersen. Bara melodin och ett ackord per takt är utskrivna. De andra stämmorna räknas fram ur ackorden: den låga stämman, klockan, visselpipan (melodin en oktav upp i varannan fras), koskällan, Näckens fiol, näverluren, de nynnade stämmorna, andra stämman en ters under melodin och trampet. Familjens visa har alla stämmor utskrivna, som i `music.c`.

### Instrumenten

- **Nyckelharpan:** en stråkad sträng (en bandbegränsad sågtand med lite ostadig tonhöjd och brus från stråken), tangentens knäpp, en kropp av tre resonanser och tolv resonanssträngar. Resonanssträngarna är fördröjningslinjer som klingar med när något spelas nära deras ton, stämda i låtens tonart.
- **Hardingfelet** har samma modell med en ljusare kropp. **Bordunen** stryks hela tiden, i grundton och kvint, med en liten dipp när stråken vänder vid varje taktstreck.
- **Säckpipan** är en klarinettlik pipa med en bordun en oktav under och förslag mellan två lika toner. **Spilåpipan** och visselpipan är nästan rena toner med andning. **Mungigan** är en låg surrande ton där melodin är en smal resonans som flyttas mellan övertonerna. **Speldosan, klockorna och celestan** är deltoner som klingar av, som i `music.c`.

### Lager som kommer och går

| Lager | När |
| --- | --- |
| Bordunen | alltid i regionernas låtar, inte i visan |
| Andra stämman och trampet | i jakterna (trampet hörs svagt hela tiden i Bergets marsch) |
| Faran: en bordun på en halvton med tremolo | sex sekunder efter att ett väsen har kommit nära framför (`SFX_MOOD_FEAR`) |
| En låg puls på varje slag | när mer än 85 % av regionens natt har gått |
| Visan på nyckelharpa | i finalen och på slutsidan, som belöning |
| Glitter: melodin en oktav upp på celesta | i bonusbanorna |
| Allt utom bordunen tonas ner | när ingen har rört sig på fyra sekunder |
| Melodin svagare | under ett möte, när väsnet tar över |

**Variationer:** varje bana får en av tre varianter, efter banans nummer och region och aldrig efter spelets slump. Variant 1 har förslag på de långa tonerna i taktens början och variant 2 på alla långa toner. Variant 1 och 2 börjar också låten 8 eller 16 takter in, så att inte varje bana börjar med samma fras.

### Rummet och regionens ljud

Sidan lägger musiken, och effekterna lite svagare, genom en efterklang som räknas fram för varje region (`setRoom` i `index.html`). Sagoboken är ett litet rum. Tjärnen har ett eko från andra stranden och gruvan i Berget en lång och mörk klang med ekon från väggarna.

Regionernas egna ljud är desamma som i `music.c` men i stereo, och varje syrsa, fågel, groda och droppe kommer från sitt eget håll. Dessutom:

- Syrsorna i Trädgården blir färre ju längre natten går, och den sista tiondelen av natten börjar fåglarna sjunga.
- I Skogen och vid Tjärnen hörs ibland en kulning långt bort, med eko.
- På julnatten blåser en kall vind och en kyrkklocka hörs långt bort. Inga syrsor sjunger i snön.
- Med "Musik: alltid" hörs regionens ljud svagt under musiken i stället för att försvinna helt.

### Sidans egna ljud

`hq_sfx_render` räknar fram ljud där spelet förut var tyst. De byggs när ljudet startar:

| Ljud | När |
| --- | --- |
| En kort kadens på nyckelharpa | en bana är klar (`EV_CLEAR`) |
| En tupp långt bort och fåglar som vaknar | natten tar slut (`EV_DAWN`) |
| Två låga toner som dör ut | båda har förlorat (`EV_LOST`) |
| En dov duns | marken skakar (`EV_SHAKE`, starkare med `arg`) |
| Ett blad som vänds | en sagosida visas, och Vänd blad i sagoboken |
| Ett trästicksklick och två speldosetoner | man flyttar i en meny, och väljer |
| Ett mjukt dunk | en figur landar efter ett högt fall |
| Knarr i snön, i tre varianter | stegen på julnatten (inte i vatten) |
| Kulning med eko | skogsrået sjunger, i stället för Macens arpeggio |

Stegen turas dessutom om mellan tre varianter av varje ljud: som det är, lite mjukare och lite ljusare.

### Att lyssna och ändra

```
cmake --build build --target msnt_music_hq_wav
./build/msnt_music_hq_wav ut.wav all 30          # alla låtar, 30 sekunder var, med instrumenten från mötena
./build/msnt_music_hq_wav ut.wav 5 30 found,mel2,stamp,danger   # Mosslurvens polska med lagren
./build/msnt_music_hq_wav ut.wav 3 20 solo1      # bara mungigan i Myren
```

Verktyget skriver också ut hur starka låtarna är. Testerna i `tests/test_music_hq.c` kontrollerar att låtarna är hela takter, att de hörs utan att bli för starka, att rätt låt väljs på varje plats, att klockan följer kärnan och att lagren och sidans egna ljud finns.

Det som inte är byggt ur planen: platsljud som hörs där vattnet faktiskt är (ljuden får i stället var sin slumpad riktning), och korta motiv för varje gestalt utom skogsråets kulning.
