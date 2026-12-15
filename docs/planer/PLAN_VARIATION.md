# Plan: mer variation i Midsommarnattens tjuv

Planen samlar alla förslag från utvärderingen av spelets delar (matrisen över liten och stor
roll), förslagen för varje bantyp och förslaget om fler sorters bakgrunder. Den är ordnad i
faser, så att det som ger mest för minst arbete kommer först, och så att varje fas går att
provspela och checka in för sig.

Bildreferenser från Wikimedia Commons samlas i `docs/inspiration/`:
`fiender.md`, `hinder_och_platser.md` och `vader_ljus_och_mekaniker.md`.

## Regler för allt arbete

- **Kärnan är deterministisk.** Allt nytt i `core/` räknas i fasta steg och 16.16-tal, och
  slump tas bara ur `s->rng`. Annars går nätspelet isär.
- **Varje ny sak får ett test** i `tests/`, och datorspelaren (`core/bot.c`) lär sig den.
  Efteråt körs `msnt_playtest 20` för de berörda banorna. Andelen klarade får inte sjunka
  märkbart för någon spelartyp. Barnet, som aldrig anfaller, är känsligast.
- **Ritas två gånger:** som SVG i `platform/web/index.html` och som 8-bitarsbild i
  `platform/common/scene.c` (eller som ny sprite via `tools/bilder/build_assets.py`).
- **Text** läggs i `core/strings.h` och `core/strings_sv.c`, aldrig mitt i menyernas
  sammanhängande del från `STR_MENU_CONTINUE`.
- **Banfiler:** nya egenskaper i kartorna läggs till så att äldre filer läses som förut
  (se `STON` och `GATE` i `core/level.c`).

## Klart (december 2026)

| Del | Vad | Var |
|---|---|---|
| Fickuret | Natten rusar 6 % medan allt står still. Den som hinner fram tar ett ljud ur Mosslurvens säck, en gång per fickur. | `actors.c`, `game.c`, `test_rules.c` |
| Maskrosblåset | Bara fröna når ett irrbloss: de söker sig till ljuset och söver det. Stål, kottar, stenar, magplask och glidtackling går igenom. | `actors.c`, `bot.c`, `test_bog.c` |
| Magplasket | Den fastkilade stenen i Berget 5-1 lossnar bara av ett magplask bredvid den. | `stone.c`, `level.c`, `berget_5_1.tmx`, `test_berget.c` |
| Glidtacklingen | Gärdesgården i Trädgården 1-1: bara glidtacklingen kommer under, och grinden öppnas från andra sidan. | `stone.c`, `tradgarden_1_1.tmx`, `test_garden.c` |
| Fas 1 och 2 | Små delar med större roll, färdbanornas kostnad och möten i två faser | se incheckningarna |
| Fas 3: grävlingen | Gräver hål i vägen i 1-3; hoppa över eller fyll med magplask | `actors.c`, `tradgarden_1_3.tmx` |
| Fas 3: ugglan | Dyker mot den som står still i Skogen 2-1 | `actors.c`, `skogen_2_1.tmx` |
| Fas 3: dimman | Dimbanken i Tjärnen 3-1: plattformar syns bara nära figurerna | `actors.c`, `tjarnen_3_1.tmx`, `test_rules.c` |
| Fas 3: gungflyn | Torra gungfly i Myren 4-1: den som står still sjunker ner en stund | `actors.c`, `myren_4_1.tmx`, `test_rules.c` |
| Fas 3: vätten | Berget 5-1: rullar ihop sig till sten nära figurerna; bara magplask öppnar den | `actors.c`, `berget_5_1.tmx`, `test_rules.c` |
| Fas 3: skatorna | Kullen 6-1 och 6-2: snor en blomma, tappar den när de träffas | `actors.c`, `kullen_6_*.tmx`, `test_rules.c` |
| Fas 3: fällorna | Snubbeltrådar och mossbollar i Kullen 6-1 och 6-2 | `actors.c`, `kullen_6_*.tmx`, `test_rules.c` |
| Fas 4–6 | Skenande häst, fallvindar, bonusbanornas regler, landskapsbyte, förgrund och väder | se incheckningarna |
| Telefonen | Knappar på skärmen, en spelare, varning att datorn är bättre | `index.html` |
| Lättare svåra ställen | 1-1, 2-1, 3-1, 4-1 och 5-1 har färre fiender där barnen fastnade, och Myrens och Bergets bonusbanor är lättare | banfilerna, `tuning.h` |
| Trailern | Ny trailer med webbens vektorgrafik i 1920×1080, med de nya väsendena | `trailer_shots.c`, `tools/trailer/` |

Kvar att kontrollera för det klara: att provspela det själv på webben och Mac (de nya
väsendena är bara byggda för Macen, inte provkörda där) och på en riktig telefon. Barnet som
spelar båda figurerna klarar nu 1-1 i 69 % av försöken (80 % före gärdesgården, 54 % efter).

## Fas 1: små delar får större roll (från matrisen)

Små ändringar med befintliga bilder. Ungefär en arbetsdag var.

1. **Irrbloss som vägvisare** (Myren). Ett sövt irrbloss lyser som en liten lykta en stund.
   Vakna irrbloss drar mot gölarna, och den som följer dem hamnar i vattnet. Ger lyktbäraren
   och Majken en egen roll i mörkret.
   *Kärna:* `bog.c` (ljuskällor), `actors.c`. *Ritning:* ljuscirkeln kring ett sövt irrbloss
   finns redan för lyktan.
2. **Maran syns** (alla plattformsbanor). En skugga i bildkanten första gången man står still
   länge i ett nytt område, så att man förstår varför man ska röra på sig.
   *Kärna:* `mara.c`. *Text:* en rad från Tomten.
3. **Tomtens tips i varje område.** Ett tips i början av första banan i varje område, om
   det området lär ut (lyktan, stenarna, ljudställen och så vidare). Lagret `tomte` finns redan.
   *Banor:* `skogen_2_1`, `tjarnen_3_1`, `myren_4_1`, `berget_5_1`, `kullen_6_1`.
4. **Bonusbanorna nås oftare.** Fem sorters blommor av sju öppnar områdets bonusbana i
   stället för alla sju. Titelmenyn visar vilka som finns kvar att öppna.
   *Kärna:* `campaign.c`. *Meny:* `menu.c` och webbens `menuItems`.
5. **Medspelaren syns.** Raden "Spelare: en" får en förklaring i "Så spelar man", och
   inställningen nämns på titelskärmen.

## Fas 2: färdbanor och möten (stor kod, liten roll)

Ungefär två till tre dagar var.

1. **Färdbanorna kostar.** En krasch kostar en dalahäst, eller så tappar man ett ljud som
   ligger kvar i en annan fil och går att hämta. *Kärna:* `ride.c`. Gäller skottkärran 1-2,
   bäcken 3-2 och gruvvagnen 5-3.
2. **Delade uppgifter i färden.** Lasse styr och Majken skjuter bort det som kommer uppifrån:
   grenar över skottkärran, trollsländor över bäcken och fladdermöss i gruvan. Hinner hon inte
   måste han byta fil. *Kärna:* `ride.c` (ny hindertyp "uppifrån"). *Bot:* `ride_decide`.
3. **Ett väsen följer efter.** En räv bredvid kärran, Näcken under ytan och en vittra på eget
   spår i gruvan. Den kommer närmare för varje krasch och tar ett ljud om den hinner ikapp.
4. **Skogsrået i två faser.** Halvvägs blir hon två, varav den ena är falsk. Mötet 2-3 kräver
   då att båda spelarna vänder ryggen åt rätt av dem. *Kärna:* `rade.c`.
5. **Näcken, trollet och lyktgubbarna i två faser.** Näcken drar ner näckrosbladen i takt med
   fiolen, trollet rullar två stenblock och lyktgubbarna byter riktning. Varje möte får en
   hjälpare som den ena spelaren håller borta medan den andra anfaller: en grodkör hos Näcken,
   en vittra hos trollet. *Kärna:* `encounter.c`, `troll.c`, `ring.c`.

## Fas 3: nya fiender och hinder i plattformsbanorna

Varje område får en egen fiende eller ett eget hinder. Ungefär två dagar var, med bild.

| Område | Ny fiende eller nytt hinder | Vad den kräver av spelarna |
|---|---|---|
| Trädgården | **Grävlingen** gräver hål i marken längs vägen | hoppa över hålen; ett magplask fyller igen ett hål |
| Skogen | **Ugglan** dyker mot den som står still i en glänta | hålla sig i rörelse eller under granarna |
| Tjärnen | **Dimman**: plattformar syns bara i lyktans eller ett irrblosss ljus | lyktbäraren går först |
| Myren | **Gungflyn** sjunker om man står still på dem | som mossmattorna, fast på torra land |
| Berget | **Vättarna**: stenväsen som rullar ihop sig; bara ett magplask öppnar dem | Lasse slår upp, Majken skjuter |
| Kullen | **Skatorna** snor en blomma och flyger mot boet | träffa skatan för att få tillbaka blomman |

*Gemensamt:* nya `CREATURE_*` i `core/game.h` med en rad i `CREATURE_DEFS`, en sprite per
pose i `assets/art/`, SVG på webben, kartobjekt i `tools/banor/build_level.py`, och datorspelaren
lär sig vad som hjälper mot var och en.

Dessutom kommer **Mosslurvens fällor** i plattformsbanorna: mossbollar som blir gungande
mattor, och snubbeltrådar som Majken skjuter av med slangbellan.

## Fas 4: jakter, glidflykt och ritt

1. **Jakterna (1-3 och 6-2) får genvägar.** En övre väg som bara Majken når från Lasses axlar,
   och en nedre som bara Lasse tar sig genom, en buske han trycker undan. Vägarna möts igen
   längre fram. *Kärna:* `chase.c`, plattformar i kartan.
2. **Mosslurvens hjälpare i jakten.** Skator som snor en blomma (samma som i fas 3).
3. **Glidflykten 2-2** får fallvindar som trycker ner, och fåglar man kan landa på och vila.
   En kråkflock i formation splittras av ett maskrosblås. *Kärna:* `wind_t` får negativ lyft.
4. **Ritten 4-2:** bäckahästen kan skena. Den som håller tyglarna trycker i takt för att lugna
   den, medan den andra håller lyktan. Gungfly som sjunker om hästen står still.
   *Kärna:* `horse.c`.

## Fas 5: bonusbanorna får var sin regel

| Bonusbana | Egen regel |
|---|---|
| Kring midsommarstången | kransarna tas i ordning, som en ringdans |
| I grantopparna | smultronen syns bara i takt med musiken |
| Näckrosdansen | bladen sjunker i en melodi som man lär sig |
| Irrblossens smultron | sövda irrbloss lyser upp smultron på mattorna |
| Stentrappan | en tid att slå: stenarna läggs om varje runda |
| Bland de stulna sakerna | Tomtens katt snor de smultron man inte hunnit ta |

*Kärna:* `bonus.c`, en `switch` på området.

## Fas 6: fler sorters bakgrunder

I dag finns sex färdigritade bakgrunder (`platform/web/bg/<namn>/`: himmel och fem lager), och
nästan alla är granskog i olika ljus. Mac-versionen har samma bilder i regionernas bildbanker.
Förslaget är att varje område får en egen sorts landskap, och att några banor byter
landskap halvvägs.

| Område | Nytt landskap |
|---|---|
| Trädgården | gården och ängen: röd stuga, hässjor, gärdesgårdar, björkhage och midsommarstången på håll |
| Skogen | gammelskog: mossiga stenblock, omkullfallna träd, myrstackar och ljus som faller in mellan stammarna |
| Tjärnen | vattnet i förgrunden: vass, näckrosor, dimma över ytan och berget som speglar sig |
| Myren | öppen myr: tuvor, döda tallar, gölar som glänser och ett irrbloss långt bort |
| Berget | hällar och raviner: klippväggar i lager, gruvlavar, rälsen in i berget och stjärnor ovanför |
| Kullen | kullen i gryningen: Mosslurvens bo av stulna saker, solen som stiger och fåglar som vaknar |

*Arbete:*
1. Rita en himmel och tre till fem lager per landskap som SVG (webben) och låt
   `tools/bilder/capture_art.py` göra Mac-bilderna, som för de befintliga.
2. Lägg ett nytt nummer i `BG_NAMES` (webben) och i regionernas bildbanker på Mac.
   Kartornas egenskap `background` väljer landskapet.
3. **Byte halvvägs:** en ny kartegenskap `background_at` (x där landskapet byts) med en
   övertoning i webben, och ett hårt byte i Mac-versionen, där minnet är trångt.
4. **Förgrund:** ett lager framför spelarna (gräs, vass, grenar) som rör sig snabbare än
   banan, för djup. Det får inte skymma spelarna.
5. **Väder** ovanpå bakgrunden: vindby i granarna, regn på hällarna, dimma på tjärnen. På
   Mac ritas vädret med få pixlar, och det stängs av med låg detaljnivå.

*Risk:* bildbankerna på Mac. Varje nytt landskap kostar minne, så Mac-versionen kan behöva
ladda landskapet per bana i stället för per område.

## Gemensamt för alla bantyper

- **Varje område lär ut något och prövar det sedan.** Första banan visar en ny sak lugnt,
  mötet kräver den. Fickuret, maskrosblåset, magplasket och glidtacklingen har börjat så.
- **Fler samarbetsställen**, där spelarna måste vara på två ställen samtidigt: en platta att
  stå på medan den andra springer genom grinden, eller en gungbräda som bara går upp med
  Majken på ena sidan och en sten på den andra.
- **Väsen som reagerar på ljus och ljud:** vittror som flyr från lyktan, och väsen som dras
  till de stulna ljud man bär på.

## Ordning och storlek

| Fas | Innehåll | Storlek | Beror på |
|---|---|---|---|
| 1 | små delar får större roll | 5 dagar | – |
| 2 | färdbanor och möten | 2–3 veckor | – |
| 3 | nya fiender och hinder | 2–3 veckor | bilder från `docs/inspiration/` |
| 4 | jakter, glidflykt och ritt | 1–2 veckor | skatorna från fas 3 |
| 5 | bonusbanornas regler | 1 vecka | fas 1 punkt 4 (bonusbanorna nås oftare) |
| 6 | bakgrunder | 3–4 veckor, mest bildarbete | kan göras parallellt med allt annat |

Fas 6 rör bara bilder och ritning, inte kärnan, och kan därför gå vid sidan av de andra.
Fas 1 bör komma först, eftersom den är billig och gör spelet tydligare för nya spelare.
