# Förslag: en enklare HUD

**Beslut 2026-12-11: C · Medaljongen**, med B:s regel för banans namn (visas 3 s vid start). **Byggt samma dag** på webben, Mac och SDL; Macens GUI-bild är omfångad.

*2026-12-11. Skisser och skärmbilder ligger i [`hud/`](hud).
Öppna [`hud/skisser.html`](hud/skisser.html) i en webbläsare. Där kan man byta mellan dagens HUD och
förslagen, spela upp händelser (tappa häst, plocka blomma, hitta ljud, natten går, ny bana) och
se allt i Macens 640×480.*

## Dagens HUD

| Webben, bana 2-3 | Mac/SDL, bana 2-3 |
|---|---|
| ![](hud/idag_webb_2-3.jpg) | ![](hud/idag_mac_2-3.png) |
| **Webben, bana 5-3 (gruvvagnen)** | **Mac/SDL, bana 5-3** |
| ![](hud/idag_webb_5-3.jpg) | ![](hud/idag_mac_5-3.png) |

Översta raden går från kant till kant och har ungefär 24 saker. Under den ligger "Bana 2-3" och
Tomtens tips. På bana 1-1 krockar "Bana 1-1" med tipset: båda ligger på samma höjd.

Koden:

- **Webben:** `buildGui()` och `updateGui()` i `platform/web/index.html`. Där finns också `#hud`
  (`hudM` är Tomtens tips, och i bonusbanor timglaset) och `gLevel`.
- **Mac/SDL:** `draw_plaques()`, `draw_level_name()`, `draw_hud_message()` och `draw_bonus_hud()`
  i `platform/common/scene.c`.
  - Raden är en färdig sprite, `ART_GUI`. Den fångas ur webbens SVG med `tools/bilder/capture/capture.html`
    och får sina mått från `tools/bilder/build_assets.py`.
  - Ovanpå spriten ritas det som skiljer sig: fulla hästar, plockade blommor, nyckeln ute,
    slangbellan som laddar, visaren, ljudsiffran och ordet för natten.

## Varje del: vad den säger och hur ofta det spelar roll

| Del | Vad den säger | Hur ofta det spelar roll | Behövs |
|---|---|---|---|
| **Lasses och Majkens ansikten** | Vems hästar som är vems | Hela tiden, men bara som etikett | Ja, men de kan vara mindre |
| **Dalahästarna, 3 per spelare** | Liv. En streckad häst är förlorad. | Hela tiden: varje träff | **Alltid.** Båda spelarnas ska alltid synas. |
| **Stålnyckeln** (Lasse) | Grå medan nyckeln flyger | Bråkdelar av en sekund, och nyckeln syns ju i luften | **Kan bort** |
| **Slangbellan** (Majken) | Grå medan den laddar (> 0,3 s) | Bråkdelar av en sekund | **Kan bort.** Hör hemma på figuren, om någonstans. |
| **Tulpanerna, 2 st** | Ingenting: prydnad | Aldrig | **Bort** |
| **De sju blommorna** | Vilka sorter som är plockade *på den här banan*. 5 sorter öppnar bonusbanan, alla 7 ger alla hästar tillbaka. Nollställs varje bana. | När man plockar en, och när man väljer om en omväg är värd det | Ja, men kompakt. Viktigast när den ändras. |
| **Fickuret** | Hela nattens gång, från månen till solen. Varje region äger en sjättedel. | Mest mot slutet av en region: då börjar regionen om. | Ja. Men idag går visaren bara **30° på en hel region** (4–8 min) och syns knappt röra sig. Det spelaren behöver veta är hur mycket som är kvar *av regionen*. |
| **Röd ring på uret** (bara Mac) | Fickuret håller tiden still (`freeze`) | När Lasse använder fickuret | Ja, medan det pågår. Webben saknar den idag. |
| **Säcken "× N"** | Alla stulna ljud som hittats. Följer med mellan banorna. | När ett ljud hittas, och i finalen och på slutskärmen | Bara när den ändras |
| **Ordet för natten** (Skymning, Midnatt, Sen natt, Gryning, Skynda på!) | Samma sak som uret. Bara "Skynda på!" är ny information. | Sällan | **Kan bort.** "Skynda på!" kan bli en röd ring på uret. |
| **"Bana 2-3"** | Var man är | Vid start | Bara i 3 s när banan börjar, och i pausmenyn |
| **Tomtens tips** (`game_hud_message`) | Hur man gör | När det finns ett tips | Ja. Det styrs av kärnan och ligger utanför raden. Det ska bara inte krocka. |
| **Bonusraden** (timglas, bär, rond) | Bonusbanans läge | Bara i bonusbanor | Ja, som idag. Den ingår inte i förslaget. |

Det som verkligen behövs **hela tiden** är alltså bara hästarna, och natten när tiden börjar ta
slut. Blommorna och ljuden spelar roll **när de ändras**. Fyra delar säger nästan ingenting:
tulpanerna, nyckeln, slangbellan och ordet för natten.

## Tre förslag

Alla tre:

- tar bort tulpanerna, nyckeln, slangbellan och ordet för natten;
- lägger ansikte och hästar i varje hörn, som idag;
- visar "Bana 2-3" stort i tre sekunder när banan börjar och sedan inte alls;
- låter fickuret visa **regionens sjättedel som en ljus kil** på urtavlan, så man ser hur långt
  visaren har kvar. Från 75 % av regionen blinkar ringen rött i stället för "Skynda på!".
  Visaren går fortfarande över hela natten, som det beslutades i dag.

### A · Städad rad

![](hud/forslag_A_stadad_rad.jpg)

- Samma platser som idag, med de fyra onödiga delarna borta.
- Blommorna, uret och säcken ligger kvar i mitten hela tiden.
- **För:** minst arbete, och spelare som kan dagens HUD känner igen sig.
- **Emot:** raden blir mindre, men är fortfarande en rad att läsa av. Natten är en liten sak bland
  sju blommor.

### B · Bara när det händer

| Lugnt | Just plockat en blomma och hittat ett ljud (sent i regionen) |
|---|---|
| ![](hud/forslag_B_lugnt.jpg) | ![](hud/forslag_B_blomma_och_ljud.jpg) |

- **Hela tiden:** bara hörnen. Hörnet skakar när en häst går förlorad.
- **Blomma plockad:** blomraden glider fram i mitten i 3 s. Den nya blomman studsar, sedan är
  raden borta.
- **Ljud hittat:** "säcken × 4" visas i 3 s.
- **Fickuret:** syns först när halva regionens tid har gått, och blinkar från 75 %.
- Allt syns alltid i pausmenyn.
- **För:** bilden blir helt fri, och det som dyker upp drar till sig blicken just för att det är
  ovanligt.
- **Emot:** man ser inte hur många blommor man har förrän man plockar nästa. Barn som vill samla
  alla sju förlorar en morot. Uret som plötsligt dyker upp kan kännas som en straffsignal. Och
  Macen kan inte tona: se nedan.

### C · Medaljongen *(rekommenderas)*

| Webben | Mac 640×480 (förminskad och uppförstorad, så pixlarna syns) |
|---|---|
| ![](hud/forslag_C_medaljongen.jpg) | ![](hud/forslag_C_mac640.jpg) |

- Tre klungor: **Lasse – natten – Majken**.
- I mitten sitter fickuret med en **midsommarkrans** av de sju blommorna under sig. Ogripna är grå,
  plockade lyser och den nyss plockade studsar. Säcken och "× 3" sitter strax till höger.
- Kransen är samma sju blommor som idag, så Macens blomsprites (`ART_GUIFLOWER0..6`) kan
  användas igen. Bara deras platser ändras.
- **För:**
  - Allt om natten och banans mål samlas på ett ställe, och ögat behöver bara söka i tre punkter.
  - Kransen passar sagan, och fem eller sju plockade syns som en nästan hel eller hel krans.
  - Inget försvinner eller dyker upp, så det fungerar lika bra på Macen.
- **Emot:** mitten blir högre. Kransen hänger ner till ungefär y 72 i webbens 900-bredd (cirka
  51 px på Macen), och Tomtens tips måste flyttas ner cirka 20 px.

## Rekommendation

**Bygg C, med B:s regel för banans namn.** Namnet visas stort i tre sekunder och sedan inte alls.

- **Hästarna** ligger kvar i hörnen i samma storlek som idag, så båda spelarnas syns alltid.
- **Natten** blir ett enda tydligt föremål, med en kil som faktiskt rör sig i den takt som spelar
  roll.
- **Blommorna** ligger kvar hela tiden, för det är det enda målet i banan som barn själva kan
  räkna.

B kan bli ett **tillval** senare ("lugn bild" i inställningarna), när C finns. Delarna är desamma,
bara när de visas skiljer sig. A är reservplanen om C blir för trångt på Macen när det provas på
riktigt.

## Villkor och hur det byggs

**Korsspelet.** HUD:en är bara skal: den *läser* kärnans tillstånd och skriver aldrig dit.

- Allt som behövs finns redan:
  - hästarna (`players[].horses`);
  - blommorna (`flowers`);
  - ljuden (`sounds_found`);
  - nattens promille (`SNAP.H.NIGHT`, `game_night_permille`);
  - `freeze`.
- **Regionens andel** kan skalen räkna ut ur promillen: `(promille × 6) mod 1000`. Macen kan också
  anropa `game_region_night_percent()` direkt.
- På webben behövs inget nytt fält i ögonblicksbilden. Om ett nytt fält ändå läggs till ska det
  ligga i `web_api.c`, som hör till skalet.
- Timrarna för "visa i 3 s" och "studsa" går på skalets egen klocka. De får aldrig påverka indata
  eller hashen. Varje maskin får då samma spel även om HUD:en ser olika ut.
- Ordet för natten (`SNAP.H.NIGHT_LABEL`, `game_night_label`) kan ligga kvar i kärnan. Det används
  bara inte längre.

**Macen, 8 bitar, 640×480.**

- Ingen genomskinlighet. Det som "tonar" blir antingen ett hopp, eller en bildruta med halva
  pixlarna (samma knep som Marans dröm). C behöver inget av det: allt ligger kvar, och det enda
  som rör sig är studsen och den blinkande ringen.
- Hästarna ritas idag i 0,36 skala, ungefär 16 px höga på Macen. Mindre än så får de inte bli.
- `ART_GUI` fångas om ur den nya SVG:n med `tools/bilder/capture/capture.html`. Måtten (`hand`, `sounds`
  och nya platser för blommorna) ändras i manifestet som `build_assets.py` läser.
- Kilen: sex färdiga sprites, en per region, eller ett par `s8_line`. Den röda ringen finns redan
  (`s8_ring` vid `freeze`), och samma ring blinkar vid "skynda".
- `draw_plaques` ritas bara om när `hud_sig` ändras. Studsen, blinkandet och de tre sekunderna för
  banans namn måste därför ingå i signaturen, annars fastnar de.
- "Bana 2-3" i tre sekunder kan ritas av `draw_level_name()` med en tidpunkt i `scene_t`.

**Det som ska ändras när det byggs** (inte nu: en annan session arbetar i de här filerna):

- `buildGui()` och `updateGui()` i `platform/web/index.html`;
- `draw_plaques()` och `draw_level_name()` i `platform/common/scene.c`;
- GUI-delen i `tools/bilder/capture/capture.html` och manifestet;
- eventuellt Tomtens tips (`hudM` och `draw_hud_message`), som flyttas ner.
