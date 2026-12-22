# Drömbron i Myren 4-1

Plan 2026-12-16. **Byggd 2026-12-16.** Förslagen i frågorna gällde. Hur det blev står sist, i [Så blev det](#så-blev-det).

## Sammanfattning

I modigt läge ([PLAN_MODIGT.md](PLAN_MODIGT.md)) finns en bana där man inte kommer vidare utan Maran: Myren 4-1. Den sista göl i banan är ett bottenlöst hölje. Där finns inga gungflyn, och ingen kan vada över. Spelarna måste stå stilla tills Maran rider in dem i drömmen. I den spegelvända drömmen går en bro av dimma över höljet. Når de banans början i drömmen och vaknar, ligger dimman kvar över höljet, och de kan gå vidare.

I det vanliga och det lätta läget är 4-1 som i dag, och Maran är frivillig som förut.

## Varför Myren 4-1

- **Det är en plattformsbana i mörker.** Maran kommer bara till plattformsbanor, och mörkret passar en dröm.
- **I gamla sägner rider maran folk om natten**, och myren är det mest drömlika stället i spelet.
- **4-1 är Myrens enda plattformsbana.** 4-2 är ritten och 4-3 ringdansen, så ingen annan bana i regionen kan ta Marans besök först.
- **Banan har redan fyra gölar med gungflyn.** Den sista (x 4400–4820, fyra gungflyn) ligger nära slutet. Där blir höljet, så att allt före det är som vanligt.

## Så fungerar det för spelarna

1. **Höljet.** Den sista gölen är svart och blank och har inga gungflyn. Den är 420 px bred, för bred att hoppa över. Den som faller i kommer upp på kanten igen, som i Myrens andra gölar, utan att förlora en häst. Lasse kan inte vada över med någon på axlarna.
2. **Ledtrådarna.**
   - När båda har stått stilla en stund galopperar Marans skugga över himlen, som redan i dag.
   - Har de stått vid höljet en stund utan att komma över, viskar talgoxen (hjälpen): *Höljet har ingen botten … men i drömmen finns det alltid en väg. Våga stå stilla!*
   - Sagosidan före 4-1 får en mening till i modigt läge: *Och de som drömmer på myren, sa farmor, kommer dit ingen vaken kan gå.*
3. **Drömmen.** Spelarna står stilla tills Maran kommer, som i dag. I den spegelvända banan ligger höljet tidigt, och där går en bro av dimma: fasta, ljusa näckrosblad som inte sjunker. Mosslurven jagar dem som vanligt.
4. **Uppvaknandet.**
   - **Når de banans början** vaknar de där de stod, och dimbladen ligger kvar över höljet. Texten säger *Dimman från drömmen ligger kvar över höljet!*, och de får drömstämman som vanligt.
   - **Blir de tagna** vaknar de utan bro. Maran kan komma igen i 4-1, så länge bron inte finns. Varje nytt försök kostar natten de står stilla, ungefär 20 sekunder, och det räcker som pris.
5. **Bron står kvar** resten av jakten: efter en game over tillbaka till lyktan, efter gryningen och efter en tom ask (regionens början är 4-1). Den sparas med framstegen.

## Så byggs det

### Banan (`assets/levels/myren_4_1.tmx`)

- **Vattnet** x 4400–4820 får egenskapen `holje` (sann). Gungflyna i det får ingen ändring.
- **`tools/banor/build_level.py`** läser `holje` och skriver en flagga i vattnet. `docs/LEVEL_FORMAT.md` beskriver den.

### Kärnan

- **Vattnet** (`water_t`) får `holje`. Ett hölje kan inte vadas (`LASSE_WADE_DEPTH` gäller inte där), och den som faller i kommer upp på kanten som i Myrens gölar.
- **Ett nytt slags näckrosblad:** `LILY_MIST` (nästa nummer efter `LILY_SOFT` i `core/game.h`), dimbladen. De är fasta för alla, sjunker inte och följer ingen takt.
- **Kampanjen** (`core/campaign.c`) ändrar den inlästa banan, som `level_mirror` gör:
  - **Modigt läge utan bro:** gungflyna i ett hölje tas bort när 4-1 laddas.
  - **Modigt läge med bro:** gungflyna i höljet blir dimblad.
  - **I drömmen:** dimbladen finns alltid. `level_mirror` behåller vatten med blad, så höljet följer med in i drömmen med sin bro.
  - **I de andra lägena:** banan är orörd.
- **Bron i framstegen:** `progress_t` får `bridge` (bit 20 i `v[7]`, efter modigt lägets bitar). Den sätts när drömmen i 4-1 når banans början i modigt läge.
- **Maran igen:** i modigt läge, i en bana med ett hölje och utan bro, sätts inte regionens bit i `progress.mara` förrän drömmen har lyckats. Då får `mara_ok` fortsätta gälla efter en misslyckad dröm, och `c->check.mara_ok` nollas inte.
- **Uppvaknandet** (`wake`): har drömmen lyckats i modigt läge och banan har ett hölje, sätts `bridge`, banan laddas om med dimblad och texten `STR_DREAM_BRIDGE` visas.
- **Talgoxen** (`core/helper.c`): ett nytt råd, `STR_HOLJE_TIP`, när spelarna har stått vid ett hölje utan bro i `HELPER` tid. Rådet gäller bara i modigt läge.
- **`game_state` ändras inte.** Allt ligger i banan och kampanjen. Kontrollsummorna för det vanliga och det lätta läget blir desamma.

### Texterna

På svenska och engelska, sist i `core/strings.h`:

- `STR_HOLJE_TIP`: talgoxens råd.
- `STR_DREAM_BRIDGE`: texten när de vaknar med bro.
- `STR_STORY_MYREN_BRAVE`: meningen på sagosidan före 4-1 i modigt läge. Webben och SDL lägger den efter sidans text.

Inga texter nämner figurer, så paren behöver inga egna.

### Webben

- **Höljet** ritas svart och blankt med några bubblor och utan gungflyn, i både SVG och 2,5D.
- **Dimbladen** ritas ljusa och halvgenomskinliga med ett svagt sken, i både SVG och 2,5D. `msnt_lily_soft` får en syster, `msnt_lily_mist`.
- **Skenet** från dimbladen syns i mörkret, som irrblossens.

### SDL

SDL följer `main`. Höljet ritas som mörkt vatten och dimbladen som ljusa blad, enkelt.

### Datorspelarna (`core/bot.c`)

I modigt läge stannar datorspelarna vid ett hölje utan bro och står stilla tills Maran kommer. I drömmen springer de som i dag. Utan det klarar de inte 4-1 i modigt läge, och provspelningen av hela jakten skulle fastna.

## Prov

- **`tests/test_bog.c`:**
  - i modigt läge har höljet inga blad, och ingen kommer över, inte heller Lasse med någon på axlarna
  - i det vanliga läget är 4-1 orörd
  - drömmen har dimblad över höljet
- **`tests/test_campaign.c`:**
  - en lyckad dröm i 4-1 sätter `bridge`, och banan har dimblad efteråt
  - en misslyckad dröm låter Maran komma igen
  - bron står kvar efter en game over, en tom ask och en sparning
- **`msnt_campaign <frö> <par> 1`:** datorspelarna klarar hela jakten i modigt läge, med drömmen i 4-1.
- **Kontrollsummorna** i `core_selftest`, trailerproven och nätspelet ska inte ändras.

## Ordning

1. Banan och `build_level.py`: `holje`.
2. Kärnan: höljet, dimbladen, kampanjen, bron i framstegen och Maran igen. Proven.
3. Texterna på svenska och engelska.
4. Datorspelarna och provspelningen.
5. Webben: höljet, dimbladen och skenet i SVG och 2,5D.
6. SDL.
7. Dokumentationen: `SPELA.md` (modigt läge och Maran), `LEVEL_FORMAT.md`, `PROVSPELNING.md`.

## Frågor

1. **Ska bron stå kvar hela jakten?** Förslag: ja. Att drömma om efter gryningen eller en tom ask känns som ett straff för samma sak två gånger.
2. **Ska ett nytt försök kosta mer än tiden man står stilla?** Förslag: nej, de cirka 20 sekunderna av natten räcker.
3. **Ska sagosidan före 4-1 ge ledtråden?** Förslag: ja, en mening i modigt läge. Talgoxen ger den tydligare ledtråden först vid höljet.
4. **Med tre spelare** ([PLAN_TRE.md](PLAN_TRE.md)) kommer Maran när alla tre står stilla. Det följer planen för tre och behöver inget eget här.

## Så blev det

Byggt 2026-12-16, i planens ordning. Förslagen i frågorna gällde: bron står kvar hela jakten, ett nytt försök kostar bara tiden man står stilla, sagosidan före 4-1 har en mening i modigt läge, och tre spelare har inget eget.

### Det som blev annorlunda än planen

- **Höljet sitter inte i `water_t`.** `water_t` ligger i `game_state`, och spelets kontrollsumma räknas byte för byte över hela `game_state`. Ett nytt fält där hade ändrat summan för varje bana. I stället:
  - Banan har `holje` som en egen sektion, `HOLJ`, och `level_t` har en bitmask, `holje`. `level_mirror` flyttar bitarna med vattnet.
  - Kampanjen gör höljets gungflyn till två nya slags blad: `LILY_MIST` (4), dimbladen, och `LILY_HOLE` (5), märket efter ett blad i ett hölje utan bro. Märket bär ingen och ritas inte, men det säger åt kärnan att vattnet är ett hölje (`water_holje` i `core/physics.c`).
  - Planen sa att gungflyna tas bort i modigt läge. Med märket i deras ställe vet kärnan var höljet är, utan något nytt i `game_state`.
- **Ingen häst i höljet.** `player_hurt` blev `knock` med en flagga för om det kostar en häst. Den som faller i ett hölje knuffas upp på kanten som i en vanlig göl men behåller hästen.
- **Maran igen gäller också gamla sparningar.** I modigt läge, i en bana med ett hölje och utan bro, får Maran alltid komma (`holje_waits` i `core/campaign.c`), även om regionens bit redan är satt. En jakt i modigt läge som sparades i Myren innan drömbron fanns fastnar alltså inte.
- **Drömmen läser banan på nytt** innan den spegelvänds (`load_level`), så att `level_mirror` alltid får banan som kartan har den.
- **Läget av mitt i 4-1.** Går man ner från modigt läge i pausmenyn blir höljets märken och dimblad gungflyn igen, i banan som spelas och vid lyktan.
- **SDL fick ett bildläge till:** `MSNT_SHOT_HOLJE=1` (utan bro) eller `2` (med bro) ritar höljet som i modigt läge.

### Kärnan

- `assets/levels/myren_4_1.tmx`: vattnet x 4400–4820 har `holje`. `tools/banor/build_level.py` skriver sektionen `HOLJ`, och `core/level.c` läser den.
- `core/physics.c`: dimbladen sjunker inte, darrar inte och följer ingen takt. Över ett hölje bär marken ingen spelare som vadar (Mosslurven vadar som förut).
- `core/campaign.c`: höljet i modigt läge, dimbladen i drömmen och med bron, `bridge` i framstegen (bit 20 i `v[7]`), Maran igen efter en misslyckad dröm, och `campaign_page_more` för sagosidans mening.
- `core/helper.c`: talgoxen ger `STR_HOLJE_TIP` vid ett hölje utan bro. Märket finns bara i modigt läge, så rådet gäller bara där.
- `core/bot.c`: `holje_wait` (se [PROVSPELNING.md](../PROVSPELNING.md#drömbron-2026-12-16)).
- Texterna `STR_HOLJE_TIP`, `STR_DREAM_BRIDGE` och `STR_STORY_MYREN_BRAVE` på svenska och engelska, sist i `core/strings.h`.

### Webben och SDL

- **Webben** (SVG, och 2,5D som ritar spelplanet med samma SVG): höljet är svart och blankt med en glansstrimma och några bubblor. Dimbladen är ljusa och halvgenomskinliga med ett svagt sken. I mörkret lyser de upp runt sig som irrblossen, och i 2,5D är de ett eget slags ljus (`mist` i `tredee.js`). `web_api.c` har `msnt_lily_kind`, `msnt_holje` och `msnt_page_more`, och sidan ritar banan på nytt när bron läggs.
- **SDL** (`platform/common/scene.c`): höljet är svart med en glansstrimma, dimbladen är ljusa ellipser, och sagosidan har meningen efter texten.

### Prov

- `build/core_tests`: 278 prov utan fel. Nya i `tests/test_bog.c`: höljet i modigt läge (inga blad, ingen kommer över, inte heller Lasse med Majken på axlarna, ingen häst förlorad), 4-1 orörd i det vanliga läget, och dimblad över höljet i drömmen. Nya i `tests/test_campaign.c`: en lyckad dröm lägger bron, en misslyckad låter Maran komma igen, bron står kvar efter en game over, gryningen, en tom ask och en sparning, och talgoxens råd vid höljet.
- `core_selftest` och `node tools/prov/web_selftest.mjs` ger samma utdata, och den är densamma som före drömbron. Trailerproven och nätspelets prov i `core_tests` är oförändrade.
- `msnt_campaign <frö> <par> 1` med frö 1–5 och par 0–2: alla 15 når THE END i modigt läge, och bron lades i alla (tabellen i [PROVSPELNING.md](../PROVSPELNING.md#drömbron-2026-12-16)).
- Provspelningen, buggjakten och kampanjen i det vanliga läget ger samma utdata som före ändringen.

### Ändrat 2026-12-22

- **R i drömmen börjar om drömmen**, inte banan: de sover vidare, och höljets dimblad ligger kvar i den. Blir de tagna vaknar de där de somnade, och når de banans början läggs bron som vanligt. Se [PLAN_MODIGT.md](PLAN_MODIGT.md), *Så blev det*.

### Kvar att pröva

- Hur länge barn står kvar vid höljet innan de förstår ledtråden. Talgoxen kommer efter `HELP_AFTER` (40 sekunder utan framsteg), och Maran efter 20 sekunders stillhet. Står de inte stilla av sig själva kommer talgoxen först.
- Grodan strax före höljet i 4-1 kan störa den som står och väntar. Datorspelarna tar hand om väsen nära sig innan de ställer sig att vänta.
