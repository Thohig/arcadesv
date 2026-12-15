# Ljud och musik

Utredning 2026-12-15. **Byggt 2026-12-15 på webben** (`platform/common/music_hq.c`, se [MUSIK.md](../MUSIK.md#webbens-musik)). Platsljud där vattnet faktiskt är och motiv för varje gestalt utom skogsråets kulning är inte byggda. Användaren har lyssnat på prototypen (se [Prototypen](#prototypen)) och godkänt rekommendationen. Besluten står sist.

**Rättat 2026-12-15:** bara webben på `main` räknas. Macen och den klassiska webben byggs från grenen `mac-1` ([UTGAVELINJE.md](UTGAVELINJE.md)), så `main` får ändra kärnan och `music.c` fritt. Den första versionen av planen trodde att Macens bytes och korsspelet satte gränser. Det gör de inte, och avsnitten nedan är rättade efter det.

## Sammanfattning

- **Allt ljud är syntes i kod.** Det finns inga ljudfiler i spelet. Musiken räknas fram av `platform/common/music.c`, effekterna av `platform/common/sfx.c` och regionernas egna ljud av `ambience()` i `music.c`. Samma C-kod används på webben, på Macen och i SDL.
- **Det finns en enda låt.** Familjens midsommarvisa, 32 takter i D-dur och 3/4, är 57,6 sekunder lång och spelas överallt: i sagoboken, i menyerna, i alla sex regionerna, i bonusbanorna, i jakterna, i mötena och i julnatten. Det som ändras är vilka instrument som spelar (de kommer in efter mötena), Näckens fiol i Tjärnen, visan baklänges i Marans dröm och celesta och bjällror i julnatten.
- **Musiken på webben låter sämre än effekterna.** Effekterna räknas fram i 16 bitar och 44–48 kHz, men musiken och regionernas ljud är 8 bitar mono i 11 127 Hz (Macens format), uppdubblade till 22 kHz. Det brusar och låter matt, och det är där nyckelharpa och kulning skulle förlora mest.
- **Det som begränsar, och det som inte gör det:**
  1. **Takten hör till spelet.** En rad är 15 spelsteg (0,3 s) och en takt sex rader (1,8 s). Näckrosbladen, smultronen i Skogens bonusbana, Näckens dans, ringen på Kullen och gruvans takt följer den. Ny musik på de ställena bör gå i 3/4 (eller 6/8) i 100 slag i minuten. Ett annat tempo går att bygga, men då ändras spelet och inte bara musiken. **En polska passar precis.**
  2. **Kärnan får sända nya ljud.** `game_emit` och `game_hash` får ändras på `main`. Korsspelet med Macen går genom `klassisk/`, som byggs från `mac-1` med sin egen kärna. Ett annat fingeravtryck gör bara att den nya webben och `mac-1` inte hittar varandra, och så är det redan.
  3. **`music.c` och `sfx.c` får ändras fritt.** Macen och `klassisk/` behåller sin musik genom `mac-1`. `tests/test_music.c` på `main` får nya kontrollsummor när musiken ändras. Det enda att tänka på är att verktyg som ska visa Macens ljud, till exempel `msnt_film_mac`, byggs från `mac-1`.
- **Det jag rekommenderar mest:**
  1. Musiken på webben i flyttal och stereo i webbläsarens egen takt (44,1 eller 48 kHz), med rumsklang per region. Det är grunden för resten.
  2. En nyckelharpa i syntes, med resonanssträngar och bordun.
  3. En egen låt för varje region, i folkmusikens tonarter, plus en polska för Mosslurven.
  4. Lager som kommer och går med spelet: fara, jakt, gryning.
  5. Ljud där det i dag är tyst: när en bana är klar, i gryningen, när man förlorar, i sagoboken och menyerna, och snö under fötterna i julnatten.

## Hur ljudet fungerar i dag

### Musiken (`platform/common/music.c`)

En liten tracker med **8 kanaler**. Instrumenten räknas fram en gång när spelet startar, som deltoner som klingar av (additiv syntes, bara heltal), och sparas som 8-bitars samplingar. Instrument som håller tonen (visselpipan, fiolen, luren och stämman) har en loop som slutar där en period slutar. Låten står som text, en sträng per kanal och en åttondel per ord (`a4 . d5 . f#5 . |`). Se [MUSIK.md](../MUSIK.md).

| Kanal | Instrument | Hörs |
| --- | --- | --- |
| 1 | Speldosan, melodin | alltid |
| 2 | Speldosan, låga tänder | alltid |
| 3 | Klockan | efter jakten 1-3 |
| 4 | Visselpipan | efter lyktgubbarnas ringdans 4-3 |
| 5 | Koskällan (julnatten: bjällror) | efter skogsrået 2-3 |
| 6 | Näckens fiol | i Tjärnen där Näcken spelar, och överallt efter 3-3 |
| 7 | Näverluren | efter bergtrollet 5-2 |
| 8 | Den nynnade stämman | en ton per vunnen stämma, av 64 |

- **Format:** 8 bitar mono, `MUSIC_RATE` = 11 127 Hz.
- **Instrumentens klang:** 10 instrument, alla gjorda av 3–8 sinusdeltoner. Fiolen är en sågtand av 8 deltoner utan kropp eller stråkbrus. Den låter mer som en orgel än en fiol.
- **Takt:** 100 slag i minuten, 3/4, en takt på 1,8 s. Kärnans steg styr: `music_follow` drar låtens klocka mot kärnans och hoppar vid stora skillnader.
- **Särfall i `music_track`:** Kullen 6-1 (bara speldosan, ljudställena slår på sina instrument), toppen 6-3 (bara speldosan), finalen (allt), Marans dröm (raderna bakifrån) och julnatten (celesta i stället för speldosa, bjällror i stället för koskälla).
- **Inställningen "Musik":** alltid, ibland (standard) eller aldrig. Med "ibland" spelar musiken de första 15 sekunderna av en bana, 20 sekunder efter ett nytt instrument och hela tiden i jakter, möten, bonusbanor, drömmen, slutet och på Tjärnens näckrosbanor. Däremellan hörs regionens egna ljud.

### Regionernas egna ljud (`ambience()` i `music.c`)

Räknas fram sampling för sampling i musikens 8-bitarsflöde. De hörs bara med "Musik: ibland", och bara när musiken har tonat ut.

| Region | Ljud |
| --- | --- |
| 1 Trädgården | syrsor, tre pip i taget, nära och långt bort |
| 2 Skogen | vind i träden som sväller långsamt |
| 3 Tjärnen | vatten mot stenarna och ibland ett plopp |
| 4 Myren | grodor som kväker, över svag vind |
| 5 Berget | droppar i gruvan och ett lågt muller |
| 6 Kullen | fåglar, några stigande visslingar |
| Julnatten | samma som regionen (syrsor i snön) |

### Effekterna (`platform/common/sfx.c`)

**44 effekter** (`SFX_COUNT`), var och en av upp till sex lager: fyrkant, triangel, sågtand, sinus och brus, med tonglidning, arpeggio, vibrato och kurva. De räknas fram när spelet startar: på webben och i SDL i 16 bitar i sidans egen takt (44,1 eller 48 kHz), på Macen i 8 bitar och 11 kHz. `sfx_gate_play` hindrar samma effekt från att starta igen direkt, sänker snabba upprepningar och ger varje uppspelning en lite annan tonhöjd och styrka.

| Sort | Effekter |
| --- | --- |
| Spelarna | hopp, kast, slangbella, magplask, fickur, maskros, glid, fall |
| Väsen och möten | bedövad, skrämd, skadad, "Nästan!", Bäckahästen, skogsråets sång, bergtrollets vrål, ugglan, Mosslurvens fniss och nysning |
| Plock | blomma, bär, stulet ljud funnet, hel bukett |
| De stulna ljuden | kyrkklockan, bjällran, koskällan, fiolen, visselpipan, näverluren |
| Saker | växel, räls, skrammel, åra, plask, knackning, prassel, soluppgång, fall från dalahästen |
| Steg | gräs, sten, trä, mossa, vatten (`mood.c`, var 46:e pixel) |
| Stämning | glad ton (ny sorts blomma), rädd ton (väsen nära framför) |

Kärnan sänder ljud från ungefär 140 ställen. Talgoxens pip (`SFX_PIP`, hjälparen) har flest ställen, 17, och sedan kommer skrämd (13), hopp och "Nästan!" (8 vardera).

### Skalen

- **Webben** (`index.html`, `web_api.c`): effekterna blir `AudioBuffer`s en gång vid start. `playSfx` spelar högst sex samtidigt (stegen viker för allt annat från tre), med `StereoPanner` efter var det händer på skärmen. Musiken hämtas 1 024 samplingar i taget och köas 0,25 s framåt. Den dubbleras till 22 kHz med linjär interpolation och går genom en egen förstärkning (0,55). Ingen rumsklang och ingen stereo i musiken.
- **SDL:** musik och effekter blandas i 16 bitar och köas med `SDL_QueueAudio`.
- **Macen:** egen ljudkanal med `SndPlayDoubleBuffer`, 8 bitar och 11 kHz.

### Hur ofta samma sak upprepas

- **Låten** är 57,6 s. En bana tar 30–60 s, och spelet har 20 banor och 6 bonusbanor. Med "Musik: alltid" hörs visan alltså ungefär en gång per bana, 30–40 gånger på en genomspelning, och dessutom i sagoboken mellan banorna. Med "ibland" blir det de första 15 sekunderna, alltså de fyra–fem första fraserna av visan, nästan varje gång.
- **Inledningen** är densamma överallt: varje bana börjar med visans början.
- **Stegen:** ett steg var 46:e pixel, fem sorter. Gaten ger lite olika tonhöjd, men det är samma ljud.
- **Regionernas ljud** är slumpade och upprepar sig inte, men det är ett ljud per region.

## Bedömning: vad skaver

1. **En låt för hela spelet.** Lagren som kommer in är en fin idé och knyter musiken till berättelsen, men melodin, tonarten, takten och tempot är desamma från första banan till sista. Gruvan, myren och tjärnen låter likadant.
2. **Musiken låter tunnare än allt annat.** 8 bitar och 11 kHz brusar i tysta partier och saknar diskant. Effekterna i 16 bitar ligger ovanpå och avslöjar skillnaden.
3. **Instrumenten låter som orgel.** Fiolen och luren är rena summor av deltoner utan kropp, stråke eller andning. Speldosan och klockorna låter bra, eftersom det är just sådana klanger additiv syntes klarar.
4. **Tyst där något händer:** när en bana är klar (`EV_CLEAR`), när natten tar slut (`EV_DAWN`) och när båda har förlorat (`EV_LOST`) finns ingen egen effekt. Sagoboken och menyerna har inga ljud alls: ingen sidvändning och inget klick.
5. **Julnatten:** stegen i snön låter som gräs och mossa, och syrsorna spelar i snön.
6. **Ingen rumsklang.** Gruvan, skogen och tjärnen har samma torra ljud.
7. **Med "Musik: alltid" försvinner regionernas ljud helt.** De ligger bara i luckorna.
8. **Faran hörs bara som en effekt.** Den rädda tonen spelas en gång när ett väsen är nära, men musiken ändras inte när det blir farligt eller när natten håller på att ta slut.

## Förslag

Storlek: **liten** är under en halv dag, **medel** en till två dagar, **stor** tre dagar eller mer. Allt gäller **bara webben** på `main`. Macen och `klassisk/` stannar på `mac-1`.

### 1. Bättre ljud för musiken på webben

- **Vad:** musiken och regionernas ljud i flyttal och stereo, i webbläsarens egen takt (44,1 eller 48 kHz, samma som effekterna), med rumsklang per region.
- **Hur:** `music.c` skrivs om till flyttal och räknar i den takt sidan ger, med `MUSIC_RATE` som en parameter i stället för en konstant. Instrumenten byggs i den takten när spelet startar. Varje kanal får en panorering (speldosan i mitten, fiolen lite till vänster, luren till höger). Den gamla 8-bitarsvägen behövs inte på `main`, eftersom Macen har sin egen kopia på `mac-1`. `test_music.c` får nya kontrollsummor, eller jämför med en tolerans när det är flyttal. På sidan: `msnt_music` i `web_api.c` ger flyttal i stereo, och `pumpMusic` köar dem direkt i stället för att dubblera. Allra bäst är en `AudioWorklet` som hämtar musiken från WebAssembly i små block. Då slipper musiken köas 0,25 s framåt, och lagren kan svara direkt.
- **SDL:** utvecklingsskalet och trailerverktygen på `main` får samma musik. De blandar redan i 16 bitar.
- **Rumsklang:** en `ConvolverNode` mellan musiken (och effekterna) och högtalarna, med ett impulssvar som räknas fram på sidan: kort i Trädgården, mellan i Skogen, ett eko över vattnet i Tjärnen, lång och mörk i gruvan. Byts när regionen byts. Prototypen har tre sådana rum.
- **Storlek:** medel. Rumsklangen ensam är liten.
- **Kostnad:** 48 kHz i stereo är ungefär nio gånger så mycket att räkna som i dag (cirka 96 000 mot 11 000 samplingar per sekund). Med åtta kanaler, filter och resonanssträngar är det fortfarande en liten del av en kärna i en webbläsare.

### 2. Nyckelharpa i syntes

Nyckelharpans klang kommer av fyra saker, och prototypen har alla:

| Del | Vad den gör | I prototypen | I `music.c` |
| --- | --- | --- | --- |
| Stråken | en strängsvängning som är nästan en sågtand, med brus från tagelstrået som är starkast i ansatsen | sågtand ur en tabell, med långsam slumpvandring i tonhöjd och styrka, och brus | som fiolen i dag, men med brus och en ansats på 40 ms |
| Kroppen | tre resonanser (cirka 290, 1 250 och 2 700 Hz) ger den nasala, sjungande klangen | tre `peaking`-filter och ett lågpass | biquad-filter i flyttal på nyckelharpans kanal, efter instrumentet |
| Tangenten | ett litet knäpp när tangenten slår mot strängen | 6 ms brus i ansatsen | brus i början av samplingen, som `noise_len` redan gör |
| Resonanssträngarna | tolv strängar som ingen stryker. De klingar med när en ton nära deras ton spelas, och ringer kvar efteråt | tolv slingor av Karplus–Strong-typ, matade svagt av hela ljudet | en "resonansbuss" efter kanalerna i `music.c`: tolv fördröjningslinjer på cirka 150–800 samplingar i 48 kHz, några kilobyte minne |

**Bordunen:** en sträng som stryks hela tiden, i grundtonen och gärna kvinten (D och A för spelets D-dur), med en liten dipp vid varje stråkbyte (en gång per takt). Den blir en egen kanal i låten, som speldosans låga tänder i dag.

Resonanssträngarna går inte att räkna fram i förväg per ton, eftersom de svarar på allt som spelas. Därför behöver de en buss som går medan musiken spelar. I 11 kHz och 8 bitar drunknar de i bruset (prova rutan i prototypen), så förslag 2 hänger på förslag 1.

- **Storlek:** medel. Instrumentet är en dag. Resonansbussen och filtren är en dag till.
- **Hardingfelet** blir samma modell med en annan kropp (ljusare, mindre nasal), fem understrängar och dubbelgrepp. Det ryms i samma kod och passar **Näcken**, som enligt sägnerna spelar fiol.

### 3. En låt för varje region

Varje region får en egen låt i en folkmusikform och en tonart som passar dess väsen. Familjens visa blir hemmets tema: den finns kvar i Trädgården, i sagoboken och i finalen, där den samlar alla instrument som i dag. Lagren efter mötena behålls: de spelar med i alla låtar (klockan, visselpipan och de andra får en stämma i varje låt).

| Region | Väsen | Form | Tonart | Instrument | Takten |
| --- | --- | --- | --- | --- | --- |
| 1 Trädgården | familjen, Pappa | visa (familjens, som i dag) | D-dur | speldosa, nyckelharpa | fri |
| 2 Skogen | skogsrået | vallåt som blir polska | E-dorisk | spilåpipa, nyckelharpa, kulning i fjärran | 3/4, 100 (smultronen i bonusbanan) |
| 3 Tjärnen | Näcken, Bäckahästen | polska, moll med höjd sexta | D-dorisk | hardingfele (Näckens), bordun | **3/4, 100** (näckrosbladen) |
| 4 Myren | lyktgubbarna, irrblossen | långsam ringdans med neutrala terser | A-mixolydisk med neutral ters | mungiga, låg nyckelharpa, visselpipa | 3/4, 100 |
| 5 Berget | bergtrollet, gruvan | tung marsch i 6/8 | G-mixolydisk | säckpipa, näverlur, trampet | **6/8 = sex rader** (gruvans takt) |
| 6 Kullen | Mosslurven | hans egen polska, som blir visan i finalen | D-dorisk → D-dur | speldosa, nyckelharpa, allt han stulit | 3/4, 100 |
| Julnatten | Tomten | julens visa | G-dur | celesta, bjällror, nyckelharpa | 3/4 eller 6/8 |
| Sagoboken | | vallåt eller visa, lugn | D-dur | nyckelharpa ensam, eller speldosa | fri |
| Marans dröm | Maran | regionens låt baklänges, med neutrala terser | | som i dag | |

**Därför passar det spelet:** alla platser där kärnan följer takten (Tjärnen, Skogens bonusbana, Näckens möte, gruvan, Kullens ring) räknar i rader om 15 steg och takter om sex rader. En polska i 3/4 och en marsch i 6/8 har sex åttondelar per takt och passar utan att spelets takt ändras. Polskans sextondelar blir halva rader, och det gäller bara musiken: kärnan ser inte sextondelar. En gånglåt i 2/4 går bra där kärnan inte lyssnar (Trädgården, sagoboken), men inte i Tjärnen.

**Gestalternas motiv:** en kort fras på några takter som hörs när gestalten kommer in, ovanpå låten.

- **Mosslurven:** mungiga och de första takterna av hans polska. Hans fniss (`SFX_GIGGLE`) kan sluta på polskans grundton.
- **Stina:** spilåpipa, en ljus slinga uppåt.
- **Tomten:** bjällror och en låg nyckelharpston.
- **Näcken:** en drill på hardingfelet.
- **Skogsrået:** kulning i stället för dagens moll-arpeggio (`SFX_SING`). Det är den effekt som skulle vinna mest på att bli kulning.
- **Bergtrollet:** säckpipans bordun, som kommer in under vrålet.

**Hur:** `music.c` får flera låtar (`SONGS[]`, var och en med sina kanaler, sin längd och sina instrument) och `music_set_song(m, id)`, som byter vid nästa taktstreck med en kort övertoning. `music_track` väljer låt efter region, bok och dröm. Kärnans klocka, `music_follow` och raderna ändras inte. Macen spelar visan som i dag, eftersom den byggs från `mac-1`.

- **Storlek:** stor. Koden för flera låtar är medel. Varje låt är en till två dagars arbete med att komponera, lyssna och justera, och det är där tiden går.
- **Upphovsrätt:** egna tonsättningar i folkmusikens stil. Ett traditionellt julstycke går också bra, se [Upphovsrätt](#upphovsratt).

### 4. Variation i låtarna

- **Längre form:** varje låt får 48–64 takter med variationer i stället för en A-del som upprepas ordagrant. En polska spelas traditionellt två gånger per del, andra gången med andra drillar.
- **Variationer som slumpas per bana:** två eller tre versioner av vissa takter (drillar, förslag, en annan avslutning). Versionen väljs av banans nummer och genomspelningen, inte av spelets slump, så att två spelare i nätspel hör samma musik och kärnans slump inte påverkas av musiken.
- **Olika början:** banan börjar inte alltid på taktettan i A-delen. Den kan börja på en annan fras, eller med bordunen ensam i en takt.
- **Storlek:** liten när förslag 3 finns.

### 5. Dynamisk musik: lager som kommer och går

Musiken har redan det som behövs: varje kanal har en förstärkning som tonas mot ett mål (`gain` och `target`), och det är så instrumenten kommer in i dag. Det som saknas är fler skäl att tona.

| Läge | Vad som händer | Sidan ser det i |
| --- | --- | --- |
| Fara (ett väsen nära framför) | en tremolo-bordun på en halvton (D och D#) kommer in, och melodin blir svagare | `SFX_MOOD_FEAR`, och väsnens avstånd i ögonblicksbilden |
| Jakt | trampet på ett och tre, och andra stämman | `chase.on` |
| Natten nästan slut | ett lågt pulserande lager, och syrsorna tystnar | nattens mätare |
| Bonusbana | melodin en oktav upp och mer glitter | `CAMP_BONUS` |
| Möte | väsnets motiv tar över och låten tonas ner | `encounter` |
| Stilla (ingen rör sig) | allt utom bordunen tonas ut | spelarnas fart |

**Tempo:** inget av detta ändrar tempot, eftersom spelet följer takten. "Snabbare" i en jakt blir i stället tätare noter (sextondelar och trampet), som i en polska.

Prototypen har fem sådana lager i polskan, som kan slås av och på medan den spelar.

- **Hur:** kanalernas `target` sätts i `music_track` efter läget, som i dag. På webben går det också med en `GainNode` per lager, om lagren renderas var för sig.
- **Storlek:** medel.

### 6. Fler ljudeffekter

De flesta hakar på händelser som redan finns, eller på det sidan ser. Där det är enklare får kärnan sända ett nytt ljud med `game_emit`, till exempel för landningen. Ljuden läggs till i `sfx.c` som vanliga effekter efter de 44 som finns.

| Var | Ljud | Hakar på | Storlek |
| --- | --- | --- | --- |
| Bana klar | en kort slutkadens på nyckelharpa: grundton, kvint, grundton | `EV_CLEAR` | liten |
| Gryningen | en tupp långt bort och fåglar som vaknar | `EV_DAWN` | liten |
| Båda har förlorat | två låga toner som dör ut, och tystnad | `EV_LOST` | liten |
| Skakningen | en dov duns i marken | `EV_SHAKE` (styrkan i `arg`) | liten |
| Sagoboken | en sida som vänds, ett papperslätt ljud | bokens bläddring på sidan | liten |
| Menyerna | ett trästicksklick när man flyttar, och en liten ton när man väljer | menyns tangenter | liten |
| Landning | ett mjukt dunk efter ett högt hopp, som stegen fast tyngre | ett nytt `game_emit` där kärnan vet fallhöjden | liten |
| Julnatten | knarr i snön i stället för gräs och mossa | stegljuden när `JUL` | liten |
| Stegen | tre varianter av varje steg, som turas om | `playSfx` | liten |
| Hästen | hovar i gruset när dalahästen springer | hästens fart | medel |

### 7. Miljöljud

- **Med "Musik: alltid":** regionens ljud ligger kvar svagt under musiken, i stället för att försvinna helt.
- **Julnatten:** vind, snö som faller från granarna, kyrkklockor långt bort. Inga syrsor.
- **Natten som går:** syrsorna blir färre mot slutet, och när det ljusnar börjar fåglarna ("gryningskören"). Det binder ljudet till spelets viktigaste mätare.
- **Ljud från platser:** vattnet porlar där vattnet faktiskt är och hörs åt det hållet (`StereoPanner` efter vattnets x). Detsamma gäller grodorna i Myren och dropparna i gruvan.
- **Kulning i fjärran:** i Skogen och Tjärnen ibland en kulning långt bort, med eko (prototypen har en).
- **Hur:** som förslag 1, i 16 bitar och stereo. Platsljuden går lättast i Web Audio med en ljudkälla per plats.
- **Storlek:** medel.

### 8. Andra folkinstrument

Alla kan göras med samma byggstenar som nyckelharpan: en vågformstabell, filter för kroppen, brus för andning eller stråke och en bordun. Fem av dem finns i prototypen.

| Instrument | Klang | Så görs den | Passar till | I prototypen |
| --- | --- | --- | --- | --- |
| Hardingfele | ljus fiol med understrängar och dubbelgrepp | nyckelharpans modell med en annan kropp och fem understrängar | Näcken, Tjärnen | ja |
| Säckpipa (svensk) | nasal, klarinettlik pipa som aldrig tystnar, med en låg bordun | udda deltoner, korta förslag mellan två lika toner, bordunen en oktav under | Berget, bergtrollet | ja |
| Spilåpipa | ljus, luftig flöjt | nästan ren sinus, andningsbrus och ett litet "tjiff" i ansatsen | Stina, Skogen | ja |
| Mungiga | surrande grundton, melodin i övertonerna | en låg sågtand som knäpps i takt, genom ett smalt filter som flyttas mellan övertonerna | Mosslurven, Myren | ja |
| Kulning | hög, klar röst som bär långt | sinus med några deltoner, glidningar mellan tonerna, eko | Skogsrået, Tjärnen, fjärran | ja |
| Munspel | ljus tunga, ackord | fyrkant med smal puls, två–tre toner samtidigt, böjda toner | Pappa, gånglåtar | nej |
| Träskofiol | hes, tunn fiol | stråkmodellen med mer brus och en liten låda som kropp | Mosslurven, något fattigt och lustigt | nej |
| Näverlur | rå, ihålig ton med andning | finns redan; kan få brus och lite ostadig ton | bergtrollet | finns |

### 9. Folkmusikens särdrag

- **Modala skalor:** dorisk (moll med höjd sexta) för Näcken och Mosslurven, mixolydisk (dur med sänkt sjua) för gånglåtar och marscher. Låtsträngarna i `music.c` har bara korsförtecken, och det räcker: D-dorisk skrivs med `b` och `c`, G-mixolydisk med `f`.
- **Neutrala terser:** mitt emellan dur- och moll-tersen, som i många gamla vallåtar. Låtformatet behöver då ett sätt att skriva en kvartston, till exempel `f+4` för F en kvarts ton upp. `pitch_ratio` får en tabell med kvartstoner. Prototypen låter en jämföra stor, liten och neutral ters.
- **Bordun:** se förslag 2.
- **Polskans rytm:** första slaget lite långt, andra lite tidigt. Det kan göras utan att kärnan ändras: musiken flyttar noterna några millisekunder inom takten, och raderna som kärnan räknar ligger kvar.
- **Drillar och förslag:** korta noter före huvudtonen. Säckpipan i prototypen gör det mellan två lika toner.

## Upphovsrätt

- **Egna tonsättningar** i folkmusikens stil är säkrast, och det är vad prototypen har: polskan, gånglåten, vallåten och kulningen är skrivna här. Familjens visa är spelets egen.
- **Traditionella melodier** utan känd upphovsman är fria. Men en viss *uppteckning* eller ett *arrangemang* kan vara skyddat, och en *inspelning* är alltid skyddad. Ta därför bara melodin, och gör sättningen själv. Spelets julvisor kan vara traditionella julsånger, om användaren vill ha något igenkännbart.
- **Inga inspelningar eller samplingar** av andras spel. Allt räknas fram i kod, som i dag.

## Prototypen

En fristående sida som räknar fram allt i webbläsaren, utan ljudfiler och utan internet:

```
/Users/stefan/Library/Application Support/Claude/side-session-notes/local_166a676c-a683-4a9f-a7eb-db0c2d140907/ljudprov.html
```

Den ligger i sessionernas gemensamma anteckningsmapp och inte i projektet, eftersom utredningen inte ska ändra något där. Om den ska sparas kan den flyttas till `tools/ljud/`.

Öppna den i Safari eller Chrome. Där finns:

1. **Nyckelharpa:** en ton med och utan resonanssträngar, och en D-dorisk skala med bordun.
2. **Familjens visa:** de första 16 takterna som speldosan låter i dag, och på nyckelharpa med bordun (melodin är spelets egen, tagen ur `music.c`).
3. **Mosslurvens polska** i D-dorisk, i spelets takt (100 slag i minuten, en takt på 1,8 s). Den går runt, och fem lager (bordun, nyckelharpa, andra stämman, trampet, fara) kan slås av och på medan den spelar.
4. **Neutral ters:** stor, liten och neutral ters över bordunen.
5. **Andra instrument:** hardingfele, säckpipa, spilåpipa, mungiga och kulning med eko.

Överst finns rutan **"Som spelets musik låter i dag (8 bitar, 11 kHz)"**, som räknar fram allt i musikens nuvarande format, och ett val av **rum** (inget, stuga, skog, gruva).

Prototypen är skriven i JavaScript med flyttal. I spelet blir samma modeller flyttal i C, i `music.c`, som körs som WebAssembly. Den har inte provlyssnats här, bara kontrollerats: alla stycken räknas fram utan fel i båda formaten. Hur den låter får användaren avgöra.

## Ordning, om det ska byggas

1. **Flyttal, stereo och rum** för webbens musik (förslag 1). Visan låter då som i dag, bara renare. `test_music.c` får nya kontrollsummor.
2. **De tysta ställena** (förslag 6): klar, gryning, förlorat, sagoboken, menyerna, snö. Små och fristående, och kan göras samtidigt som steg 1.
3. **Nyckelharpan och bordunen** (förslag 2) som instrument i visan, i stället för fiolen på webben.
4. **Flera låtar** (förslag 3), en region i taget, med Tjärnen och Mosslurvens polska först, eftersom de visar mest.
5. **Lagren** (förslag 5) och **variationerna** (förslag 4).
6. **Miljöljuden** (förslag 7).

Före varje steg: lyssna i prototypen eller i en wav från `tools/ljud/music_wav.c`.

## Beslut (2026-12-15)

1. **En blandning.** Speldosan och familjens visa är hemmets ljud. Nyckelharpan och folkinstrumenten hör till väsnen och regionerna.
2. **En låt per region, en i taget.** Mosslurvens polska kommer först, och de andra byggs när den låter rätt i spelet.
3. **Familjens visa** spelas på speldosa som i dag och kommer tillbaka på nyckelharpa som belöning, när familjen är samlad eller i slutet.
4. **Julnatten** behålls som den är och kommer sist.
5. **Prototypen låter bra,** också nyckelharpan och den neutrala tersen.
6. **Musikläget** står kvar på "ibland" tills regionerna har egna låtar. Frågan tas upp igen då.
7. **Bara webben på `main` räknas.** Macen och `klassisk/` är frysta på `mac-1`. SDL är bara utvecklingsskalet och följer `main`. Kärnan och `music.c` får ändras.
