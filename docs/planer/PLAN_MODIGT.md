# Modigt läge med tändstickor

Plan 2026-12-16. **Byggd 2026-12-16** med förslagen till svar på frågorna sist. Vad som blev annorlunda står i "Så blev det" längst ner. Nuläget står i [SPELA.md](../SPELA.md).

## Sammanfattning

Ett tredje svar på Tomtens fråga *Hur modiga känner ni er i natt?* i sagoboken. Den som väljer det får en tändsticksask med tre stickor. När båda har tappat alla dalahästar går det åt en sticka för att tända lyktan igen, och man börjar om som i dag. Är asken tom är det game over: en egen sagosida, och jakten börjar om från regionens början med en ny ask.

Allt annat är som förut. Det vanliga läget och det lätta läget ändras inte, och ingen som inte väljer modigt läge märker något.

## Så fungerar det för spelaren

### Valet i sagoboken

Frågan finns redan (`STR_BOOK_ASK_EASY`) och har två svar. Den får tre:

| Svar | Läge |
| --- | --- |
| *lite pirriga (lätt läge).* | Lätt läge, som i dag |
| *modiga som bergtroll.* | Det vanliga, som i dag |
| *modigast i hela socknen (tändstickor).* | **Modigt läge**, nytt |

I julnatten blir det *modiga som snögubbar.* som i dag, och det nya svaret får en egen jultext. ← → byter svar som på de andra raderna.

Valet gäller hela jakten. Det sparas med framstegen, så den som fortsätter där de somnade har kvar sitt läge och sina stickor. I pausmenyn står *Modigt läge: 2 stickor kvar*. Där kan man gå ner till det vanliga läget mitt i jakten, men inte upp till modigt läge igen förrän en ny jakt börjar. Den som har det svårt ska alltid kunna backa.

### Stickorna

- **Tre stickor** när jakten börjar (`BRAVE_MATCHES 3`), högst fem (`BRAVE_MATCHES_MAX 5`).
- **En sticka går åt** varje gång båda har tappat alla hästar (`CAMP_LOST`): i en plattformsbana, i en färdbana och i ett möte. Med en tänd lykta börjar man om vid den; annars från sagosidan före banan, precis som i dag. Texten säger vem som tänder och hur många som är kvar: *Pappa tänder en ny sticka. Två kvar.*
- **R (börja om banan)** räknas som ett nytt försök och kostar också en sticka (`campaign_restart_level`); med tom ask blir det *Asken är tom*, som efter game over. Där man inte kan förlora (nedan) är R gratis, också med tom ask. (I drömmen börjar R om drömmen, se *Så blev det*.)
- **Läs sidan igen** i pausmenyn är också ett nytt försök och följer samma regler som R (`campaign_reread_page`): en sticka där R kostar en, *Asken är tom* med tom ask, gratis på toppen av Kullen.
- **Den sista stickan** får en egen text: *Den sista stickan … var rädda om den!*
- **Gryningen kostar ingen sticka.** Den skickar redan tillbaka till regionens början och är straff nog.
- **Där man inte kan förlora** går inga stickor åt: toppen av Kullen (6-3), Marans dröm och bonusbanorna.
- **En ny sticka** ger den hemliga speldosan i regionens första bana (`core/secret.c`), en per region och jakt. Den kräver samarbete och passar därför som belöning. Det står på sagosidan som visar Mosslurven med speldosan: *I näverasken låg också en tändsticka.*

### Game over

När båda tappar alla hästar och asken är tom:

1. Lyktan slocknar i bilden. Ingen sticka finns att tända den med.
2. Sagosidan *Asken är tom* (`PAGE_MATCHES_OUT`): Mosslurven sitter på en sten i mörkret och räknar ljuden han stal, och de två går hem genom gräset. Bilden görs i lavering som de andra sagobilderna.
3. Jakten börjar om från **regionens början**, med natten och ljuden som när man kom in i regionen, precis som efter gryningen (`region_level`, `region_night`, `region_sounds`). Asken är full igen: tre stickor.

Att börja om från regionen, inte från Trädgården, är medvetet: det är samma straff som gryningen, som spelarna redan känner. Ett strängare alternativ står bland frågorna sist.

### Med Stina

Med Lasse + Stina har pappa asken. Med Majken + Stina har Majken den. Texterna som nämner vem som tänder läggs i `core/strings_sv_pair.c` och `strings_en_pair.c`, och `test_strings_pair` ser till att ingen text nämner en figur som inte är med.

## Så byggs det

### Kärnan (`core/`)

- **Stickorna hör till kampanjen, inte till banan.** `progress_t` får `brave` (0 eller 1) och `matches`. `campaign_t` får `campaign_set_brave()` som `campaign_set_easy()`. Ingenting läggs i `game_state`, så `game_hash`, `core_selftest`, trailerproven och filmerna förblir som de är.
- **`CAMP_LOST`** i `campaign_step` (`core/campaign.c`): i modigt läge räknas en sticka bort. Finns ingen kvar går kampanjen till det nya läget `CAMP_OUT`, som gör som `CAMP_DAWN` men visar `PAGE_MATCHES_OUT` och fyller asken.
- **`PAGE_MATCHES_OUT`** läggs sist bland sagosidorna, efter `PAGE_SECRET6`, så att inga nummer flyttas.
- **Den hemliga speldosan** ger en sticka där kampanjen redan visar `PAGE_SECRET1 + region - 1`, om man är i modigt läge och har färre än fem.
- **Lätt och modigt utesluter varandra.** `campaign_set_brave(c, 1)` stänger av `easy`, och tvärtom.
- **Sparformatet** (`progress_pack`, `progress_unpack`): `v[7]` har bonusbanorna i bit 0–5 och Maran i bit 8–13. Modigt läge läggs i bit 16 och stickorna i bit 17–19. `PROGRESS_VERSION` behöver inte höjas: en äldre version läser bara bitarna den känner och fortsätter i det vanliga läget.
- **Värdena** i `core/tuning.h`: `BRAVE_MATCHES`, `BRAVE_MATCHES_MAX`.
- **Texterna** läggs sist i `core/strings.h`, så att inga nummer flyttas, på svenska och engelska och med julversioner där de skiljer sig: svaret i sagoboken, raden i pausmenyn, *ny sticka*, *sista stickan*, *en sticka i näverasken*, och sagosidan *Asken är tom* med titel och text.

### Webben (`platform/web/`)

- **Sagoboken:** raden `easy` i `index.html` får tre lägen i stället för två (`easyOn` blir `courage`: `'easy'`, `'normal'`, `'brave'`, sparat i `msnt-courage`, med `msnt-easy` läst en gång för att flytta valet).
- **`web_api.c`:** `msnt_brave(on)`, `msnt_matches()`.
- **HUD:en:** en liten tändsticksask bredvid fickuret med en sticka per återstående försök, bara i modigt läge. När en sticka går åt flammar den upp och slocknar. Ritas både i SVG och i 2,5D.
- **Sagobilden** till *Asken är tom* i lavering, som de andra (`tools/bilder/`).
- **Pausmenyn:** raden *Modigt läge: N stickor kvar*, som går att välja för att gå ner till det vanliga läget.

### Macen och SDL

Macen är fryst på `mac-1` och får inte modigt läge. SDL följer `main` och får det genom kärnan och `platform/common/scene.c`: asken ritas enkelt, en siffra bredvid fickuret räcker. Ingen tid läggs på hur den ser ut.

### Nätspel

Lätt läge finns inte i nätspel, och modigt läge följer samma regel i första steget: i nätspel är det alltid det vanliga läget. Se frågorna sist.

## Prov

- **`tests/test_campaign.c`:**
  - en förlust i modigt läge tar en sticka och börjar om vid lyktan
  - den fjärde förlusten med tre stickor ger `CAMP_OUT`, sidan *Asken är tom*, regionens början och en full ask
  - gryningen tar ingen sticka
  - den hemliga speldosan ger en sticka, men aldrig fler än fem
  - lätt och modigt utesluter varandra
  - framstegen sparas och läses med läget och stickorna, och ett sparat framsteg från före ändringen ger det vanliga läget
- **`tests/test_strings.c`:** de nya texterna finns på båda språken, och julens och parens versioner har vanliga motsvarigheter.
- **Kontrollsummorna** i `core_selftest`, trailerproven och `test_net` ska inte ändras. Gör de det har något hamnat i `game_state` som inte ska vara där.

## Provspelning

Datorspelarna (*van*, *nybörjare*, *barn*) spelar hela jakten i modigt läge med fem frön, och resultatet skrivs i `docs/PROVSPELNING.md`: hur många stickor som går åt per region och hur många game over det blir. Målet är att en van spelare sällan förbrukar en sticka, att en nybörjare ibland får game over, och att ingen region ger game over mycket oftare än de andra. Visar provet något annat ändras antalet stickor eller var de ges, inte banorna.

## Ordning

1. Kärnan: läget, stickorna, `CAMP_OUT`, sparformatet, proven.
2. Texterna på svenska och engelska, med julen och paren.
3. Webben: sagoboken, pausmenyn, `web_api.c`.
4. HUD:ens ask i SVG och 2,5D.
5. Sagobilden *Asken är tom*.
6. Provspelning med datorspelarna, och justering av antalet stickor.
7. SDL: siffran bredvid fickuret.
8. Dokumentationen: `SPELA.md` (sagoboken och ett stycke om modigt läge) och en rad i `docs/README.md`.

## Frågor

1. **Vart skickar game over?** Förslag: regionens början, som gryningen. Alternativ: **från Trädgården**, hela jakten om. Det är på riktigt strängt, eftersom spelet tar en bra stund att spela igenom.
2. **Hur många stickor?** Förslag: tre, och en till för varje hemlig speldosa, högst fem.
3. **Modigt läge i nätspel?** Förslag: inte i första steget, som lätt läge. Senare kan värden välja det, och valet skickas i `START` efter paret, med `NET_RULES` höjt till 2.
4. **Ska man kunna gå ner till det vanliga läget mitt i jakten?** Förslag: ja, men inte upp igen förrän nästa jakt.
5. **Svarets ord i sagoboken.** Förslag: *modigast i hela socknen (tändstickor).*
6. **Ett rekord för modigt läge?** Till exempel att sagans slut i modigt läge markeras i `platform/common/records.c`. Förslag: inte nu.

## Så blev det

Byggt 2026-12-16 med förslagen till svar på frågorna. Det här blev annorlunda än planen:

- **Texterna nämner ingen figur.** *En tändsticka flammar upp …* i stället för *Pappa tänder …*. Då behövs inga egna texter för paren, och ingen text kan nämna en figur som inte är med.
- **Texten vid en tänd sticka** finns i fyra varianter efter hur många som är kvar: tre eller fler, två, en och ingen (`STR_MATCH_LEFT3`, `STR_MATCH_LEFT2`, `STR_MATCH_LEFT1`, `STR_MATCH_LAST`). Börjar banan om från sin sida kommer texten när banan börjar (`match_told`).
- **Pausmenyn har raden bara i modigt läge.** Pausmenyn har inte längre någon rad för lätt läge, eftersom valen flyttades till sagoboken. Raden *Modigt läge: på* finns därför bara när läget är på, och när man väljer den går man ner till det vanliga läget och raden försvinner. HUD:en visar asken med *× N*.
- **Kärnan ser till att modigt läge bara kan slås på före jakten.** `campaign_set_brave` gör ingenting utom på första sidan av en ny jakt. Webben och SDL slår på det när en ny jakt börjar och stänger av det när en sparad jakt fortsätter med ett annat svar i sagoboken.
- **SDL** har sagobokens tre svar (`menu.c`: `easy` är 0, 1 eller 2 och sparas så i inställningarna) och asken med en siffra bredvid fickuret (`scene_t.matches1`). Sidan *Asken är tom* har gryningens bild där.
- **Sagobilden** på webben: skogens natt, de två på väg hem med en släckt lykta, en tom ask på marken och Mosslurven långt bort på en sten med några stulna saker.
- **Provspelningen** säger inget om antalet stickor, eftersom datorspelarna aldrig förlorar alla hästar på en gång under en hel jakt (se [PROVSPELNING.md](../PROVSPELNING.md)). Tre stickor får gälla tills människor har provat.
- **Kontrollsummorna** i `core_selftest`, trailerproven och nätspelet ändrades inte: stickorna ligger i kampanjen, inte i `game_state`.
- **R i Marans dröm** (ändrat 2026-12-22) börjar om drömmen från dess början, som när den först började, och kostar ingen sticka. Förut vaknade man i banans början med alla hästar och natten tillbaka, så att den som stod stilla tills Maran kom kunde börja om banan gratis. Nu sover man vidare, och när drömmen är slut vaknar man där man somnade, med de hästar och den natt man hade då. Det gäller i alla lägen, så att R gör samma sak i drömmen vare sig man spelar modigt eller inte (`campaign_restart_level`, `dream_start`).
- **Pausmenyns rad *Börja om banan*** säger *(kostar en sticka)* där R tar en sticka: i modigt läge, vaken, utom på toppen av Kullen (`campaign_restart_costs`, `STR_MENU_RESTART_MATCH`). I nätspel finns varken raden eller modigt läge.
- **Pausmenyns rad *Läs sidan igen*** (ändrat 2026-12-22) kostar en sticka på samma villkor som R, via `campaign_restart_costs`, och raden säger då *Läs sidan igen (kostar en sticka)* (`STR_MENU_REREAD_MATCH`). Förut började den om banan gratis i modigt läge, med alla hästar tillbaka. Stickan tas när raden väljs och sparas då, och texten om den tända stickan kommer när sidan är vänd och banan börjar. Med tom ask blir det *Asken är tom* direkt, utan sagosida före, precis som med R. På toppen av Kullen är raden gratis. I Marans dröm visas banans sida, och när den vänds börjar drömmen om från sin början, i alla lägen och utan kostnad, som med R: förut vaknade man i banans början med hästarna och natten tillbaka. I nätspel finns raden inte, så `NET_RULES` är oförändrat.
