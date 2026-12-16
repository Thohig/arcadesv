# Drömbron i Myren 4-1

Plan 2026-12-16. **Inte byggd.** Frågorna sist är obesvarade. Förslagen i dem gäller tills något annat sägs.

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
