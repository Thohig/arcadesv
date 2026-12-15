# Prompter till Claude Code: spår från GitHub-ämnet platformer-game

Sju prompter, en per spår. De är skrivna för att köras en i taget i `~/code/arcadesv`, i ordningen nedan. Spår 1 ändrar fysiken som allt annat vilar på, och spår 3 gör det billigare att bygga väsendena i spår 4–6.

Spår 1 är en riktig ändring. Spår 2–6 börjar med ett förslag som du godkänner innan någon kod skrivs, eftersom de rör designen. Spår 7 är bara en jämförelse.

Alla prompter utgår från samma regler, som står i README: kärnan i C99 med 16.16 fixpunkt, 50 steg/s, inga flyttal och bit för bit samma resultat på webben, i SDL och på PowerPC.

---

## 1. Coyote time och hoppbuffring

```
Jag vill att hoppen i Midsommarnattens tjuv ska kännas mer förlåtande. Lägg till "coyote time" och hoppbuffring i core/physics.c.

Bakgrund: i body_step() går ett hopp bara igenom om want_jump och b->ground är sanna i samma steg. Den som trycker ett steg för sent efter en kant, eller ett par steg för tidigt före en landning, får inget hopp. Kärnan kör 50 steg/s med 16.16 fixpunkt.

Gör så här:

1. Coyote time: en figur ska kunna hoppa upp till COYOTE_STEPS steg efter att den har lämnat marken, plattformen eller näckrosbladet utan att hoppa. Räknaren nollställs när den hoppar, så att den inte kan dubbelhoppa.
2. Hoppbuffring: ett hopp som trycks upp till JUMP_BUFFER_STEPS steg före en landning ska göras när figuren landar.
3. Lägg konstanterna i core/tuning.h bredvid de andra. Börja med 4 steg (80 ms) för båda och skriv i en kommentar vad de betyder i millisekunder.
4. Lägg räknarna i body_t i core/game.h.

Ta reda på detta innan du skriver kod:
- Är want_jump ett nytt tryck eller en hållen knapp? Bufferten får bara ta emot nya tryck, annars studsar en figur som håller in hoppknappen. Läs hur want_jump räknas fram och fråga mig om du är osäker.
- Vem anropar body_step? Bara Lasse och Majken ska få det nya beteendet. Mosslurvens gummibandsjakt och datorspelaren (core/bot.c) ska inte ändras utan att du säger till. Om datorspelaren använder samma väg, berätta hur den påverkas.
- Kolla specialfallen: att sitta på Lasses axlar, att hoppa av Bäckahästen (b->coast), att vada och att sjunka med näckrosbladen. Ett buffrat hopp får inte utlösas när figuren landar på hästen eller sätter sig på axlarna.

Determinismen måste hålla:
- Bara heltal och fixpunkt, inga flyttal, inget som beror på bildfrekvensen.
- core_selftest kommer att ge nya kontrollsummor. Det är väntat. Uppdatera de förväntade värdena och kör alla tester. Bekräfta att webben (node tools/prov/web_selftest.mjs) och den vanliga versionen ger samma utskrift. Ändra inte i CI-flödet.
- msnt_bench-summorna gäller bara bilden. Om de också ändras, säg till.

Tester: lägg till fall i tests/test_core.c (eller där fysiken redan testas). Hopp 1, 4 och 5 steg efter en kant, buffrat hopp 1, 4 och 5 steg före landning, och att ingen kan dubbelhoppa.

Kör sedan provspelningen (./build/msnt_playtest 200 rapport.md) före och efter. Berätta om datorspelarna klarar banorna oftare eller mer sällan.

Uppdatera README eller docs/planer/PLAN_SPELET.md med en mening om ändringen, i samma stil som dokumentet.

Jag vill granska ändringen innan den committas, så commita inte.
```

---

## 2. Glidflykt under maskrosfröet (Skogen)

```
Designdokumentet tänker sig en färdbana i Skogen med "glidflykt under ett jättelikt maskrosfrö mellan trädtopparna". Enligt beslut 4 i docs/planer/PLAN_SPELET.md väntar Skogens färdbana till senare. Jag vill undersöka om glidningen kan bli en rörelse redan nu, i Skogens plattformsbana.

Inspiration: i snabbspelsplattformsspelet antcopter (github.com/edubart/antcopter) glider man om man håller hoppknappen i luften. Spelet har ingen angiven licens, så låna inte kod, bara idén.

Skriv INGEN kod än. Läs först core/physics.c, core/tuning.h, core/actors.c och avsnitten om Skogen och Majkens maskrosblås i docs/, och ge mig sedan ett kort förslag (högst en skärm) som svarar på:

1. Hur får man glidningen? Alternativ: ett maskrosfrö man plockar upp och bär en stund, glidning för Majken alltid, eller bara på vissa ställen på banan. Rekommendera ett.
2. Hur samspelar den med Majkens maskrosblås (↓ + Enter), som redan finns? Ska de hänga ihop, eller blir det förvirrande?
3. Fysiken i fixpunkt: högsta fallfart under glidning, och eventuell vind uppåt på vissa ställen. Ge värdena i px/s och i enheter per steg.
4. Vad behöver banformatet (docs/LEVEL_FORMAT.md, tools/banor/build_level.py) för att placera frön eller vindar?
5. Vad behöver ritas, i prototypens SVG-stil, och vad kostar det på en 601 (docs/PRESTANDA.md)?
6. Kan samma kod bära den senare färdbanan, eller blir den helt egen som core/ride.c?

Vänta på mitt svar innan du bygger något.
```

---

## 3. Väsendenas beteende som data

```
13 av 18 banor saknas, och med dem flera nya väsen: skogsrået, irrbloss, bergtrollet och fler vittror. Jag vill veta om vi kan göra väsendena billigare att lägga till genom att beskriva deras beteende i en tabell i stället för i kod för varje väsen.

Inspiration: Pekka Kana 2 (github.com/SaturninTheAlien/pk2_greta) beskriver sina figurer i prototypfiler (.spr2) som görs i en separat editor. SuperTux har ett liknande upplägg med sina "badguys". Licenserna är oklara eller GPL, så läs för idéernas skull och kopiera ingen kod.

Skriv INGEN kod än. Gör så här:

1. Läs core/actors.c, core/game.h, core/tuning.h och hur vittror, grodor och kråkor är byggda nu. Beskriv kort vad de har gemensamt och vad som skiljer dem.
2. Gå igenom de väsen som står kvar i docs/planer/PLAN_SPELET.md och designdokumentet. För var och en: vad kan uttryckas med gemensamma byggstenar (gå, hoppa, flyga i mönster, vända vid kant, reagera på stål, följa en spelare), och vad är unikt?
3. Föreslå en tabell i C (const-data i kärnan, inte en fil som läses vid körning) och vilka byggstenar som behövs. Visa hur en vittra och en kråka skulle se ut i den.
4. Säg ärligt om det lönar sig. Om de flesta nya väsen ändå är unika (skogsrået som lockar bort en spelare, irrblossen som leder fel) kanske det inte gör det.
5. Vilka risker finns för determinismen och för selftestets kontrollsummor om vittror och kråkor flyttas över?

Ge mig förslaget, högst två skärmar, och vänta på mitt svar.
```

---

## 4. Stenar som Lasse lyfter och kastar (Berget)

```
Berget ska ha "stenar som Lasse lyfter" och vittrornas gångar som rasar om man stör (docs/planer/PLAN_SPELET.md och designdokumentet). Det finns inte i kärnan än. Jag vill ha ett förslag på hur stenarna ska fungera, med pussel som utgår från dem.

Inspiration: tiny_crate (github.com/HarmonyHoney/tiny_crate), ett pusselplattformsspel byggt kring att kasta lådor. Det har Unlicense, så idéer och bandesign får lånas fritt. Det är skrivet i Godot, så koden passar inte rakt in. Spela det gärna eller läs banorna om du kan, och sammanfatta vilka sorters pussel lådorna ger.

Skriv INGEN kod än. Ge mig ett förslag som svarar på:

1. Rörelsen: hur lyfter, bär, ställer ner och kastar Lasse en sten med de tangenter som finns (se Kontroller i README)? Krockar det med stålnyckeln, magplasket eller med att bära Majken på axlarna?
2. Vad kan Majken göra med en sten? Hon är liten och kan inte lyfta den, men kanske stå på den eller knuffa den?
3. Pussel: fem konkreta idéer för Bergets plattformsbana, där minst två kräver att båda spelarna hjälps åt. Koppla minst en till att gångarna rasar.
4. Fysiken i fixpunkt: en sten som faller, landar, kan stås på och kan träffa väsen. Hur passar den in bland body_t, plattformarna och stockarna?
5. Banformatet: vad behövs i docs/LEVEL_FORMAT.md och tools/banor/build_level.py?
6. Datorspelaren i core/bot.c: kan den hantera stenar, eller behöver pusslen gå att klara även om den inte gör det?

Vänta på mitt svar innan du bygger något.
```

---

## 5. Bonusbanorna

```
Varje region ska ha en bonusbana som öppnas med en hel bukett av de sju blommorna (docs/planer/PLAN_SPELET.md). Enligt beslut 4 kommer de efter att spelet går att spela igenom, men jag vill ha en idé om formen nu, så att banformatet och spelflödet inte stänger dörren.

Inspiration: CandyWrapper (github.com/HarmonyHoney/CandyWrapper), ett arkadplattformsspel som går runt i en loop på en skärm. Kontrollera licensen innan du lånar något mer än idén.

Skriv INGEN kod än. Föreslå:

1. En gemensam form för alla sex bonusbanor: en skärm, kort, lätt att spela om. Hur lång tid, vad samlar man, hur slutar den, och vad vinner man (extraliv enligt designdokumentet, något mer)?
2. En idé per region som knyter an till regionens väsen och mekanik. Håll varje idé på två rader.
3. Var bonusbanan hamnar i spelflödet i core/campaign.c, och hur den sparas med framstegen.
4. Om skärmen ska loopa, alltså att man går ut till höger och kommer in till vänster: vad kräver det av kameran, fysiken och ritningen? Billigt eller dyrt på en 601?
5. Tävlingsläget i designdokumentet (den som plockar flest blommor vinner sagoboksidan). Passar bonusbanorna för det?

Högst två skärmar. Vänta på mitt svar.
```

---

## 6. Maran och baklängesvärlden

```
Designdokumentet har en hemlig drömbana: står spelarna stilla för länge rider Maran in dem i en baklängesvärld. Den kommer sist enligt beslut 4, men jag vill spåna om vad "baklängesvärld" kan betyda i spelet.

Inspiration: ROTA (github.com/HarmonyHoney/ROTA), ett pusselplattformsspel där man böjer tyngdkraften. Kontrollera licensen innan du lånar något mer än idén.

Skriv INGEN kod än. Ge mig tre olika tolkningar av baklängesvärlden, till exempel upp och ner, spegelvänd, tiden baklänges, eller att Mosslurven jagar spelarna i stället. För var och en:

1. Hur känns den att spela, i tre meningar?
2. Vad kräver den av kärnan? Kan det göras som en flagga som vänder tyngdkraften eller x-led i body_step, eller blir det ett eget läge?
3. Vad kräver den av ritningen på Mac och på webben? Kan bilderna vändas när de ritas, eller behövs nya?
4. Hur upptäcks "stilla för länge" utan att det utlöses när någon bara läser Tomtens tips eller väntar på den andra spelaren?
5. Ungefär hur mycket arbete: litet, medel eller stort.

Rekommendera en och säg varför. Vänta på mitt svar.
```

---

## 7. Jämförelse med trifle-psychotic

```
trifle-psychotic (github.com/jan-orzechowski/trifle-psychotic) är det repo som liknar vårt mest: ett plattformsspel i C99 med SDL2, Tiled-banor (.tmx) och en webbversion med Emscripten. Koden har zlib-licens, men banorna är CC BY-NC-SA och får inte användas.

Det här är bara en jämförelse. Ändra inga filer.

1. Klona repot till en tillfällig mapp utanför vårt projekt och läs deras ARCHITECTURE.md och koden för kollisioner, kameran och hur banorna läses in.
2. Jämför med vår kärna: core/physics.c, core/level.c, core/game.c, tools/banor/build_level.py och docs/LEVEL_FORMAT.md.
3. Lista högst fem saker de gör som vi kunde ha nytta av, var och en med: vad det är, var det finns hos dem, var det skulle hamna hos oss, och om det går att göra utan flyttal och utan att determinismen eller kontrollsummorna påverkas.
4. Lista också det vi redan gör bättre, så att vi inte byter åt fel håll.
5. Notera sådant i deras kod som är bundet till Windows, flyttal eller SDL och därför inte passar oss.

Svara med en kort rapport, högst två skärmar. Om något på listan är värt att bygga skriver jag en egen prompt för det.
```
