# Tre spelare

Plan 2026-12-16. **Fas 1–10 byggda** (se *Så blev det* sist). Frågorna är obesvarade, och förslagen i dem gäller tills något annat sägs.

## Sammanfattning

Lasse, Majken och Stina spelar jakten tillsammans, alla tre fullt ut och jämlika. I sagoboken får frågan *Vilka smyger ut?* ett fjärde svar: *alla tre*. Paren finns kvar som i dag.

Det här är den största ändringen hittills. Kärnan är byggd för två: `NUM_PLAYERS` är 2 och används på cirka 250 ställen, och 25 filer i `core/` räknar med "den andra" (`players[1 - k]`). Många mekaniker bygger på att det finns precis en annan spelare:

- axlarna
- handen som räddar från skogsrået
- lyktan, där en lyser och en slår
- klockan hos bergtrollet
- fångsten på Kullen
- fordonens två platser
- bubblan som flyter fram till den andra

Varje sådan mekanik måste få en regel för tre. Planen ger varje mekanik en sådan regel, och den bygger i faser. Efter varje fas ska spelet för två vara lika bra som förut.

**Bara webben och SDL.** Macen är fryst. Nätspel för tre kommer i en senare fas (se frågorna).

## Så fungerar det för spelarna

### Valet

*Vilka smyger ut?* får svaret *alla tre: Pappa Lasse, Majken och Stina.* Ingen sover i hängmattan, och sagan börjar med att alla tre smyger ut.

*Hur många är ni?* gäller fortfarande. Med *alla tre* kan man vara tre vid samma dator (en på tangentbordet, de andra med handkontroller eller telefoner), två med datorn som den tredje, eller en med datorn som de två andra. Datorn spelar de figurer som ingen människa har.

### Handkontroller och telefoner, inte samma tangentbord

Tre spelar inte vid samma tangentbord (beslut 2026-12-16). I trion har högst en spelare tangentbordet, med sina tangenter som i dag. De andra spelar med:

- **handkontroller** (Gamepad API), som är nytt. Webben läser i dag inga handkontroller. Den första handkontrollen tar den första lediga figuren, och så vidare.
- **telefonerna framför tv:n**, som blir tre i stället för två (`tvPad.phones`).

Har de inte handkontroller eller telefoner nog spelar datorn den figur som saknar spelare. Sagoboken frågar därför hur många som spelar och med vad, inte vid vilket tangentbord.

### HUD:en

Lasse och den andra figuren har hörnen som i dag. Den tredje figuren får ansikte och hästar under den förstas, i vänstra hörnet en rad ner. Fickuret, kransen, säcken och tändsticksasken ligger kvar i mitten.

### Kameran

Bilden följer alla tre. Den som hamnar för långt efter flyter fram i en bubbla som i dag, till den som är närmast före. Bilden följer de två främsta om den tredje är i en bubbla.

## Reglerna för tre

### Gemensamt

- **Game over** när alla tre har tappat alla hästar. I dag räcker det att båda har tappat dem. Den som har tappat alla vilar tills de andra hjälper upp hen, på samma sätt som i dag.
- **Bubblan** flyter till den närmaste som är före, inte till "den andra".
- **Smultronen** ger en häst till den som plockar. Med alla sju blommor får alla tre alla hästar tillbaka.
- **Natten** är lika lång. Tre har lättare att ta sig fram, och det får vara så: tre spelare är ett familjeläge, inte ett svårare läge.

### Förmågorna

| Förmåga | Med tre |
| --- | --- |
| Bära på axlarna | Lasse bär en av de två. Majken kan bära Stina på ryggen samtidigt, så att man kan bygga ett torn: Stina på Majken på Lasse? (se frågorna). Förslag: inget torn, en bärare och en ryttare i taget |
| Lyfta stenar | Lasse, som förut. Majken lyfter när Lasse bär någon |
| Lyktan i Myren | En bär den. De två andra har händerna fria |
| Gungbrädan | Den som landar kastar den som står på andra sidan. Står två där kastas båda |

### Färdbanorna

| Bana | I dag | Med tre |
| --- | --- | --- |
| 1-2 Skottkärran | En i kärran, en skjuter | Två i kärran, en skjuter. Lasse skjuter om han är med |
| 2-2 Glidflykten | Var sitt maskrosfrö | Tre frön |
| 3-2 Bäcken | Två flottar | Tre flottar |
| 3-3 Båten | Två platser | En tredje i aktern som öser och skjuter |
| 4-2 Bäckahästen | Ryttare och en till på ryggen | Tre på ryggen. Hästen är stark |
| 5-4 Gruvvagnen | Stor och liten plats | Lasse vid spaken, de två andra duckar och skjuter |
| 6-2 Gryningsjakten | Två springer | Tre springer, och ljuset knuffar den sista |

### Mötena

Varje möte får en tredje uppgift, så att ingen står och väntar. Mötet ska inte bli lättare med tre bara för att man är fler.

| Möte | Två i dag | Den tredjes uppgift |
| --- | --- | --- |
| 1-3 Jakten över ängen | Träffa honom, skjut ner mossan | Han kastar mossa på två i taget |
| 2-3 Skogsrået | En håller blicken, en slår i ryggen | Den tredje slår sönder lövtvillingen och tar den som dras i handen. Från första träffen sjunger hon för två i taget |
| 3-4 Näcken | En skrämmer grodorna, en väntar på holmen | Den tredje skjuter ner tonerna och skrämmer grodorna, den andra väntar på holmen med nyckeln. Han spelar en takt fortare med tre |
| 4-3 Lyktgubbarna | En lyser, en slår | **Två har visselpipor**, och båda ska träffas i samma stopp. Den som bär lyktan visar dem, de två andra slår |
| 5-3 Bergtrollet | Lasse bär klockan, Majken ringer, vittran stör | Den tredje håller vittran borta. Från första ringningen kommer två vittror |
| 6-3 Mot soluppgången | En skrämmer ut honom, den andra väntar vid högen | Han har fem högar i stället för tre och byter riktning, så att två väntar och en jagar |
| Finalen | En gåva i taget | Som förut, vem som helst bär |

### Bonusbanorna, drömmen och modigt läge

- **Bonusbanorna** får 50 % fler smultron i varje runda.
- **Maran** kommer när alla tre har stått stilla. Den som når banans början i drömmen ger en drömstämma.
- **Modigt läge** fungerar likadant: en sticka per game over.

## Så byggs det

### Kärnan

- **`NUM_PLAYERS` blir 3**, och `game_state` får `player_count` (2 eller 3). En plats som inte används finns inte i banan: den rör sig inte, syns inte och räknas inte. Med två spelare ska spelet bete sig exakt som förut, men tillståndet växer. Därför ändras kontrollsummorna en gång, och en ny version nätspelar inte med en äldre (`NET_RULES` höjs).
- **"Den andra" blir hjälpfunktioner** i `core/game.c`: `player_other(s, k)` när det bara finns en annan, `player_nearest(s, k)`, `players_all_resting(s)` och `player_front(s)`. Varje `players[1 - k]` i de 25 filerna byts mot rätt fråga. Det är det största arbetet.
- **Trion** blir `PAIR_ALL = 3` i `core/figure.h`, med plats 0 Lasse, 1 Majken och 2 Stina. `pair_figure` och `player_can` tar tre platser. Rollen som ingen har faller på samma sätt som i dag.
- **Fordonen** (`core/ride.c`, `core/horse.c`) får platser i en lista i stället för `BIG` och `SMALL`.
- **Mötena** (`rade.c`, `encounter.c`, `ring.c`, `troll.c`, `kulle.c`, `chase.c`) får sina tredje uppgifter. De gäller bara när `player_count == 3`.
- **Sparformatet** sparar paret redan i inställningarna. Framstegen behöver inget nytt, men en sparad jakt för tre fortsätter bara med tre.

### Datorspelarna (`core/bot.c`)

`bot.c` har 18 ställen med "den andra". Varje datorspelare får veta vilken roll den har i ett möte (`bot_role`), så att två datorspelare inte gör samma sak. I mötena delas rollerna ut efter förmåga: den som kan bära bär, den som skjuter långt skjuter, och den tredje tar den tredje uppgiften.

### Webben (`platform/web/`)

- **Sagoboken:** svaret *alla tre* på raden `pair`. *Hur många är ni?* och *Vem är du?* för tre.
- **`web_api.c`:** `msnt_step` tar tre indata. Ögonblicksbilden (`snapshot`) tar med den tredje figuren.
- **Tangentbordet** spelar högst en figur i trion. Ingen tredje uppsättning tangenter.
- **Handkontroller:** Gamepad API, ny. Den läses varje bild och ger samma `input_t` som tangenterna. Utan handkontroller eller telefoner för alla spelar datorn resten.
- **Telefonerna:** tre platser i `tvPad`, och reläets tv-läge tar emot tre.
- **HUD:en:** det tredje ansiktet och hästarna (`buildGui`, `setHearts`).
- **Figurerna:** en tredje figur i både SVG och 2,5D. 2,5D i Safari är redan nära gränsen (docs/PRESTANDA.md), så den mäts med tre figurer.
- **Sagobilderna:** varje bild ritas med alla tre (`pageArt`, `PAIR_FIGS`).

### Texterna

Paren har egna tabeller (`strings_sv_pair.c`, `strings_en_pair.c`, cirka 140 texter vardera). Trion får en egen tabell med Tomtens tips, sagosidorna och de tips som nämner figurer. Det blir cirka 140 texter på svenska och 140 på engelska, med julversioner där de skiljer sig. `test_strings_pair` utvidgas till trion.

### SDL

SDL följer `main` och får tre spelare genom kärnan och `platform/common/scene.c`. Den tredje figuren och dess hästar ritas enkelt, och ingen tid läggs på bilden. Sagobokens rad i `menu.c` får *alla tre*.

### Nätspel

Två datorer med en tredje som datorspelare är en senare fas (se frågorna). Lockstep (`platform/net/`) skickar i dag en spelares indata åt varje håll. Tre datorer kräver att reläet hanterar rum för tre och att `START` säger vilken plats var och en har.

## Faser

Varje fas slutar med att alla prov går igenom och att provspelningen för två ger samma resultat som före fasen.

1. **Kärnan för tre platser.** `NUM_PLAYERS` 3, `player_count`, hjälpfunktionerna och `PAIR_ALL`. Med två spelare beter sig spelet som förut. Kontrollsummorna tas om en gång.
2. **Plattformsbanorna och hindren med tre.** Game over, bubblan, kameran, axlarna, gungbrädan, smultronen och lyktan.
3. **Färdbanorna med tre.** Fordonens platser.
4. **Mötena med tre.** En i taget, i den ordning de kommer i jakten.
5. **Datorspelarna för tre.** Rollerna i mötena.
6. **Webben.** Sagoboken, handkontrollerna, telefonerna, HUD:en och figurerna i SVG och 2,5D.
7. **Texterna och sagobilderna.** Trions tabell på svenska och engelska, och bilderna med tre.
8. **SDL.**
9. **Provspelning:** tre datorspelare i alla kombinationer av vana, nybörjare och barn spelar hela jakten med fem frön. Resultatet skrivs i `docs/PROVSPELNING.md`.
10. **Nätspel för tre,** om fråga 2 säger ja.

## Prov

- **För två ska inget ändras.** Datorspelarnas provspelning av hela jakten (`msnt_campaign`) och alla banor (`msnt_playtest`) ska ge samma tider, game overs och resultat som före ändringen. Om kontrollsummorna i `core_selftest` ändras är det bara för att tillståndet har växt.
- **`tests/test_three.c`, ny:**
  - game over först när alla tre vilar
  - bubblan flyter till den närmaste
  - fordonens tre platser
  - varje mötes tredje uppgift
  - trions förmågor
- **`test_strings_pair`:** trions texter nämner alla tre och ingen annan.
- **`msnt_fuzz`** med tre spelare: slumpade tangenter på alla banor, och ingen hamnar utanför.

## Frågor

Avgjort 2026-12-16: **inte tre vid samma tangentbord.** Handkontroller blir därför en del av fas 6 och inget val.

1. **Ett torn av tre?** Stina på Majken på Lasse når högt, men banorna är inte byggda för det. Förslag: nej, en bärare och en ryttare i taget.
2. **Nätspel för tre?** Förslag: inte i första omgången. Först tre vid samma dator med ett tangentbord, telefoner och handkontroller. Senare kan nätspelet få två datorer med en datorspelare som den tredje, och sist tre datorer.
3. **Handkontroller också för paren?** De byggs ändå för trion. Förslag: ja, så att två också kan spela med handkontroller.
4. **Svårare med tre?** Förslag: plattformsbanorna är som de är, och tre har det lite lättare. Mötena får en tredje uppgift så att de inte blir lättare.
5. **Den tredjes plats i HUD:en?** Förslag: under den förstas hästar i vänstra hörnet.
6. **Engelskan för trion?** Den krävs för nya texter. Förslag: skriv den samtidigt som svenskan, som för paren.

## Så blev det, fas 1

Byggd 2026-12-16. Kärnan har tre platser, men bara trion (`PAIR_ALL`) använder den tredje. Ett par spelar exakt som förut.

### Kärnan

- **`NUM_PLAYERS` är 3** (`core/input.h`). `game_state.player_count` är 2 för ett par och 3 för trion. `game_init_carry` sätter det från `carry_t.pair` med `pair_players`.
- **En tom plats finns inte i banan.** Varje slinga över spelarna i `core/` går till `player_count`, inte till `NUM_PLAYERS`. Den tredje platsen i ett par är nollor från början till slut: den rör sig inte, ritas inte och räknas inte. Samma sak gäller slumptalen. `game_selftest` och Näckens toner drar bara för spelarna i banan, så slumpen går som förut.
- **Indata:** `game_step` och `campaign_step` tar `const input_t *in` och läser bara `player_count` (eller `pair_players`) tangenter. Skalen och verktygen kan därför ge en lista med två tangenter som förut.
- **Hjälpfunktionerna** i `core/game.c`:
  - `player_other(s, k)`: den andra. Med två är det `1 - k`, med tre den närmaste.
  - `player_nearest(s, k)`: den andra som står närmast i x. Står två lika nära blir det den första i ordningen.
  - `players_all_resting(s)`: alla i banan vilar.
  - `player_front(s)` och `player_back(s)`: den främsta och den sista. Står de jämsides blir det den första i ordningen, som förut.
- **Trion:** `PAIR_ALL = 3` i `core/figure.h` (efter `PAIR_COUNT`, som räknar paren och deras texter). Plats 0 är Lasse, 1 Majken och 2 Stina. Den tredje börjar `TRIO_SPAWN_BEHIND` (40 px) bakom den andra, eftersom banorna har platser för två. `player_can`, `who_can` och `big_one` frågar alla i banan. I trion har alla en egen roll, så ingen fyller i för någon annan. Paren fyller i som förut. Kampanjen tar ännu inte emot `PAIR_ALL`, för trions texter kommer i fas 7.

### "Den andra" i `core/`

Varje `players[1 - k]` är utbytt. I alla dessa fall svarar frågan som förut när två spelar:

| Fråga | Var |
| --- | --- |
| `player_other` | axlarna och kastet (`actors.c`), bubblan och gummibandet i nätspel, den som vilar och följer med, groparna (`hinder.c`), fröet på axlarna (`seed.c`), stenarna (`stone.c`), hästen (`horse.c`), flottarna och den lilla platsen (`ride.c`), Näckens ton till den som inte vilar (`encounter.c`), datorspelarna (`bot.c`) och bilden i nätspel (`game_view_target`) |
| `player_nearest` | skogsrået: handen som räddar och den som har gått ifrån de andra (`rade.c`) |
| game over när alla andra vilar | `player_hurt` (`actors.c`) |
| `player_front` | ledaren: Mosslurvens gummiband, Tomten, hjälparen, jakten, skogsrået, lyktorna man sitter vid och tipsen. Datorspelaren som inte leder går till plattan som mesen visar |
| `player_back` | den sista, som Maran jagar |
| loop över alla | rädslan (en ton för alla), alla sju blommor ger alla hästar, den närmaste till högen på Kullen och till bonusbanans vittra |

Medelpunkten mellan de två första (kameran, väsendet som skräms bort, några texter) och hästens och fordonens två platser är kvar. De hör till fas 2 och 3.

### Skalen

- **Webben** (`web_api.c`) spelar paren med `WEB_PLAYERS` 2, så ögonblicksbilden och sidan är som förut.
- **SDL** och `platform/common` ritar och styr spelarna i banan (`player_count`). Hästarna i HUD:en, båten och gruvvagnen ritas för två tills deras faser kommer.
- **Macen** är inte ändrad.

### Kontrollsummorna

Tillståndet har växt med en spelare, en flotte, `player_count` och en plats till i fyra listor med en plats per spelare (`rade.free_t`, `bonus.berries`, `kulle.stand` och `kulle.gift_cool`). Därför ändras `game_hash`, självtestet (`core_selftest`) och fingeravtrycket. Trailerprovens konstanter i `tests/test_trailer.c` är tagna igen, och `NET_RULES` är 2. Näckens toner har ägaren `NUM_PLAYERS` (ingen spelare), som nu är 3 i stället för 2. Sidan läser inte det fältet.

### Prov

- `build/core_tests`: 280 prov, alla går igenom. `tests/test_three.c` har 9 nya prov: hjälpfunktionerna med två och med tre, trions figurer och förmågor, att parens förmågor är som förut, att en tom tredje plats inte rör sig och inte påverkar något (samma hash med eller utan tangenter på den, och den leder ingen), game over för paret och för trion, att den tredje i trion rör sig och att kampanjen bara läser parets tangenter.
- Den inbyggda och webbens selftest ger samma utdata (`node tools/prov/web_selftest.mjs`).
- **För två är allt som förut.** Jämfört med main före ändringen gav följande exakt samma utdata:
  - `msnt_campaign`: 144 körningar, med frön 1, 2, 3, 7, 42 och 1234, alla fyra sätten att spela (vana, barn + medspelare, medspelare + barn och slumpade tangenter), modigt läge av och på, och alla tre paren (`CAMPAIGN_PAIR`, nytt).
  - `msnt_playtest`: 40 frön för vart och ett av de tre paren, och 20 frön med telefonerna.
  - `msnt_fuzz`: 1 380 körningar.
- Också med en jämförelse steg för steg av spelarna, Mosslurven, väsendena, projektilerna, plocksakerna, slumpen och händelserna var allt lika. Den jämförelsen gjordes på alla banor med tre par och fyra frön, i alla trailerklipp, i SDL-skalets bilder (elva bilder, identiska byte för byte) och i webbens ögonblicksbilder genom hela filmen av spelet (utom hashen och tonernas ägare).
- `core_tests` och kampanjen går också igenom med AddressSanitizer och UBSan, för alla tre paren.

## Så blev det, fas 2

Byggd 2026-12-16. Plattformsbanorna och hindren har regler för tre. Varje regel gäller bara trion: med två svarar varje ny fråga som förut, och spelet och kontrollsummorna är desamma som efter fas 1.

### Reglerna

- **Game over** när alla tre vilar. Det byggdes redan i fas 1.
- **Den som vilar** följer med den närmaste som inte vilar (`player_helper`). Med två är det den andra.
- **Bubblan** flyter till den närmaste som är före och som är med, alltså inte vilar, inte är i en bubbla och inte i en gryt (`player_ahead`). Finns ingen före flyter den till den närmaste bakom. Finns ingen alls blir det ingen bubbla. Gropen lyfter upp en på samma sätt.
- **Kameran** följer mitten mellan den första och den sista (`players_mid_x`). I trion räknas inte den som är i en bubbla eller vilar, så bilden följer de två främsta. Väsendet som skräms bort och texterna om blommorna använder samma mitt.
- **Axlarna:** inget torn, som fråga 1 föreslår. Lasse bär en av de två, och den andra kan inte klättra upp samtidigt. Majken och Stina kan inte bära varandra i trion, eftersom ingen av dem fyller i som bärare när Lasse är med. `player_carrier` säger vem som bär en ryttare, och `player_rider` vem som sitter på någons axlar. Axelkastet, vadningen, fröet på axlarna, stenarna, gryten och hästen frågar dem i stället för "den andra".
- **Gungbrädan** kastar alla som står på den andra halvan, så står två där kastas båda. Det gjorde den redan.
- **Smultronen** ger en häst till den som plockar. Har den alla sina går hästen till den av de andra som har minst kvar, och först därefter blir det en extra häst. Med alla sju blommor får alla tre alla hästar (fas 1).
- **Lyktan** bärs av en i taget redan, och de två andra har händerna fria.

Stenarna (Majken lyfter när Lasse bär någon) och bonusbanornas smultron står i planens tabeller men inte i fas 2. De är kvar.

### Prov

- `build/core_tests`: 288 prov, alla går igenom. `tests/test_three.c` har 8 nya prov för trion: axlarna, bubblan, kameran, vilan, smultronen, gungbrädan, lyktan och gropen. Varje regel provades också baklänges: när regeln togs bort föll dess prov. Gropen är undantaget, eftersom bubblan själv väljer målet.
- `FUZZ_PAIR=3 msnt_fuzz 30`: 1 380 körningar med trion och slumpade tangenter på alla banor, i drömmen och på bonusbanorna, utan fel. Det går också igenom med AddressSanitizer och UBSan.
- **För två är allt som förut.** `msnt_campaign` (144 körningar), `msnt_playtest` för de tre paren och med telefonerna och `msnt_fuzz` ger samma utdata som main. Självtestet och webbens självtest ger samma hashar som efter fas 1. SDL-skalets bilder är lika byte för byte.

## Så blev det, fas 3

Byggd 2026-12-16. Färdbanorna har platser för tre. Varje regel gäller bara trion. Med två är fordonen som förut, och spelet och kontrollsummorna är desamma som efter fas 1.

### Platserna

Fordonen frågar `ride_seat(s, n)` i stället för `BIG` och `SMALL`. Plats 0 är den största figuren, plats 1 den största av de andra och plats 2 den tredje, som bara finns i trion. Ett par har samma två platser som förut. I trion är Lasse på plats 0, Majken på plats 1 och Stina på plats 2. Inga nya fält: tillståndet är lika stort som efter fas 1.

### Reglerna

- **1-2 Skottkärran:** Lasse skjuter kärran, styr och lyfter den, med Majken och Stina i den. Båda i kärran duckar för linorna, och den första som inte duckar får skulden.
- **2-2 Glidflykten:** banan har två frön vid starten. Trion får ett tredje lika långt från det andra som det andra står från det första, så att alla tre kan glida från början.
- **3-2 Bäcken:** tre flottar. Den tredje börjar i mittfåran, och varje flotte möter det som kommer i sin fåra.
- **3-3 Båten:** Lasse och Majken ror. Stina sitter i aktern utan åra: hon duckar, skjuter och öser. Varje hopp under en krasch öser och förkortar kraschen (`BOAT_BAIL`). Alla tre duckar för grenarna. Det som kommer ovanifrån och inte skjuts ner är hennes skuld. "I takt" jämförs med den andra åran.
- **4-2 Bäckahästen:** tre på ryggen. Den tredje sitter längst bak (`HORSE_SEAT3_BACK`), och hästen väntar över myren tills alla som kan har kommit upp. Hoppar en av, flyttar de bakom fram en plats. Vid dammen följer alla tre med ner. Den tredje ryttaren har inget eget fält: det är den som sitter på hästen men inte är `rider` eller `rider2`.
- **5-4 Gruvvagnen:** Lasse står vid spaken och lägger om växlarna. Hans spår är hans skuld när det slutar i ras. Majken och Stina duckar för bjälkarna och skrämmer vittrorna, så en vittra som inte skräms bort är Majkens. Alla tre hoppar över glappen, och den första som inte hoppar får skulden. En krasch stoppar vagnen för alla tre.
- **6-2 Gryningsjakten:** tre springer, och ljuset knuffar den som blir kvar. Det fungerade redan i fas 1, och provet visar det.

Datorspelarna kan inte köra fordonen i trion ännu, eftersom det hör till fas 5. Båten och vagnen ritas i SDL och på webben för två.

### Prov

- `build/core_tests`: 296 prov, alla går igenom. `tests/test_three.c` har 8 nya: platserna, bäcken, båten, gruvvagnen, skottkärran, hästen, glidflykten och gryningsjakten. Varje regel provades också baklänges: när regeln togs bort föll dess prov.
- `FUZZ_PAIR=3 msnt_fuzz 30`: 1 380 körningar med trion, utan fel. Det går också igenom med AddressSanitizer och UBSan.
- **För två är allt som förut.** `msnt_campaign` (144 körningar), `msnt_playtest` för de tre paren och med telefonerna och `msnt_fuzz` ger samma utdata som main. Självtestet och webbens självtest ger samma hashar som efter fas 1. SDL-skalets bilder är lika byte för byte.

## Så blev det, fas 4

Byggd 2026-12-16. Mötena har en tredje uppgift. Varje regel gäller bara trion, och med två är mötena som förut. Två möten behöver var sitt nytt fält i tillståndet, så kontrollsummorna är tagna om en gång till. Mot main har de ändå bara ändrats en gång, eftersom faserna ligger i samma PR.

### Reglerna

- **1-3 Jakten över ängen:** Mosslurven kastar mossa på de två närmaste samtidigt.
- **2-3 Skogsrået:** från första träffen sjunger hon för två samtidigt (`rade_t.victim2`). Den som är fri tar en dragen i handen, men två som dras kan inte befria varandra. Lövtvillingen slås sönder som förut, och det kan den tredje göra.
- **3-4 Näcken:** tonerna kommer ett steg fortare och snabbare, som efter en träff till. Det ger den tredje toner att skjuta ner, medan en skrämmer grodorna och en väntar på holmen med nyckeln. Hans takt och tystnaden är som förut, så musiken går som vanligt.
- **4-3 Lyktgubbarna:** två bär visselpipor, den andra två platser bort i ringen och aldrig granne med den första. Båda måste träffas i samma stopp. Den första träffen räknas inte förrän den andra kommer, och en fel träff däremellan är fel. Tar stoppet slut med bara en träffad börjar nästa stopp från noll. Detta behövde inget nytt fält.
- **5-3 Bergtrollet:** från första ringningen kommer två vittror (`troll_t.vittra2`). Den andra kommer en stund efter den första. Bara en i taget drar klockan, och den andra följer med.
- **6-3 Mot soluppgången:** fem högar i stället för tre, med de två nya i kanterna. En stund in i varje rusning vänder Mosslurven en gång och springer mot högen längst bort åt andra hållet. Två kan då vänta, en i var ände, medan en jagar.
- **Finalen:** vem som helst bär gåvorna, som förut.

SDL ritar de fem högarna och de två visselpiporna. Webben och datorspelarna kommer i fas 5 och 6.

### Prov

- `build/core_tests`: 302 prov, alla går igenom. `tests/test_three.c` har 6 nya: ängen, Näcken, lyktgubbarna, Kullen, skogsrået och bergtrollet. Varje regel provades också baklänges: när regeln togs bort föll dess prov.
- `FUZZ_PAIR=3 msnt_fuzz 30`: 1 380 körningar med trion, utan fel. Det går också igenom med AddressSanitizer och UBSan.
- **För två är allt som förut.** `msnt_campaign` (144 körningar), `msnt_playtest` för de tre paren och med telefonerna och `msnt_fuzz` ger samma utdata som main. En jämförelse steg för steg på alla banor och i trailrarna är lika, och SDL-skalets bilder är lika byte för byte. Självtestets hashar och trailerprovens konstanter är nya, eftersom tillståndet har växt. Den inbyggda versionen och webben ger fortfarande samma utdata.

## Så blev det, fas 5

Byggd 2026-12-16. Datorspelarna (`core/bot.c`) spelar i trion. Med två spelar de som förut.

### Datorspelarna

- **Vem de håller sig till:** `bot_t.follow` säger vilken figur en datorspelare följer. Utan det följer den den närmaste (`player_other`). I `msnt_playtest` och `msnt_campaign` följer datorns figurer den första människolika.
- **Arbetet delas:** på hyllorna och marken är "den andra" den närmaste av dem som går den andra vägen.
- **Lyktgubbarna i 4-3:** de två som slår kommer ihåg vilka visselpipor de sett i stoppet. Den vänstra tar den vänstra pipan, och en pipa som redan är träffad hoppas över.
- **Väntan vid höljet:** väsen mer än 100 px bakom, eller mer än 80 px ut över höljet, stoppar inte väntan. Den som sitter på någons axlar hoppar av åt sidan.

### Prov

- **Paret som förut:** `msnt_playtest` med 10 frön och `msnt_campaign` (frö 1–3, alla tre sätt att spela) ger samma utdata som main.
- **Trion i `msnt_playtest`** med 20 frön klarar de flesta banorna till 100 %. Lägst är 5-2 (gångarna) med en lugn människa och ett litet barn, 70 %. Ringdansen gick från 0–30 % till 100 %, och gångarna från 0 % till mest 95–100 %.
- **Trion i `msnt_campaign`** når slutet i alla körningar.
- **Modigt läge** med frö 1–8 och alla tre sätt: högst en gryning per körning, både för par och trio.
- `core_tests` går igenom, och `FUZZ_PAIR=3 msnt_fuzz 10` gav 460 körningar utan fel.

## Så blev det, fas 6

Byggd 2026-12-16. Webben spelar trion.

### Kärnan på webben (`web_api.c`)

- Ögonblicksbilden har tre platser för figurerna (`WEB_PLAYERS` 3, version 13). Med ett par är den tredje platsen noll.
- `msnt_humans(mask, frö)` säger vilka platser människor spelar. Datorn spelar resten och håller sig till den första människan. `msnt_players` finns kvar för paren.
- `msnt_step3(a, b, c)` tar indata för alla tre, och `msnt_step` är den med noll för den tredje. En person ensam styr sin figur med alla tangentuppsättningar. Datorn tar över en figur (`takeover`) bara när människor spelar alla platser.

### Sidan (`index.html`)

- **Sagoboken:** raden *Vilka smyger ut?* har ett fjärde svar, *alla tre: Pappa Lasse, Majken och lilla Stina.* (`STR_BOOK_PAIR_ALL`, på svenska och engelska). *Vem är du?* väljer bland tre, och bilden vid grinden visar alla tre. Nätspel finns inte för trion, eftersom reläet bara känner två maskiner.
- **Figurerna:** en tredje figur (`kids()` i stället för `[lasse, majken]`). Den syns i SVG och 2,5D, i lyktan, gåvorna och blicken, och den sitter i vagnen, båten och skottkärran och har ett eget blad på bäcken.
- **HUD:en:** den tredje figurens ansikte och hästar under den förstas, i vänstra hörnet.
- **Handkontroll:** den första handkontrollen (Gamepad API) spelar den tredje figuren. Utan handkontroll spelar datorn den.

### Avsteg från planen

- **Två vid tangentbordet:** *två, vid samma tangentbord* spelar platserna 1 och 2 i trion också, med datorn eller en handkontroll som den tredje. Planen sa högst en vid tangentbordet. Tre vid samma tangentbord finns fortfarande inte.
- **Telefonerna** är fortfarande två. Reläet ligger utanför repot och tar bara emot spelare 1 och 2, så den tredje figuren spelas av datorn eller en handkontroll.
- **Bara en handkontroll** räknas, och bara för den tredje figuren.
- **Sagobilderna** (`pageArt`) visade paren. De fick Stina i fas 7.

### Prov

- Den inbyggda versionen och webben ger samma självtest.
- **I webbläsaren:** trion på 1-1 med tre figurer och tre rader i HUD:en. När Lasse går följer datorn med Stina, och Majken står kvar utan tangenter. Som *bara en* med Stina följer datorn med de två andra. Alla tre sitter i båten (3-4) och gruvvagnen (5-3) och har var sitt blad på bäcken (3-2). Paret Lasse och Stina spelar med två figurer som förut.
- Handkontrollen är inte provad med en riktig kontroll.

## Så blev det, fas 7

Byggd 2026-12-16. Trion har egna texter (`core/strings_sv_trio.c`, `core/strings_en_trio.c`), och `STR_PAIRS` är 4. Tabellen tar bara de texter som skulle bli fel med tre, eller som lämnar Stina utanför där hon gör något. Resten är Lasses och Majkens, för de är båda med.

- **Sagosidorna:** början (ingen stannar hemma), slutet, natten som tog slut, Näcken, bäcken, båten (Stina i aktern), gångarna, skottkärran (två i kärran), hästen (alla tre), fröet (tre frön), gruvan, soluppgången (fem högar), gryningsjakten, nätspelets dimma och den gömda speldosan (tre som springer).
- **Tipsen:** springan, gärdesgården, busken, vätten, snubbeltråden, skogsrået och jakterna nämner Stinas sälgpipa och krypande.
- **Julnatten:** egna texter för början, slutet, gryningsjakten och tomtenissan, med Stinas Luciakrona och bjällra.
- **Tomtens tangenttips** är Lasses och Majkens, eftersom Stina spelas med handkontroll eller av datorn.
- **Sagobilderna på webben** ritar Stina bakom Majken, i vagnen, kärran, båten och på hästen, och under ett eget frö. SDL visar Lasses och Majkens bilder för trion, eftersom ingen tid läggs på SDL:s bild.
- **`test_strings`:** varje trotext finns på båda språken, har en jultext där grunden har en, och ingen trotext låter någon stanna hemma.

## Så blev det, fas 8

Byggd 2026-12-16. SDL spelar trion.

- **Sagoboken** i `platform/common/menu.c` har svaret *alla tre*, och inställningarna sparar det.
- **Datorn spelar Stina,** och håller sig till den som spelar (`bot3` i `platform/sdl/main.c`). *Vem är du?* väljer Lasse eller Majken.
- **HUD:en:** Stinas ansikte och hästar under Lasses, i vänstra hörnet. Fröet och lyktan har en handhöjd för den tredje platsen.

## Så blev det, fas 9

Gjord 2026-12-16. Tre datorspelare i alla tio blandningar av van, nybörjare och barn spelade hela jakten med fem frön (`CAMPAIGN_TRIO` i `msnt_campaign`). Alla 50 nådde slutet utan problem, på 19–30 minuter. Två vana tar 20–21. Resultatet står i [../PROVSPELNING.md](../PROVSPELNING.md), *Tre spelare*.

## Så blev det, fas 10

Byggd 2026-12-16, som fråga 2 föreslog: två datorer, med datorn som den tredje. Tre datorer finns inte.

- **Starten** bär trion (`net_start.pair` 3), och `NET_RULES` är 3, så en äldre version möter aldrig en trio.
- **Stina spelas av datorn på båda maskinerna.** Båda gör en datorspelare från startens frö och frågar den en gång per steg, före steget (`msnt_net_step` i `web_api.c` och nätstegningen i SDL). Datorspelaren har inget tillstånd utanför `bot_t` och ingen slump utanför fröet, så båda räknar fram samma tangenter och spelet blir detsamma. Inget nytt går över nätet, och reläet är oförändrat.
- **Sagoböckerna** har nätspel för trion. *Vem är du?* väljer då Lasse eller Majken.
- **Om den andra inte kommer tillbaka** spelar datorn både den andra och Stina.
- **`tests/test_net.c`:** två maskiner spelar trion i två minuter över en ojämn förbindelse, från sagosidan in i banan, och spelen är lika.
