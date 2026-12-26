# Provspelning med datorspelare

`core/bot.c` är en datorspelare som läser spelets läge och trycker på knappar, precis som en människa vid tangentbordet. Den ändrar inga regler. Samma läge, spelartyp och frö ger alltid samma knapptryckningar, så varje körning går att upprepa exakt. Samma styrning är också medspelare åt den som spelar ensam (typen "medspelare", se nedan).

`tools/prov/playtest.c` låter datorspelare (två, eller tre med trion) spela varje bana i `assets/levels/levels.c` med många frön och skriver en rapport i Markdown:

```
cmake --build build && ./build/msnt_playtest 200 rapport.md
PLAYTEST_TRACE=1 ./build/msnt_playtest 20 /dev/null   # varje förlorad dalahäst, med väsendet som tog den
PLAYTEST_PHONE=1 ./build/msnt_playtest 60 telefon.md   # personerna spelar med telefonen som handkontroll
PLAYTEST_PAIR=1 ./build/msnt_playtest 60 stina.md       # paret: 0 Lasse + Majken, 1 Lasse + Stina, 2 Majken + Stina, 3 alla tre
PLAYTEST_LEVEL=7 ./build/msnt_playtest 60 bana.md       # bara en bana (1 är den första)
```

Med `PLAYTEST_PAIR` spelar datorspelarna ett annat par, eller med `3` trion, som är det webben spelar. Rapporten namnger då figurerna efter paret, till exempel "barn som Majken, medspelare som Stina".

Med `PLAYTEST_PHONE=1` spelar varje person som med telefonsidan (`platform/web/pad.html`). Datorn som medspelare spelar som vanligt. Telefonen begränsar så här:

- **En knapp per tumme.** Vänster tumme har ← → ↓ ↙ ↘ och höger tumme Hoppa och Anfall. En snedpil är ↓ och en pil på samma gång. Hoppa och Anfall går alltså inte samtidigt.
- **Tummen behöver tid att flytta sig.** Att gå till en annan knapp strax efter den förra tar 60 ms. Väl framme trycker tummen minst 80 ms, även om personen ville ha ett kortare tryck. Glider tummen från → till ↘ släpps inte → på vägen.
- **Trycket kommer fram 60 ms senare**, genom reläet.

`PLAYTEST_PHONE=2` spelar utan snedpilarna. `PLAYTEST_PHONE_LAG` och `PLAYTEST_PHONE_TAP` ändrar fördröjningen och det kortaste trycket, räknat i steg (20 ms).

## Spelartyper

| Typ | Reaktion | Missar ett väsen | Anfaller | Plockar | Stannar ibland |
| --- | --- | --- | --- | --- | --- |
| van | 80 ms | 3 % | ja | smultron när den saknar hästar | nej |
| girig | 120 ms | 8 % | ja | alla blommor och smultron den når | nej |
| nybörjare | 240 ms | 20 % | ja | nej | ja |
| barn | 240 ms | 25 % | nej, hoppar bara | nej | ja |
| medspelare | 120 ms | 3 % | bara väsen inom 110 px, och inget framför personen | smultron när den saknar hästar | går 40–150 px bakom personen |

Medspelaren följer personen den spelar med och lämnar jobbet åt den. Den stannar strax bakom och går vidare när den har hamnat cirka 150 px efter. Väsen framför personen låter den vara, och den anfaller bara det som kommer nära den själv. Om personen ligger och hämtar andan spelar den vidare som vanligt. Rapporten kör den som Majken tillsammans med en nybörjare och med ett barn som Lasse, så att den som spelar ensam syns i siffrorna.

## Rapporten

För varje bana och spelartyp visar rapporten:
- hur ofta banan klaras, slutar med game over eller når gryningen;
- tiden till nära-fångsten och hur mycket av natten som gick åt;
- förlorade dalahästar, hur ofta en figur fick hämta andan, och en karta längs banan över var hästarna gick förlorade;
- "Nästan!", stulna ljud, blommor och smultron;
- körningar som fastnade (5 sekunder utan framsteg), och fröna för de körningar som inte klarade banan;
- på en färdbana: krascher per körning och var längs bäcken de hände.

## I CI

Testjobbet kör 200 frön per spelartyp och lägger rapporten på körningens sammanfattningssida och som artefakt (`playtest-report`). Jobbet misslyckas om de vana spelarna klarar en bana mindre än 80 % av gångerna. PowerPC-jobbet kör 20 frön under QEMU, och rapporten måste vara identisk med den vanliga. Det visar att även datorspelarna räknar lika på Mac.

## Buggjakt

Tre program till letar efter fel som provspelningen inte ser. Bygg dem gärna också med `-fsanitize=address,undefined`, som fångar minnesfel och odefinierat beteende i C:

```
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined"
cmake --build build-san && ./build-san/core_tests && ./build-san/msnt_playtest 20 /dev/null
./build-san/msnt_fuzz 40         # slumpade tangenttryck på varje bana, dröm och bonusbana
./build-san/msnt_campaign 1 1    # ett barn och en medspelare spelar hela kampanjen
```

- `tools/prov/fuzz.c` håller slumpade tangenter nedtryckta en stund i taget på alla banor, i Marans spegelvända dröm av varje plattformsbana och på bonusbanorna. Varje steg kontrollerar den att figurerna är kvar i banan och bilden, att farter och dalahästar håller sig inom gränserna och att natten inte blir negativ. Sedan spelar den samma tangenter igen och kontrollerar att spelet slutar likadant.
- `tools/prov/campaign_run.c` spelar hela kampanjen som spelet gör, från första sidan till slutsidan: sidor, banor, game over tillbaka till lyktan, gryningen tillbaka till regionen, bonusbanorna, drömmen (paret står stilla en gång per region) och finalen. Vid varje sida kontrollerar den att sparningen läses tillbaka likadant. Med par 3 trycker den slumpade tangenter i stället. Ett tredje argument 1 spelar i modigt läge och räknar stickorna och de tomma askarna per region. `CAMPAIGN_PAIR=1` spelar jakten med Lasse och Stina och `2` med Majken och Stina, som `PLAYTEST_PAIR` i `msnt_playtest`.
- `FUZZ_PAIR` väljer figurerna för `msnt_fuzz` på samma sätt. `FUZZ_PAIR=3` är trion: alla tre trycker slumpade tangenter ([planer/PLAN_TRE.md](planer/PLAN_TRE.md)). Utan variabeln spelar Lasse och Majken som förut.

**Buggjakten 2026-12-11:**

| Kontroll | Resultat |
| --- | --- |
| Testerna under kontrollerna | 3 fel: odefinierat beteende, se nedan |
| Slumpade tangenter, 1 680 körningar | inga fel |
| Hela kampanjen, 30 frön × 3 par | alla 90 når slutsidan, på 18–21 spelminuter |
| Hela kampanjen med slumpade tangenter, 3 × 500 spelminuter | inga fel, och omkring 400 game over och 80 gryningar var |
| Alla banor, drömmar, bonusbanor och sidor ritade bildruta för bildruta | inga fel |

Det som hittades och rättades:
- **Vänsterskift av negativa tal** i `fx_div` (`core/fixed.h`) och i ljudens filter (`platform/common/sfx.c`). Det är odefinierat i C, men alla kompilatorer vi bygger med ger samma svar som en multiplikation, så resultatet ändrades inte.
- **Kråkornas och irrblossens vinkel räknades över** efter drygt 5 minuter i samma bana, eftersom stegräknaren växer hela banan. Det är också odefinierat i C, men i praktiken gick talet runt och kråkan flög som vanligt. Nu räknas vinkeln utan tecken och går runt cirkeln, som `fx_sin` redan läste den.
- **Den som rider på bäckahästen kunde inte plocka något på marken.** Plockandet mätte från ryttarens fötter, 50 px över marken, och blommor och smultron når bara 40–50 px. I ritten 4-2 kunde därför ingen ta någon blomma, och samma sak gällde hästen i Tjärnen 3-1. Nu räknas hästens fötter för den som rider. Självtestets kontrollsummor för Tjärnen 3-1 ändrades därför, eftersom de inspelade knapptrycken sätter en figur på hästen där.

Var datorspelarna fastnar mer än 5 sekunder har jag också gått igenom. Det är där banorna är tänkta att ta tid: skogsråets stopp, det djupa vattnet, mörkret och stenarna. Inget av det var ett fel i spelet.

## Vad den har hittat

**Fel som är rättat (2026-12-10):** om Mosslurven skuttade förbi fångstpunkten i ett "Nästan!" försvann han i dimman innan nära-fångsten. Han kunde då aldrig nås, och banan låste sig till gryningen. Det hände i ungefär en körning av 200. Nu börjar nära-fångsten även mitt i ett skutt, och ett test håller koll på det.

**Stockarna är sänkta (2026-12-10).** Ett hopp når 55 px för Lasse och 70 px för Majken, men i prototypen låg stockarna 80–180 px över marken. Ingen kunde alltså nå smultronen, blommorna eller vittrorna på dem. Nu ligger de i två höjder:
- stockar med en vittra ligger cirka 60 px upp. Vittran är då ovanför huvudet på den som går under, och Majken når upp;
- stockar utan vittra ligger cirka 45 px upp, så att båda når dem.

Den giriga datorspelaren plockar nu alla sju blommor i varje körning. Innan kom ingen åt mer än fyra. Den skjuter först ner vittran från stocken med ett hopp och ett kast.

**Läget i Trädgården 1-1 (200 frön per typ, 2026-12-10):**

| | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 60 % | 100 % | 100 % |
| Tid till nära-fångsten | 31 s | 31 s | 35 s | 44 s | 36 s | 45 s |
| Förlorade dalahästar | 0,1 | 0,4 | 0,8 | 8,4 | 0,1 | 5,7 |
| Hel bukett | 0 % | 15 % | 0 % | 0 % | 0 % | 0 % |

Första gången klarade barnet ensamt banan bara i 15 % av körningarna: det förlorade nästan alla sina hästar vid de två första vittrorna och vid tre vittror i rad längre fram. Som första bana i spelet ska den vara lätt, så fyra vittror är borttagna och väsendena kommer nu först ett i taget.

**Läget i jakten över ängen 1-2 (200 frön per typ, 2026-12-10):**

| | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 89 % | 100 % | 100 % |
| Tid till skogen | 23 s | 23 s | 24 s | 25 s | 26 s | 27 s |
| Förlorade dalahästar | 1,5 | 1,7 | 3,2 | 6,2 | 3,1 | 4,3 |
| Stulna ljud | 2,9 | 2,6 | 1,2 | 0 | 0,1 | 0 |

Först kostade mosstussarna även de vana spelarna fem hästar per körning. Datorspelaren väjer inte för dem, och de siktar dit man är på väg. Nu kastar Mosslurven glesare (var 3,8 s, sedan 3,2 och 2,7 s efter varje träff, mot 2,6, 2,1 och 1,7 s), det första kastet kommer efter 4,5 s, och tussen träffar en något mindre yta (16 × 28 px mot 20 × 34). De vana förlorar nu 1,5 hästar, och eftersom de springer ikapp oftare träffar de honom också oftare och får tillbaka nästan tre stulna ljud mot 1,5 förut.

**Läget i Tjärnen 3-1 (200 frön per typ), sedan den andra tjärnen kräver att Lasse bär Majken (2026-12-10):**

| | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 57 % | 100 % | 100 % |
| Game over | 0 % | 0 % | 0 % | 44 % | 0 % | 1 % |
| Tid till nära-fångsten | 36 s | 38 s | 42 s | 58 s | 42 s | 54 s |
| Förlorade dalahästar | 0,3 | 0,6 | 1,2 | 16,7 | 0,8 | 8,4 |
| "Nästan!" | 4,4 | 2,8 | 2,2 | 0,1 | 0,1 | 0,0 |
| Sorters blommor (av 7) | 5,4 | 6,6 | 5,9 | 4,5 | 6,0 | 4,5 |
| Hel bukett | 13 % | 59 % | 21 % | 0 % | 33 % | 0 % |

Datorspelaren går inte upp på axlarna för att nå blomman på den höga stocken. Därför tar den giriga inte längre alla sju blommor. Innan förändringen klarade barnet banan i 62 % av körningarna; väntan vid stranden kostar lite.

Siffrorna flyttade sig lite 2026-12-10, när datorspelarnas slumptal fick bättre frön. Innan tänkte Lasse och Majken ibland likadant, eftersom deras frön låg intill varandra.

**Läget i Bäcken 3-2, färdbanan (200 frön per typ):**

| | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 100 % | 100 % | 100 % |
| Krascher | 0,8 | 2,0 | 4,4 | 5,3 | 2,7 | 3,1 |
| Natten som gick åt | 8 % | 11 % | 16 % | 17 % | 12 % | 13 % |
| Stulna ljud (av 6) | 6,0 | 6,0 | 6,0 | 6,0 | 6,0 | 6,0 |

Färdbanan går inte att förlora: en krasch kostar 2 % av natten. Alla tar alla sex klockor, eftersom två flottar täcker två av tre filer. Klockorna kan behöva ligga svårare till.

**Läget i mötet med Näcken 3-3 (100 frön per typ):**

| | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 100 % | 100 % | 100 % |
| Tid | 34 s | 34 s | 35 s | 50 s | 34 s | 34 s |
| Förlorade dalahästar | 0,0 | 0,3 | 1,0 | 7,1 | 0,8 | 0,8 |
| Hämtade andan | 0,0 | 0,0 | 0,1 | 1,7 | 0,0 | 0,0 |

Tonerna flyger lågt, mot benen, så ett hopp tar en över dem. Datorspelaren hoppar när en ton är nära, och räknar in sin reaktionstid. Barnet reagerar sent och tappar mest. Datorspelaren kastar alltid från holmen och använder aldrig bladet som flyter ut, så den vinner alltid på tre tystnader.

Med datorn som Majken (200 frön):

| | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- |
| Klarad | 100 % | 99 % |
| Förlorade dalahästar | 0,09 | 8,2 |
| Sorters blommor (av 7) | 6,3 | 5,3 |

*Ändrat 2026-12-10, finputs:* tre ändringar på en gång.
- **Hoppet över väsen:** ett väsen träffar nu den vars fötter är mindre än 48 px ovanför det (`TOUCH_DY` 30), i stället för 52 px. Lasse hoppar 55 px. På den gamla banan gick barnets klarade rundor från 73 % till 85 %, medan de andra typerna knappt märkte det.
- **Mosslurven vadar:** i sjön går han till midjan i vattnet och långsammare än spelarna går (`MOSS_WADE_SPEED`). Där hinner man ikapp: "Nästan!" blev fler för alla typer.
- **Längre bana:** 5 400 px i stället för 4 200, med en andra, mindre sjö (tre blad), en kråka över den och två nya stockar. De vana spelarna når nära-fångsten på 35 s i stället för 26 s. Barnet ensamt möter fler väsen och klarar banan i 64 % av rundorna. Med datorn som medspelare klarar det 99 %.

*Ändrat 2026-12-10, näckrosbladen:* stocken vid 2000 är ersatt av en sjö med fyra näckrosblad som går under i takt med musiken. Datorspelaren förutser bladen som en spelare som hör takten: den väntar vid kanten och hoppar så att den landar när nästa blad har kommit upp. Det tar 3 sekunder längre till nära-fångsten. De vana spelarna förlorar ungefär lika många hästar som förut, nybörjaren färre, eftersom stocken med sina vittror är borta. Nybörjaren ramlar i ibland, eftersom den reagerar långsamt. Bladen gick först under ett slag efter varandra, men då hann ingen över: ett hopp tar 0,7 s och ett slag 0,6 s. Nu går de under två slag efter varandra.

*Ändrat 2026-12-10:* medspelaren gick förut 90 px före och tog de flesta väsen, så barnet förlorade bara 0,8 hästar. Nu håller den sig bakom och lämnar väsen åt personen. Barnet förlorar då 6,9 hästar, ungefär hälften av vad två barn tappar tillsammans, men det blir aldrig game over: när barnet hämtar andan spelar medspelaren vidare. Med en nybörjare förlorades nästan inga hästar alls. Det kan bero på att Lasse inte längre behöver vänta på en medspelare som står still när väsen närmar sig.

**Frågor till designen:**
- **Lasse kommer över ett väsen med liten marginal.** Ett väsen träffar den som är mindre än 48 px ovanför dess fötter, och Lasse hoppar 55 px. Den som bara hoppar och aldrig anfaller (typen "barn") förlorar ändå många hästar, mest för att den med flit missar vart fjärde väsen.
- **Banan är kort för en natt.** De vana spelarna når nära-fångsten på 35 sekunder och använder 6 % av natten. Det är rimligt för en första bana, men natten blir ett hot först när banorna är många fler, eller längre. *Besvarat 2026-12-11 med natten i etapper, se nedan.*

### Skogen 2-1 och mötet med skogsrået 2-2 (2026-12-10)

| 2-1 | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 50 % | 100 % | 100 % |
| Tid | 41 s | 38 s | 40 s | 52 s | 48 s | 63 s |
| Förlorade dalahästar | 1,0 | 1,8 | 1,8 | 10,4 | 0,2 | 6,2 |

Barnet klarar Skogen ungefär lika ofta som Trädgården och Tjärnen. Datorspelaren klättrar aldrig upp på stigarna som leder fel och går därför aldrig i ring. Den som lockas håller emot, och den andra kommer för att ta den i handen, så skogsrået tar sällan en dalahäst.

I mötet 2-2 klarar alla typer det på 16–17 sekunder utan att förlora någon häst, också två barn, som kastar här precis som hos Näcken. Datorspelarna ställer sig var sin sida om henne, så den som står bakom henne alltid har ryggen fri. Det går fortare än mötet med Näcken (34 s), eftersom två datorspelare samarbetar perfekt.

**Frågor till designen:**
- **Är mötet med skogsrået för kort?** För två personer som först ska komma på att den ena måste smyga bakom henne tar det säkert längre. Om det känns för lätt kan hon få fler träffar, eller börja locka också den som står tillsammans med den andra.

*Ändrat 2026-12-10, glidflykten:* datorspelaren tog först maskrosfröna när den gick förbi dem, och kunde sedan inte anfalla väsen. Då förlorade den vana spelaren 1,5 hästar i stället för 1,0 i Skogen, och nybörjaren med medspelare fastnade i 71 körningar i stället för 28. Nu släpper datorspelaren ett frö direkt, och siffrorna är som före fröna. Den som spelar med datorn som medspelare får alltså glida ensam.

### Myren 4-1 och lyktgubbarnas ringdans 4-2 (2026-12-10)

| 4-1 | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| Klarad | 98 % | 98 % | 95 % | 65 % | 78 % | 68 % |

Myren är den svåraste regionen hittills. Tuvorna låg först för glest och för nära stränderna, och datorspelarna stod still och väntade på dem tills ingen klarade banan; nu ligger de jämnt över gölen. Irrblossen hängde först lågt över vattnet och knuffade datorspelarna i; nu hänger de över hoppen.

I ringdansen 4-2 klarar alla typer mötet i alla rundor, på 40–85 sekunder. Datorspelarna läser lyktgubbarnas ansikten perfekt, så om det går att följa rätt ljus med ögonen under dansen är oprövat. Mötet bör provspelas av människor.

**Frågor till designen:**
- **Medspelaren i Myren är svag:** med datorn som medspelare klarar nybörjaren 78 % och barnet 68 %, sämre än två barn tillsammans i andra regioner.

### Berget 5-1 (2026-12-10, siffrorna rättade 2026-12-11)

| 5-1 | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 78 % | 98 % | 93 % |

De vana förlorar 3,3 dalahästar per runda. Commiten som byggde Berget skrev 2,3 och 83 %; de siffrorna var från före en sista rättelse av hur en sten ställs ner.

Datorspelarna kom först inte över klipporna och förlorade 5–7 hästar i grottorna. Nu klättrar de i två raka hopp, först upp på stenen och sedan över kanten, stenarna faller där spelarna stod när det började knaka (så det lönar sig att springa), och grottorna har färre väsen.

**Frågor till designen:**
- **Majken har lite att göra.** Lasse bär stenarna; Majken går mest med. *Löst 2026-12-11 med knuffen och tornet, se nedan.*

### Berget 5-1 med tornet (2026-12-11)

Majken knuffar stenar, och den sista klippan är bytt mot tornet: hällen som öppnar de sista rötterna ligger uppe på en hylla, och dit når Majken bara från en sten som Lasse lyfter med henne på.

| 5-1 | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 99 % | 100 % | 73 % | 100 % | 93 % |
| Tid till nära-fångsten | 56 s | 57 s | 58 s | 78 s | 55 s | 74 s |

Före ändringen tog de vana 103 s och nybörjare med medspelare 116 s. Banan går fortare nu, eftersom datorspelarna hanterade stenarna klumpigt. Ett ↓ väntade ut reaktionstiden i kön, och ett tryck för mycket fick Lasse att lyfta stenen igen eller ställa ner den bakom sig. Nu trycker han en gång och väntar, och han står still innan han ställer ner en sten.

Det kostar mer hästar än förut: de vana förlorar 5,5 per runda (3,3 förut) och barnen 13 (11). "Barnen" klarar banan i 73 % av rundorna, mot 83 % förut. De hinner fler väsen och grottor på kortare tid, och barnen anfaller aldrig.

Majkens datorspelare hoppar över en sten som ligger i vägen i stället för att knuffa den. Vid tornet ställer hon sig på stenen och hoppar när Lasse har burit henne under hällen. Lasse lyfter stenen när hon står på den, och det fungerar likadant om den andra är en person.

### Berget 5-1 med springan (2026-12-11)

Sist i banan står en hög med en springa vid foten. Majkens datorspelare kryper igenom och ställer sig på hällen bakom, och Lasse väntar framför högen.

| 5-1 | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare | lugn + ivrig människa |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 99 % | 100 % | 73 % | 100 % | 93 % | 100 % |
| Tid till nära-fångsten | 58 s | 59 s | 59 s | 80 s | 58 s | 77 s | 74 s |

Springan tar ungefär 1,5 s mer än förut, och andelen klarade rundor är densamma.

### Natten i etapper (2026-12-11)

Varje region har en egen tid för alla sina banor. Provspelningen rapporterar nu "Natten som gick åt" som andel av regionens tid. Summerat över regionens banor:

| Region (tid) | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare |
| --- | --- | --- | --- | --- | --- | --- |
| 1. Trädgården (4 min) | 22 % | 23 % | 25 % | 26 % | 26 % | 30 % |
| 2. Skogen (4 min) | 24 % | 23 % | 24 % | 25 % | 27 % | 33 % |
| 3. Tjärnen (6 min) | 33 % | 36 % | 41 % | 50 % | 38 % | 42 % |
| 4. Myren (5 min) | 31 % | 39 % | 45 % | 44 % | 39 % | 40 % |
| 5. Berget (8 min) | 12 % | 12 % | 12 % | 15 % | 11 % | 15 % |

Datorspelarna är snabbare än människor, så verkliga spelare ligger högre. Tiden ska kännas men inte stoppa; om den blir för snäv för barn kan `REGION_NIGHT_S` i `core/tuning.h` höjas.

**Svårighetskurvan (utvärderingen 2026-12-11):** Skogen 2-1 är svårare för barn (48 %) än Trädgården och Tjärnen, medan mötet med skogsrået efter den är det lättaste i spelet. Myren är svårast, och medspelaren är svagast där.


### Två människolika spelare (2026-12-11)

Två nya spelartyper i `core/bot.c` spelar tillsammans: "lugn människa" som Lasse och "ivrig människa" som Majken. De ska spela mer som människor än de andra datorspelarna:

- **De ser bara bilden.** Väsen, smultron och stenar utanför Mac-versionens bild (den smalaste) finns inte för dem, men en sten de har gått förbi kommer de ihåg.
- **Reaktionstiden varierar** från tryck till tryck: 180–300 ms för den lugna och 140–260 ms för den ivriga. Mot slutet av regionens natt blir de långsammare och missar fler väsen, upp till hälften till.
- **De gör lite fel.** De stannar och hoppar några pixlar fel, och den ivriga mer än den lugna.
- **De kan inte pusslen i förväg.** De förstår stenarna och tornet först när de har läst Tomtens tips; den lugna läser på 2 sekunder, den ivriga skummar på 4. Annars hoppar de mot klippan eller rötterna några gånger (2 respektive 3), tänker efter en stund och förstår sedan. Med 100 frön i Berget lärde de sig 316 gånger av tipset och 83 gånger genom att försöka.
- **De har inget fast avstånd till varandra.** Var tredje till sjunde sekund bestämmer var och en på nytt hur långt före den andra den går innan den väntar (160–520 px).

Allt detta är bara knapptryck, så reglerna är desamma, och samma frö ger samma spel. De andra spelartypernas siffror är oförändrade.

| Bana | Klarad | Tid till nära-fångsten | Förlorade dalahästar | Natten som gick åt |
| --- | --- | --- | --- | --- |
| 1-1 Trädgården | 100 % | 35 s | 1,4 | 15 % |
| 1-2 Jakten över ängen | 100 % | 24 s | 2,7 | 10 % |
| 2-1 Skogen | 100 % | 40 s | 1,7 | 17 % |
| 2-2 Skogsrået | 100 % | 17 s | 0,1 | 7 % |
| 3-1 Tjärnen | 100 % | 42 s | 2,1 | 12 % |
| 3-3 Näcken | 100 % | 36 s | 1,7 | 10 % |
| 4-1 Myren | 84 % | 50 s | 5,5 | 15 % |
| 4-2 Lyktgubbarna | 100 % | 89 s | 0,0 | 30 % |
| 5-1 Berget | 100 % | 69 s | 4,4 | 14 % |

(Färdbanan Bäcken 3-2 klarar alla.) Myren är svårast även för dem: i 17 % av rundorna är dalahästarna slut för båda. I Berget tar de 69 s mot de vanas 56, mest för att de först måste förstå pusslen.

### Bergtrollet 5-2 (2026-12-11)

Mötet framför Bergaporten. Lasse bär kyrkklockan till trollet och ställer ner den framför det, och när trollet vrålar ringer den som står redo på klockan med nyckeln, maskrosens första frö eller pipans ljudvåg. Däremellan hoppar båda över stenblocken och springer undan stenarna som trollets stamp fäller.

| 5-2 | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare | lugn + ivrig människa |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 98 % | 98 % | 100 % | 100 % | 100 % |
| Tid till nära-fångsten | 47 s | 48 s | 48 s | 48 s | 48 s | 48 s | 48 s |
| Förlorade dalahästar | 2,3 | 3,8 | 6,7 | 6,7 | 4,6 | 4,6 | 4,7 |

Tiden är nästan densamma för alla, eftersom trollet bestämmer takten: det vrålar efter en stamp och ett stenblock, och tre ringningar behövs. Nybörjarna och barnen förlorar många dalahästar men klarar sig nästan alltid; i en första version föll stenarna från lägre höjd och blocken rullade fortare, och då klarade barnen 83 %. Mötet tar ungefär en tiondel av Bergets natt. Siffrorna för de andra banorna är oförändrade.

### Gruvvagnen 5-3 (2026-12-11)

En vagn för båda genom vittrornas gångar. Majken lägger om växlarna, Lasse duckar under bjälkarna, båda hoppar över glappen och den som hinner skrämmer bort vittrorna på rälsen. Varje sidospår har ett stulet ljud, men en krasch där kastar vagnen tillbaka till huvudspåret.

| 5-3 | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare | lugn + ivrig människa |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 100 % | 100 % | 100 % | 100 % |
| Tid | 47 s | 48 s | 51 s | 57 s | 50 s | 51 s | 49 s |
| Krascher | 0,6 | 1,6 | 3,5 | 7,9 | 2,8 | 3,6 | 2,2 |
| Stulna ljud av 6 | 5,6 | 4,9 | 3,5 | 1,1 | 5,0 | 4,7 | 3,4 |
| Natten som gick åt | 11 % | 13 % | 18 % | 28 % | 16 % | 18 % | 15 % |

Banan kan inte förloras, men barnen kraschar ofta: de kastar aldrig, så varje vittra på deras spår stoppar vagnen. Målet i planen var 4–5 ljud för de vana och 2–3 för barnen; de vana tar något fler och barnen något färre. De människolika missar mest för att de kastar sent mot vittrorna. Rapporten räknar nu också gruvvagnens krascher; för Bäcken är bara rubriken ändrad, till "Krascher längs färdbanan".

### Kullen 6-1 (2026-12-11)

Fem ljudställen öppnar grindar av gamla stolar. Fiolens står bakom en hög med en springa som bara Majken kryper igenom. Två klippor klättras från en sten, och sakerna rasar i tre raszoner.

| 6-1 | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare | lugn + ivrig människa |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 91 % | 100 % | 100 % | 100 % |
| Tid till nära-fångsten | 47 s | 47 s | 51 s | 59 s | 52 s | 61 s | 54 s |
| Förlorade dalahästar | 1,1 | 2,1 | 1,7 | 10,1 | 1,6 | 6,5 | 1,7 |

Natten på kullen är 6 minuter; de vana använder 13 % av den och barnen 16 %.

Datorspelarna fick lära sig tre saker. Den som anfaller tar väsen nära först och går sedan till ett ljudställe; ett barn, som aldrig anfaller, går ändå, annars väntade det för evigt på en vittra. Ett ljudställe som de gick förbi medan de slogs går de tillbaka till, så länge dess grind ligger framför dem. Lasse väntar inte på en kråka som svävar ovanför innan han hämtar en sten.

Första försöket var för lätt (barnen 95 %, de vana 44 s), och med fler väsen blev det för svårt (barnen 1–25 %). Barnen fastnade när en groda eller en vittra stod mellan en kontrollpunkt och ett ljudställe, eller vid stenen som de behöver till en klippa. Banan har nu sina väsen där de inte stänger vägen.

### Gryningsjakten 6-2 (2026-12-11)

Bilden rullar av sig själv när Mosslurven springer. Den som blir efter knuffas fram av gryningsljuset och tappar en blomma. Banan går inte att förlora.

| 6-2 | van | girig | nybörjare | barn | nybörjare + medspelare | barn + medspelare | lugn + ivrig människa |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 100 % | 100 % | 100 % | 100 % |
| Tid till nära-fångsten | 43 s | 43 s | 45 s | 46 s | 48 s | 48 s | 43 s |
| Stulna ljud | 2,1 | 2,1 | 1,5 | 0 | 0,4 | 0 | 1,6 |
| Sorters blommor kvar | 1,5 | 1,7 | 1,7 | 1,1 | 1,6 | 0,3 | 1,6 |
| Natten som gick åt | 19 % | 19 % | 21 % | 26 % | 23 % | 25 % | 20 % |

Planens mål var 45–50 s, 2–3 snubbel för de vana och 0–1 för barnen. Först fick de vana bara 0,1 ljud. Mosslurven travade lika fort som de springer, så de kom aldrig nära, och elva smällar kostade en femtedel av natten. På kullen travar han nu långsammare, och en smäll kostar 1 % av natten. Blommorna blir få, eftersom gryningsljuset tar en sort varje gång någon blir efter. Barnen blir efter mest. Tillsammans med 6-1 använder barnen ungefär 40 % av kullens 6 minuter, så 6-3 har gott om tid kvar.

De andra tretton banornas siffror är oförändrade.

### Medspelaren som Lasse (2026-12-11)

Provspelningen mäter nu också datorn som Lasse med ett barn som Majken ("medspelare som Lasse, barn som Majken"). Förut mättes medspelaren bara som Majken. Den nya mätningen hittade två ställen där paret fastnade tills gryningen, och båda är rättade i `core/bot.c`:

- **Det djupa vattnet i Tjärnen 3-1:** medspelaren håller sig bakom personen, så Lasse stannade strax före det avstånd där han gör sig redo, och Majken klev ner från hans axlar lika fort som hon klev upp. När hon gick tillbaka till honom gick han också bakåt. Nu går Lasse och väntar vid kanten så fort Majken är nära vattnet, och hon sitter kvar på hans axlar när vattnet är strax framför. Med barn eller nybörjare som Majken klaras banan nu i 100 % mot förut 90–95 %.
- **Stenen i Berget 5-1:** stod Lasse uppe på stenen han skulle lyfta, klev han fram och tillbaka på den. Nu kliver han av den först.

Med medspelaren som Lasse klarar barnet alla banor i 98–100 %, utom Myren 4-1 (76 %) och Berget 5-1 (70 %). Där tar dalahästarna slut, och i spelet börjar man då om vid lyktan. Barnet anfaller aldrig, och medspelaren lämnar väsen framför personen åt personen. Inget par fastnar längre vid ett hinder som kräver två.

### Festen i 6-3 (2026-12-11)

Festen i finalen varar nu 14 s i stället för 8, med midsommarstången och gästerna. Därför tar 6-3 sex sekunder längre: 55,7–60,1 s. Andra banors siffror är oförändrade.

Bergets bonusbana, där taken nu rasar i takt, ger datorspelarna 7,2 smultron per körning mot förut 8,2.

### Finalen i 6-3 (2026-12-11)

I 6-3 räknar provspelningen nu fram till festens slut, så tiden till nära-fångsten blev längre:
- De flesta par tar 49,7 s. Förut tog alla 27,6 s.
- Två barn tar 54,1 s och ett barn med medspelare 52,7 s, eftersom ett barn först bär fram den gåva som ligger närmast.

Natten som går åt i banan blev mindre, 6,3 % av regionens natt mot förut 7,7 %. Det beror på att natten nu står still från det att Mosslurven sätter sig.

Först tog datorspelarna upp gåvor som de bara gick förbi. Därför måste man nu stanna vid en gåva för att ta den, och man kan inte byta gåva medan man bär en.

### Marans drömbana (2026-12-11)

Drömmen ingår inte i provspelningens rapport. Jag körde två datorspelare genom drömmen i varje plattformsbana där Maran kan komma, 30 körningar var. Siffrorna visar hur ofta de kom fram till banans början:

| Bana | Två vana | Nybörjare + van | Två barn | Tid för de vana |
| --- | --- | --- | --- | --- |
| Trädgården 1-1 | 100 % | 33 % | 23 % | 27 s |
| Skogen 2-1 | 100 % | 33 % | 23 % | 28 s |
| Tjärnen 3-1 | 100 % | 50 % | 46 % | 29 s |
| Myren 4-1 | 100 % | 93 % | 86 % | 36 s |
| Berget 5-1 | 100 % | 33 % | 23 % | 28 s |
| Kullen 6-1 | 100 % | 33 % | 20 % | 33 s |

- Nybörjarna och barnen stannar ibland upp, som människor gör, och då hinner Mosslurven ifatt. Att han springer 140 px/s i stället för 150 ändrade inget.
- I Myren och Tjärnen är det lättare, eftersom han stannar vid vattnet.
- Först kom ingen fram i Tjärnen. Bladen sjönk i fel ordning för den som gick åt andra hållet, och den som ramlade i vattnet knuffades bakåt in i honom.

De 18 vanliga banornas siffror är oförändrade.

### Bonusbanorna (2026-12-11)

Bonusbanorna ingår inte i provspelningens rapport. Jag körde dem med två datorspelare, 40 körningar var, en vuxen och ett barn eller två vuxna. Siffrorna är smultron som de fick behålla per minut:

| Bonusbana | Smultron | Hela omgångar |
| --- | --- | --- |
| Trädgården | 14,5 | 2,8 |
| Skogen | 17,6 | 0,3 |
| Tjärnen | 10,1 | 1,4 |
| Myren | 8,8 | 0,0 |
| Berget | 8,2 | 0,3 |
| Kullen | 10,7 | 2,6 |

I Skogen, Myren och Berget hinner de sällan plocka en hel omgång. Datorspelarna glider inte upp i grantopparna i bonusbanan, går inte ut på gungflyna efter smultron och bygger inga trappor av stenar. Utan gränsen på 20 s per omgång fastnade de på ett smultron som de inte kunde nå. I Tjärnen gick datorspelarna först rakt i vattnet och slogs hela tiden av en groda vid startplatsen. Nu tar de sig över gölen åt höger, runt loopen. Kullen gav först 49 smultron, så flera av dem ligger nu på höga hyllplan.

De 18 vanliga banornas siffror är oförändrade.

### Ritten på bäckahästen 4-2 (2026-12-11)

Alla sju sorters spelare klarar ritten på 44–46 s, utan att förlora en häst. De vana använder 31 % av Myrens natt och barnen 30–33 %, mest för att de ramlar i gölarna. Först gick datorspelarna förbi hästen, eftersom de aldrig hade lärt sig sitta upp. Nu går de fram till den och hoppar upp, och efter en göl väntar de där den kommer upp.

Med 5 minuter använde den lugna och den ivriga människan 73 % av Myrens natt i 4-1, 4-2 och 4-3. Det är mer än två tredjedelar, så Myren har nu 6 minuter (beslut 15). Med 6 minuter använder de 63 % och barnen omkring 65 %. Andelen klarade körningar i 4-1 och 4-3 är oförändrad.

### Glidflykten 2-2 (2026-12-11)

Alla sju sorters spelare klarar glidflykten. De tar omkring 50 s och plockar 5,8–6,3 av 7 sorters blommor. Natten de använder är 33–35 % av Skogens 240 s: 21 % är banans egen tid, och resten är knuffar från marken, mest efter att kråkorna har slagit ner dem. Barnen använder omkring 60 % av natten i hela Skogen.

Första versionen visade att datorspelarna gick längs marken under träden. Därför stänger granstammarna nu marken. Den visade också att skogsrået kunde hålla Lasse mot en stam för alltid när Majken satt på hans axlar, och det är rättat. De andra banornas siffror är oförändrade, också i 2-1 och 2-3.

### Skottkärran 1-2 (2026-12-11)

Alla sju sorters spelare klarar skottkärran. De vana tar alla tre ljuden på 35,0 s utan att krascha. Barnen tar 36,4 s och använder 17 % av Trädgårdens natt. Med 1-1 och jakten, som nu är 1-3, använder barnen ungefär 45 % av natten. Den lugna och ivriga människan tar 2,25 ljud. Banan är lätt, som en första färdbana ska vara.

Banorna efter den har flyttats ett steg i rapporten (Bana 3 är jakten), men deras siffror är oförändrade.

### Mot soluppgången 6-3 (2026-12-11)

Alla sju sorters spelare klarar fångsten på 27,6 s, utan att förlora en häst, och använder 7,7 % av natten. Siffrorna är exakt desamma för alla. Datorspelarna har här samma enkla roller oavsett sort: den som är närmast hans hög ställer sig vid den, och den andra väntar där han kommer att springa. Ingen av dem gör de misstag som människor gör. Första gången står Lasse lite för långt till höger, och då springer Mosslurven åt fel håll. Planen sa 30–60 s och att alla ska klara den.

Med 6-1 och 6-2 använder barnen ungefär halva kullens 6 minuter.

De andra banornas siffror är oförändrade.

### Med telefonen som handkontroll (2026-12-12)

Rapporten kördes med 60 frön, en gång med tangentbord och en gång med telefon (`PLAYTEST_PHONE`). Siffrorna är andelen klarade körningar, i ordningen tangentbord / telefon utan snedpilar / telefon med snedpilar:

| Bana | van | lugn + ivrig människa | nybörjare + medspelare | litet barn + medspelare | lugn människa + litet barn |
| --- | --- | --- | --- | --- | --- |
| 3-4 | 100 / 100 / 100 | 100 / 100 / 100 | 100 / 100 / 100 | 100 / 92 / 92 | 97 / 75 / 75 |
| 4-1 | 100 / 97 / 100 | 100 / 95 / 100 | 97 / 93 / 93 | 78 / 70 / 75 | 87 / 85 / 83 |
| 5-1 | 100 / 0 / 0 | 100 / 0 / 30 | 98 / 98 / 100 | 83 / 17 / 13 | 100 / 0 / 20 |
| 5-2 | 100 / 0 / 0 | 100 / 0 / 0 | 100 / 100 / 100 | 100 / 100 / 100 | 100 / 0 / 0 |
| 5-3 | 100 / 92 / 85 | 98 / 65 / 62 | 100 / 97 / 80 | 98 / 88 / 53 | 68 / 63 / 47 |
| 6-1 | 100 / 0 / 0 | 100 / 0 / 95 | 100 / 0 / 0 | 100 / 10 / 3 | 100 / 0 / 95 |

Övriga banor klaras lika ofta med telefon som med tangentbord.

- **Springan under grinden (5-1, 6-1).** Majken kryper in med ↓ och → samtidigt. Båda ligger under vänster tumme, så utan snedpilar går det inte alls. Därför fick telefonsidan ↙ och ↘. Med dem klarar två människor 6-1 i 95 % av körningarna och 5-1 i 20–30 %, men de vana datorspelarna och små barn klarar sig fortfarande inte. Datorspelarna styr inte snedpilarna så som en människa skulle göra, så siffrorna med snedpilar är osäkra. Det behöver provas med riktiga telefoner.
- **5-2 med telefon.** Majken pendlar fram och tillbaka på en avsats där hon ska stanna, och Lasse väntar på henne. Varken fördröjningen eller det kortaste trycket gör skillnad. Det är tummens tid att byta riktning som får datorspelaren att springa förbi. En människa rättar troligen till det, så det är mer datorspelarens svaghet än banans.
- **3-4 och 5-3** blir svårare för de långsamma spelarna, med upp till 20–30 procentenheter.
- **Första körningen gav 0 % på 1-1**, men det var ett fel i modellen. Datorspelaren trycker ↓ i ett enda steg (20 ms) för att glida under staketet, och tummen hann inte fram. En människa håller ↓ en stund, så nu kommer trycket fram när tummen väl är där.

**Hela spelet, 60 frön per typ (2026-12-12):** inga krascher, och alla banor gick att klara. Det svagaste:
- Barnet ensamt klarar 1-1, 2-1 och 4-1 bara i 50–62 % av körningarna.
- De vuxna datorspelarna stannar en stund vid den första stenen i Berget 5-1, strax före grinden.
- Barnet fastnar ofta i Berget, i bana 14.

Provspelningen gick inte igenom julläget. Julen ändrar bara bilder, ljud och ord, och kärnan spelar likadant.

## De tre paren (2026-12-12)

Efter att Lillasyster Stina kom till (se [PLAN_STINA.md](planer/PLAN_STINA.md)) provspelades varje par med 60 frön. Siffrorna är andelen körningar som klarade banan, efter rättelserna av datorspelaren som gjordes då:

| Par | Klarade |
| --- | --- |
| Lasse + Majken | 99,5 % |
| Lasse + Stina | 99,2 % |
| Majken + Stina | 95,6 % |

- De vana datorspelarna klarar varje bana med Lasse + Stina. Med Majken + Stina missar de två gånger av 60 i bana 14 och en gång i bana 16.
- Svagast är två barn med Majken + Stina, 33–75 % på banorna 1, 4, 7, 10, 11, 14, 15 och 18. Det är två små barn utan Lasse, som ingen blockerar väsen åt.
- Ett litet barn som Lasse står länge vid stenen i bana 14 och försöker lyfta den, lika med Majken som med Stina. Med Stina hinner paret då oftare inte fram före gryningen (41 %).
- Rättelserna: datorspelaren räknar Stinas pipa som ett vapen på håll, som slangbellan (`RANGED` i `core/bot.c`). Den som hoppar kort tar sats mot trollets stenblock, eller hoppar stående i tid efter sin reaktionstid. Stina hoppar över Näckens höga toner i stället för att vissla mot dem.

## Modigt läge (2026-12-16)

`msnt_campaign <frö> <par> 1` spelar hela jakten i modigt läge och räknar stickorna och de tomma askarna per region. Fem frön för vart och ett av de tre paren:

| Par | Klarade jakten | Stickor som gick åt | Tomma askar |
| --- | --- | --- | --- |
| Två vana | 5 av 5 | 0 | 0 |
| Barn + medspelare | 5 av 5 | 0 | 0 |
| Medspelare + barn | 5 av 5 | 0 | 0 |

Datorspelarna förlorar aldrig alla hästar på en gång under en hel jakt, inte ens barnet, så provet säger inget om hur många stickor en människa behöver. Det visar att jakten går igenom i modigt läge och att sparningen läses tillbaka vid varje sida. Två gånger hittade medspelare + barn en hemlig speldosa och fick en fjärde sticka. Antalet stickor (`BRAVE_MATCHES`, tre) bör provas av människor.

## Drömbron (2026-12-16)

I modigt läge kommer man bara över höljet i Myren 4-1 genom Maran ([planer/PLAN_DROMBRON.md](planer/PLAN_DROMBRON.md)). Datorspelarna stannar på kanten före ett hölje utan bro och står stilla tills Maran kommer, utom när ett väsen är nära (`holje_wait` i `core/bot.c`). I drömmen springer de som vanligt. `msnt_campaign <frö> <par> 1` skriver nu också om bron lades och hur många drömmar det blev i banan med höljet. Fem frön för vart och ett av de tre paren:

| Par | Klarade jakten | Bron lagd | Drömmar vid höljet | Stickor som gick åt |
| --- | --- | --- | --- | --- |
| Två vana | 5 av 5 | 5 av 5 | 5 | 0 |
| Barn + medspelare | 5 av 5 | 5 av 5 | 6 | 0 |
| Medspelare + barn | 5 av 5 | 5 av 5 | 5 | 0 |

En gång (frö 2, barn + medspelare) blev de tagna i drömmen, och Maran kom igen. Provspelningen står själv stilla en gång per region, och i 4-1 räcker det ofta till drömmen. Med det stillastående bortplockat i Myren (en tillfällig ändring, inte incheckad) klarade alla 15 jakten ändå, eftersom datorspelarna väntade vid höljet. I det vanliga läget är provspelningen, buggjakten (`msnt_fuzz`) och `msnt_campaign` utan modigt läge oförändrade, tecken för tecken.

## Tre spelare (2026-12-16)

Lasse, Majken och Stina spelar hela jakten tillsammans ([planer/PLAN_TRE.md](planer/PLAN_TRE.md), fas 9). `CAMPAIGN_PAIR=3 CAMPAIGN_TRIO=abc msnt_campaign <frö> 0` ger varje plats en spelartyp: v van, n nybörjare, b barn. Lasse har den första platsen, Majken den andra och Stina den tredje. Alla tio blandningar spelade med fem frön var:

| Lasse, Majken, Stina | Klarade jakten | Minuter (medel, lägst–högst) | Gryningar | Game over | Bonusbanor (medel) | Stämmor (medel) |
| --- | --- | --- | --- | --- | --- | --- |
| van, van, van | 5 av 5 | 19 (19–20) | 0 | 0 | 2,8 | 13,2 |
| van, van, nybörjare | 5 av 5 | 20 (19–21) | 0 | 0 | 3,8 | 10,0 |
| van, van, barn | 5 av 5 | 20 (19–21) | 0 | 0 | 3,8 | 12,4 |
| van, nybörjare, nybörjare | 5 av 5 | 23 (20–30) | 2 | 0 | 4,2 | 13,0 |
| van, nybörjare, barn | 5 av 5 | 24 (20–30) | 2 | 0 | 4,8 | 13,4 |
| van, barn, barn | 5 av 5 | 23 (22–23) | 0 | 0 | 5,2 | 13,6 |
| nybörjare, nybörjare, nybörjare | 5 av 5 | 23 (20–29) | 1 | 0 | 4,2 | 8,4 |
| nybörjare, nybörjare, barn | 5 av 5 | 22 (20–26) | 1 | 0 | 4,4 | 10,0 |
| nybörjare, barn, barn | 5 av 5 | 23 (23–24) | 0 | 0 | 5,0 | 11,4 |
| barn, barn, barn | 5 av 5 | 23 (22–26) | 0 | 0 | 4,8 | 10,8 |

Alla 50 körningar nådde slutet utan problem, och sparningen läste tillbaka likadant vid varje sida. Två vana (paret Lasse och Majken) tar 20–21 minuter med samma frön, utan gryningar och game over. Trion är alltså lika snabb som paret när alla är vana, och tar några minuter längre med nybörjare och barn. Det är ett familjeläge, som planen sa: tre har det inte svårare.

I modigt läge (frö 1–3, med van, van, van; van, nybörjare, barn; tre nybörjare och tre barn) klarade alla tolv jakten. De hade högst två gryningar, aldrig game over, och drömbron lades varje gång.

Provspelningen per bana med trion (`PLAYTEST_PAIR=3 msnt_playtest`) finns i [planer/PLAN_TRE.md](planer/PLAN_TRE.md), fas 5.

### Buggjakt med trion (2026-12-16)

- **Sanerarna** (`-fsanitize=address,undefined`) på proven, buggjakten med trion (920 körningar) och hela jakten: inga fel i spelet. Drömbronsprovet läste vatten nummer -1 i vanligt läge, där höljet inte är något hölje. Provet tar nu höljets vatten från kartan.
- **Gångarna i berget (5-2):** den som kommit genom en grind nere på golvet gick tillbaka mot trappan när den som gått uppe kommit ner vid slutet, och stod fast vid den stängda grinden. Rättat i `split_work` (`core/bot.c`), bara för trion. Nu klarar trion banan i alla blandningar.
- **Människolika trior** (`CAMPAIGN_TRIO` med h lugn människa, s litet barn, i ivrig människa), nio blandningar × fem frön: alla 45 nådde slutet utan problem. Tre små barn eller ett litet barn med två medspelare får gryningar. Det beror på att ett litet barn som Lasse har svårt att slå loss den fastkilade stenen i 5-1, vilket det har i paret också.
- **Webben:** alla 20 banor startade med trion utan skriptfel. Nätspel i två fönster över reläet gav samma spel på båda sidorna. När den andra försvann tog datorn över Majken efter 55 sekunder, och alla tre spelade vidare.

## En attack per figur (2026-12-16)

Sedan 77cb165 har varje figur en attack: Lasse nyckeln, Majken maskrosen och Stina sälgpipan ([FIGURER.md](FIGURER.md)). `msnt_playtest 30` med varje par, före och efter (paren finns kvar i provspelningen, fast webben alltid spelar trion):

| Par | Klarade banor före → efter | Game over | Förlorade dalahästar (summa av medelvärdena) |
| --- | --- | --- | --- |
| Lasse + Majken | 5980 → 5976 | 19 → 21 | 248 → 277 |
| Lasse + Stina | 5966 → 5966 | 16 → 15 | 275 → 261 |
| Majken + Stina | 5894 → 5898 | 105 → 101 | 475 → 469 |

Lasse + Majken förlorar ungefär 12 % fler dalahästar, eftersom magplasket och glidtacklingen inte längre skrämmer väsen. Det som blev svårare är Näcken (bana 10). Grodkören på stranden bakom holmen är ungefär 390 px bort, och maskrosen når bara cirka 200 px, så Majken kan inte längre tysta den från holmen. Då spelar Näcken ibland ett varv till innan kören tröttnar av sig själv. På bana 10 klarar lugn människa som Majken med litet barn som Stina 40 % mot 70 % förut, lugn människa som Lasse med litet barn som Majken 63 % mot 73 %, och två barn 87 % mot 100 % (Lasse + Majken) och 67 % mot 77 % (Majken + Stina). Rättelserna i `core/bot.c`: datorspelaren vänder sig bara mot kören när den når fram (`choir_in_reach`), och maskrosens första frö blåser bort alla toner det passerar.

Därefter flyttades grodkören 40 px närmare vattnet (`NACK_FROG_X` i `core/tuning.h`), så att Majkens maskros når den närmaste grodan från holmens kant. Bana 10 efter det, med 30 körningar: lugn människa som Majken med litet barn som Stina 60 % (före en attack per figur 70 %), lugn människa som Lasse med litet barn som Majken 83 % (73 %), två barn 100 % (Lasse + Majken) och 87 % (Majken + Stina, 77 %). Trion klarar lika många banor som innan (5991 av 6000). De körningar som inte klaras slutar i game over, inte i att någon fastnar: andhämtningen räknas alltid ner.

Två klipp i trailern "Välj två" spelades annorlunda av datorn och har nu manus med knapptryck: Majken upp på pappas axlar (klipp 0) och Stinas pipa mot irrbloss (klipp 5).

## Datorns hjälp (2026-12-16)

Tomtens nya fråga om hur mycket datorn hjälper till ([SPELA.md](SPELA.md)) har tre svar. `msnt_playtest` mäter dem med ett litet barn som Lasse och datorn som de andra (`BOT_SHY` "bakom", `BOT_COMPANION` "medspelare" och `BOT_EXPERIENCED` "van"), 30 körningar per bana:

| Datorn | Klarade banor, par | Tid till nära-fångsten, summa | Klarade banor, trio | Tid, trio |
| --- | --- | --- | --- | --- |
| går bakom | 598 av 600 | 1491 s | 598 av 600 | 1416 s |
| hjälper till | 596 av 600 | 1335 s | 598 av 600 | 1078 s |
| visar vägen | 596 av 600 | 1029 s | 599 av 600 | 1033 s |

Barnet får alltså mest att göra själv när datorn går bakom, och ändå klarar det banorna. Först klarade det bara bana 14 i 7 av 30 körningar med trion, eftersom datorn höll sig längre bakom, inte tog smultron när den var skadad och väntade för länge vid den fastkilade stenen. Nu följer den på samma avstånd som medspelaren, tar smultron och hjälper till när mer än hälften av regionens natt har gått (`SHY_NIGHT`).

## Den fastkilade stenen med ett litet barn som Lasse (2026-12-16)

Provspelningen av hela kampanjen med trion visade att ett litet barn som Lasse med två datorspelare ofta inte kom igenom Berget före gryningen. Bara Lasses magplask lossade den fastkilade stenen i bana 14, och barnet behövde ibland hela regionens natt där. Sedan en attack per figur skrämmer magplasket inga väsen, och det blev värre: åtta kampanjer (`CAMPAIGN_TRIO=smm`) fick 48 gryningar mot 30 förut, och den längsta tog 154 minuter.

Nu lossar Majkens glidtackling stenen också med Lasse med, när någon har varit vid den i 20 sekunder (`STONE_HELP_TICKS`, `stone_t.stuck_t`), och datorn som spelar Majken gör det (`unstick_work` i `core/bot.c`). Samma åtta kampanjer får 8 gryningar och tar 24–40 minuter. Tre kampanjer med den försiktiga datorn (`skk`) får 2 gryningar mot 18. I `msnt_playtest` klarar ett litet barn som Lasse med medspelaren bana 14 på 115 s mot 160 med trion, och inget annat blev sämre.

## Efter den tredje buggjakten (2026-12-22)

Rättelserna efter den tredje buggjakten rör datorspelaren i gruvvagnen, bubblans skyddstid, blås- och glidräknarna och en del annat som ändrar hur banorna spelas, så hela provspelningen kördes om: `msnt_playtest 200`, och `PLAYTEST_PAIR=1`, `2` och `3` med 200 frön var. Det är 48 000 körningar per uppsättning (20 banor × 12 spelartyper × 200 frön). Alla fyra slutade med status 0, alltså klarar de vana spelarna varje bana minst 80 % av gångerna.

| Uppsättning | Klarade | Vana | Nybörjare | Barn | Game over (alla typer) | Gryningar (alla typer) |
| --- | --- | --- | --- | --- | --- | --- |
| Lasse + Majken | 99,82 % | 100 % | 100 % | 99,53 % | 66 | 19 |
| Lasse + Stina | 99,48 % | 100 % | 99,97 % | 99,28 % | 77 | 173 |
| Majken + Stina | 98,41 % | 99,95 % | 99,80 % | 91,95 % | 690 | 74 |
| Trion | 99,93 % | 100 % | 99,67 % | 99,75 % | 8 | 24 |

- **Trion klarar sig bäst**, och ingen spelartyp hamnar under 90 % i någon bana. Nybörjarnas och barnens missar där är gryningar (13 och 7 av 4 000), inte game over.
- **Lasse + Majken:** en enda rad under 90 %: en lugn människa som Lasse med ett litet barn som Majken i bana 16 (5-2), 80 %, nästan allt game over (39 av 200).
- **Lasse + Stina:** ett litet barn som Lasse hinner ofta inte förbi stenen i bana 14 (5-1) före gryningen: 48 % med medspelaren som Stina (104 gryningar av 200) och 75 % med en som håller sig bakom. Det är samma svaghet som 2026-12-12 (41 % med 60 frön) och 2026-12-16, och den enda raden i listan *Svårast för små barn*. Med en förälder som Lasse klarar barnet banan varje gång.
- **Majken + Stina** är fortfarande det svåraste paret. Två barn klarar 68–84 % i banorna 1, 4, 7, 10, 11 och 14, och det är game over, inte gryning: ingen blockerar väsen åt dem. De vana missar två körningar av 4 000.
- **Gruvvagnen (bana 17, 5-3)**, där datorstyrda Majken och Stina nu duckar och Lasse ställer växlarna, klaras av trion 200 gånger av 200 med alla tolv spelartyperna, och av paret Lasse + Majken likaså.

Siffrorna är från bygget med commit b3a81c5 (den ändrar bara pausmenyns rad *Läs sidan igen*, som datorspelarna aldrig väljer). Samtidigt gick `core_tests` (377 prov) igenom, och självtestets 130 kontrollsummor var lika i det nativa bygget och i WebAssembly.
