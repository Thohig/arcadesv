# Banformat

Banor ritas i [Tiled](https://www.mapeditor.org/) och sparas som `.tmx` i `assets/levels/`. `tools/banor/build_level.py` gör om dem till ett kompakt binärt format (`.lvl`) och till en C-källfil med samma bytes, som byggs in i spelet.

## Tiled

Banan är en karta utan rutor. Allt ligger i objektlager, och koordinaterna är prototypens pixlar (världsenheter). y växer nedåt och marken ligger på `ground_y`.

**Kartans egenskaper:** `length` (banlängd), `ground_y`, `region` (1–6) och `background` (id: 1 `skymning`, 2 `midnattsljus`, 3 `gryning`, 4 `manskensnatt`, 5 `bauerdimma`, 6 `bjorkhage`, prototypens sex uppsättningar i `assets/backgrounds/`). Valfria: `kind` (`platform`, `ride`, `encounter`, `chase`, `skogsra`, `ringdans`, `bonus`, `troll` eller `kulle`, standard `platform`) `catch_x`, platsen där Mosslurven väntar och nära-fångsten sker (standard: 150 före `length`), och `dark` (1: banan ligger i mörker, Myren; den kräver ett lager `lantern`). En färdbana kan ha `vehicle`: `raft` (standard, en flotte var, Bäcken) eller `cart` (en gruvvagn för alla, Berget 5-4) eller `barrow` (en skottkärra som Lasse skjuter och Majken sitter i, Trädgården 1-2) eller `boat` (en roddbåt för båda, Båten över tjärnen 3-3).

| Objektlager | Objekt | Betydelse |
| --- | --- | --- |
| `platforms` | rektangel | En stock. Bara ovansidan (`y`) bär, från `x` till `x + width`. Med egenskapen `move_x` eller `move_y` (px, med tecken) åker stocken så långt från där den ligger och tillbaka, mjukt, på `period` sekunder (standard 4), och tar med sig den som står på den. Med `fall` (bool) är den murken: när någon ställer sig på den skakar den en halv sekund och rasar sedan, och efter 4 sekunder ligger den där igen (`core/hinder.c`). |
| `spawns` | punkt med namn `lasse`, `majken` eller `mosslurven` | Startläge. Bara `x` används, och alla startar på marken. Stina har ingen egen punkt: när alla tre är med startar hon 40 px bakom Majken (`TRIO_SPAWN_BEHIND` i `core/tuning.h`). En punkt med namnet `backahast` sätter Bäckahästen att beta där (valfritt). I en plattformsbana med `scroll` (ritten 4-2) bär hästen två, dyker i varje vatten och kommer upp efter det, och efter det sista stannar den före nära-fångsten. |
| `creatures` | punkt med typ `vittra`, `groda`, `kraka`, `irrbloss`, `katt`, `gravling`, `uggla`, `vatte` eller `skata` | Ett väsen. En vittra som står på en stock patrullerar den stocken. Ett irrbloss svävar i en åtta runt sin punkt (40 åt sidorna, 14 upp och ner) och lyser upp mörkret runt sig. Tomtens katt (bonusbanor) sitter en stund och springer sedan efter den närmaste spelaren på marken. Grävlingen (Trädgården) går långsamt fram och tillbaka och gräver hål i vägen; den som går ner i ett hål sitter fast en stund, och Lasses magplask fyller igen det. Ugglan (Skogen) sitter i ett träd och dyker mot den som står still på marken utan något över huvudet. Vätten (Berget) rullar ihop sig till sten när någon kommer nära; då studsar maskrosfrön och stenar av, ljudvågor går inte in, och bara magplasket öppnar den. Skatan (Kullen) skadar ingen men snor en blomma, och tappar den när den träffas. |
| `pickups` | punkt med typ `flower` (egenskap `flower` 0–6) eller `berry` | Blommor och smultron. |
| `water` | rektangel | Vatten i stället för mark, från `x` till `x + width`. Ytan ligger 4 under `ground_y`. Den som ramlar i hamnar på stranden före vattnet och förlorar en dalahäst. Mosslurven vadar. Med egenskapen `holje` (bool) är vattnet ett hölje (Myren 4-1): i modigt läge tar kampanjen bort dess näckrosblad, ingen vadar där (inte heller Lasse med någon på axlarna), och den som ramlar i förlorar ingen häst. I Marans dröm och när drömbron finns blir bladen dimblad (`core/campaign.c`, [planer/PLAN_DROMBRON.md](planer/PLAN_DROMBRON.md)). I de andra lägena är vattnet som vanligt. |
| `lilies` | rektangel med egenskap `beat` (0–2), eller `soft` = `true` | Ett näckrosblad på vattnet, från `x` till `x + width`. Det går under en gång per takt, på sitt slag (se `core/tuning.h`). Med `soft` är det ett gungfly (Myren): det följer ingen takt utan sjunker under den som står på det och ger vika efter ungefär 1,6 sekunder, och kommer upp igen när det är tomt. |
| `tomte` | punkt med egenskap `tip` (0–18) | Ett ställe där Tomten står och ger ett tips (`STR_TOMTE_0` och framåt). Tipsen nämner tangenterna med platshållare, `{L0}`–`{L4}` för den första i paret (Lasse) och `{M0}`–`{M4}` för den andra (Majken, eller Stina) i ordningen vänster, höger, hoppa, ner och attack, så att de stämmer med tangenterna man har valt. Han står vid det första. När den som går först har passerat honom travar han vidare till nästa. |
| `rade` | punkt | Ett ställe där skogsrået visar sig (Skogen). När den som går först har passerat det med 140 px reser hon sig ur skogen där, bakom spelarna, och sjunger. |
| `paths` | rektangel | En stig som ser rätt ut men leder fel. Den som följer den förbi rektangelns högra kant, med fötterna inom rektangeln, har gått i ring och står där stigen började, på marken. Webben ritar en vägvisare mot "Kullen" vid början och blommor på stockarna inom den. |
| `seeds` | punkt | Ett jättelikt maskrosfrö som står i mossan (Skogen). Den som rör vid det med tomma händer bär det i 10 sekunder och glider under det genom att hålla hopp i luften. Där ett frö har tagits växer ett nytt upp efter 3 sekunder. |
| `lantern` | en punkt | Var lyktan står när banan börjar (bara med `dark`). Den som rör vid den med tomma händer bär den; anfall ställer ner den, och en knuff, att hämta andan, bubblan eller hästen får bäraren att tappa den. Den som ställde ner den kan ta den igen först efter att ha gått ifrån den. |
| `checkpoints` | punkt | En lykta längs en lång bana (högst 8). Den tänds när den främsta spelaren passerar den, och tar hästarna slut börjar båda om vid den senast tända lyktan med alla hästar, i stället för vid sidan före banan. Natten som har gått får de inte tillbaka. Bara x används. |
| `stones` | punkt med valfri egenskap `goal_x`, och `stuck` (bool) | En sten som Lasse kan lyfta (Berget). Den ligger på marken vid `x`. `goal_x` säger datorspelaren var stenen behövs; utan den låter datorspelaren den ligga. En sten med `stuck` sitter fastkilad tills ett magplask bredvid den lossar den. Har någon varit vid den i 20 sekunder utan att den lossnat lossar Majkens glidtackling den också (`STONE_HELP_TICKS`). |
| `bushes` | rektangel | En buske i en jakt, från `x` till `x + width`. Lasse tränger igenom den, och Majken kryper långsamt. |
| `fog` | rektangel | En dimbank (Tjärnen), från `x` till `x + width`. Där syns stockarna bara nära figurerna, så den som går först visar vägen. |
| `quags` | rektangel | Ett gungfly på torr mark (Myren), från `x` till `x + width`. Den som står still där sjunker ner och sitter fast en stund. |
| `mushrooms` | punkt | En stor flugsvamp med foten i punkten. Den som landar på hatten (`MUSH_H` över foten) studsar högt, och högre med hopp nedtryckt. Mosslurven och väsendena studsar inte. |
| `pits` | rektangel | En klyfta, ett stup från `x` till `x + width`: där finns ingen mark. Den som ramlar ner förlorar en dalahäst och kommer tillbaka i en bubbla till den andra, eller ställs före klyftan om båda föll. Väsen på marken vänder vid kanten, rullande stenar faller ner, och Mosslurven hoppar över. Datorspelarna hoppar från kanten; bredder upp till 64 klarar alla figurer också gående. |
| `seesaws` | rektangel | En gungbräda: brädan är lika bred som rektangeln med sin mitt i dess överkant (`y`) och lutar `SEESAW_DROP` åt vardera hållet. Den som landar hårt på den höga änden slår ner den och kastar den som står på den låga högt upp; med Lasse som hoppar högre. |
| `nests` | punkt med egenskap `gives` (`berry`, `berries` eller `flower`, med `flower` 0–6) | En fågelholk, med mitten av sin botten i punkten. Den som slår huvudet i den underifrån får det den har en gång (ett smultron, tre smultron eller en blomma ovanpå). Man kan stå på taket. Holkar höjd 266 nås från marken av alla figurer. Ingen bana har holkar sedan 2026-12-16. |
| `rollers` | punkt med egenskap `every` (sekunder, standard 3) | Här rullar stenar ner mot spelarna, åt vänster längs marken, en var `every` sekund medan den främsta är 140–640 före punkten. De skadar den som inte hoppar över dem; Lasse som står vänd mot en stoppar den, och nyckeln eller Stinas ljudvåg krossar den. De faller i klyftor och vatten och smulas sönder efter `ROLL_RANGE`. |
| `pines` | punkt | En grankotte som hänger i punkten. När någon går under den skakar den en halv sekund och faller sedan; den skadar den som står under när den slår ner, ligger kvar en stund och växer sedan ut igen. |
| `burrows` | rektangel med egenskap `berries` (standard 3) | Ett grävlingsgryt från mynningen vid `x` till utgången vid `x + width`. Den som kan krypa (Majken, Stina) och står vid mynningen med tomma händer kryper ner med ↓ och kommer upp vid utgången. Första gången ligger grävlingens förråd av smultron där. |
| `traps` | punkt med typ `trad` eller `boll` | Mosslurvens fällor (Kullen). En snubbeltråd (`trad`) fäller den som går rakt på den; den som hoppar över klarar sig, och Majken kan skjuta av den. Vid en mossboll (`boll`) släpper Mosslurven en boll när han passerar, och den blir en gungande matta en stund. |
| `gates` | rektangel | En vägg från rektangelns överkant ner till marken (i Skogen ritad som en granstam, glidflykten 2-2), som varken spelarna eller stenarna går igenom. Bara mitten av rektangeln (`x + width / 2`) och `y` används. Utan häll är den en klippa som man klättrar upp på från en sten eller från Lasses axlar; med häll är den vittrornas grind av rötter. Med egenskapen `crack` (bool) är den en hög med en springa vid foten, lika bred som rektangeln: Lasse och stenarna kommer inte igenom, men Majken kryper (eller glider) igenom. Högen har en häll på andra sidan som Majken ställer sig på. Med `fence` (bool) är den en gärdesgård som bara Majkens glidtackling tar sig under; bakom den finns en grind som hon öppnar för Lasse. Med `shelf` (bool) står grinden uppe på en hylla (lagret `shelves`): den går från rektangelns överkant ner till dess underkant, hyllans ovansida, och stoppar bara den som går uppe på hyllan. |
| `shelves` | rektangel | En hylla av berg (gångarna som delar sig, Berget 5-2; kartan heter `berget_gangarna.tmx`): man går på dess ovansida som på en stock, och den är ett tak för den som går under den, så ingen hoppar upp genom den. Under hyllan når grindarna upp till dess undersida. Hällarna på den ena vägen öppnar grindarna på den andra. Datorspelarna tar varsin väg: Majken uppe och Lasse nere. |
| `plates` | rektangel med egenskapen `gate`, valfritt `latch` (bool) | En häll från `x` till `x + width`. Dess överkant är rektangelns underkant (`y + height`): på marken, eller uppe på en hylla (en plattform på samma höjd). Så länge en spelare står på den eller en sten ligger på den reser sig grinden med index `gate` (räknat från vänster bland `gates`). Med `latch` står grinden kvar uppe för gott när den väl har rest sig helt. Med egenskapen `chime` (`bell`, `whistle`, `cowbell`, `churchbell`, `lur` eller `fiddle`) är det i stället ett ljudställe på Kullen: en tom ställning där ↓ spelar ljudet. Vikt trycker inte ner det. Spelat står grinden uppe för gott, och instrumentet hörs i musiken resten av banan. |
| `cave` | rektangel | En grotta från `x` till `x + width`, med taket vid `y`. Magplask, en sten som landar hårt och stålnyckeln under taket får det att knaka, och efter 1,3 sekunder faller stenar där spelarna stod. På Kullen (region 6) är det en hylla av plankor på björkstolpar, med stulna saker som rasar ner; i gryningsjakten får Mosslurven den att rasa när han springer förbi. Högst 4 per bana. |
| `wind` | rektangel med egenskapen `lift` (px/s, standard 80) | En uppvind. Den som glider med fötterna i rektangeln lyfts uppåt mot `lift` px/s, med Majken på axlarna hälften så fort. Webben ritar fjun som stiger i den. |
| `ride` | punkt med typ `rock`, `branch`, `whirl`, `log`, `bell` eller `drop`, och fordonens egna typer nedan | Bara i en färdbana (`kind` = `ride`). `x` är avståndet nerför bäcken och `y / 40` filen: 0 vänster, 40 mitten, 80 höger. En sten (`rock`) hoppar man över, under en gren (`branch`) duckar man, och runt en virvel (`whirl`, 260 lång) styr man. En stock (`log`) ligger över hela bäcken. En klocka (`bell`) är ett stulet ljud. Något som kommer uppifrån (`drop`) finns på alla fyra färderna: en gren över kärran, en trollslända över bäcken, en fladdermus i gruvan. Den som har maskrosen eller pipan skjuter bort det med attack; annars träffas den som är i dess fil. I gruvvagnen (`vehicle` = `cart`) är filerna tre spår, och vagnen byter spår bara vid en växel (`switch`, i mittspåret): där tar den huvudspåret i mitten eller det sidospår som Majken pekar på. En sten är där ett ras som spåret slutar i, en bjälke (`beam`) går över hela gången och tar Lasse om han inte duckar, ett glapp (`gap`) klarar vagnen bara om båda hoppar, och en vittra (`vittra`) skräms bort med nyckeln, maskrosen eller pipan. I skottkärran (`vehicle` = `barrow`) styr Lasse mellan filerna och lyfter kärran över en gärdesgård (`fence`) när han hoppar. En tvättlina (`line`) går över hela stigen och tar Majken om hon inte duckar, och en höna (`hen`) schasas bort med nyckeln, maskrosen eller pipan, eller styrs runt. I roddbåten (`vehicle` = `boat`) finns inga filbyten: Lasse ror vänster åra och Majken höger med hopp, och båten svänger bort från den åra som ror ensam. Den glider mellan filerna, och det som ligger där den är när det kommer fram gäller: en sten eller virvel stoppar båten, under en gren duckar båda, och en klocka tar den som sitter på den sidan. |

En färdbana behöver inga `spawns`, och `length` är bäckens längd.

I ett möte med skogsrået (`kind` = `skogsra`) är banan en enda bild, som mötet med Näcken. Hon står på platserna i `RADE_SPOTS` (`core/tuning.h`) och behöver inga lager i kartan.

I lyktgubbarnas ringdans (`kind` = `ringdans`, Myren) är banan en enda mörk bild. Fem lyktgubbar dansar i en ring runt `RING_CX` (`core/tuning.h`). När de stannar för att väljas glider de ut på en rad med `RING_ROW_GAP` mellan sig, så att ingen står i vägen för ett kast mot en annan. Banan behöver bara `spawns`, `dark` och lagret `lantern`.

I en bonusbana (`kind` = `bonus`) är banan en enda bild som loopar: den som går ut till höger kommer in till vänster. Smultronen i lagret `pickups` (typ `berry`) är inte smultronen själva utan platserna där de kan ligga; kärnan lägger ut sju i taget på olika platser. I Trädgården ställer kärnan midsommarstången mitt i bilden och lägger till kransarna. Bonusbanorna listas i `BONUS_LEVELS` i `assets/levels/levels.c`, inte i `LEVELS`.

På kullens topp (`kind` = `kulle`, Kullen 6-3) är banan en enda bild. Högarna ligger vid `KULLE_PILE_X` och finalens gåvor vid `KULLE_GIFT_X_LEFT` eller `KULLE_GIFT_X_RIGHT` (`core/tuning.h`), på den sida där Mosslurven inte sitter. Banan behöver bara `spawns`.

**Bannumren och filnamnen** stämmer inte alltid. Numren här och i [SPELA.md](SPELA.md) är ordningen man spelar i (`LEVELS` i `assets/levels/levels.c`). Kartorna har kvar namnen de fick, och tre banor kom till senare: båten 3-3 heter `tjarnen_baten.tmx`, Näcken 3-4 `tjarnen_3_3.tmx`, gångarna 5-2 `berget_gangarna.tmx`, bergtrollet 5-3 `berget_5_2.tmx` och gruvvagnen 5-4 `berget_5_3.tmx`. I de andra regionerna stämmer filnamnen med numren.

Marans dröm har ingen egen karta. Den är plattformsbanan spegelvänd av `level_mirror` (`core/level.c`).

I mötet med bergtrollet (`kind` = `troll`, Berget 5-3) är banan en enda bild framför Bergaporten. Trollet står vid `TROLL_HOME_X` och kyrkklockan ligger vid `TROLL_BELL_X` (`core/tuning.h`); kärnan lägger ut klockan som en sten. Banan behöver bara `spawns`.

I en jakt (`kind` = `chase`) springer Mosslurven från sitt startläge mot skogen vid `catch_x` och kastar mosstussar bakåt. Tre träffar med nyckeln, maskrosens första frö eller pipans ljudvåg får honom att snubbla och tappa ett stulet ljud. Banan är klarad när han når skogen.

**Figurerna i tabellen** står för rollerna. "Lasse" är den som bär, lyfter stenar och klockan och tränger sig genom buskar, och "Majken" den som bärs, skjuter stenar och kryper. Med Lasse + Stina har Stina Majkens roller. Med Majken + Stina bär och lyfter Majken, och Stina har den andra rollen. Ingen tränger sig då genom buskar, och en fastkilad sten slås loss med Majkens glidtackling i stället för magplasket. Banorna är desamma för alla par (`player_can` i `core/figure.c`, se [PLAN_STINA.md](planer/PLAN_STINA.md)). På webben spelar alltid alla tre.

## Binärt format (version 1)

Allt är big-endian. Heltal är `i16` om inget annat sägs.

```
u32  magic 'MSNT'
u16  version (1)
u16  antal sektioner
sektion: u32 tagg, u32 längd i byte, sedan innehållet
```

| Tagg | Innehåll |
| --- | --- |
| `META` | length, ground_y, region, background |
| `GOAL` | kind (0 plattformsbana, 1 färdbana, 2 möte med Näcken, 3 jakt, 4 möte med skogsrået, 5 lyktgubbarnas ringdans, 6 bonusbana, 7 mötet med bergtrollet, 8 fångsten på kullens topp), catch_x (0: 150 före length), och för en färdbana med något annat än flottar fordonet (1 gruvvagn, 2 skottkärra, 3 roddbåt). Saknas fordonet är det flottar. Efter fordonet (0 för en jakt) kan farten följa för en jakt där bilden rullar av sig själv, i px/s (egenskapen `scroll`, Gryningsjakten 6-2). Saknas sektionen gäller standardvärdena. |
| `SPWN` | x för lasse, majken, mosslurven |
| `HRSE` | x där Bäckahästen betar (valfri sektion) |
| `PLAT` | u16 antal, sedan x, y, w per stock |
| `CRTR` | u16 antal, sedan typ (0 vittra, 1 groda, 2 kråka, 3 irrbloss, 4 katt, 5 grävling, 6 uggla, 7 vätte, 8 skata), x, y, stock (index eller -1) |
| `PICK` | u16 antal, sedan sort (0 blomma, 1 smultron), blomma (0–6), x, y |
| `WATR` | u16 antal, sedan x0, x1 per vatten |
| `HOLJ` | u16 antal, sedan index i `WATR` per vatten som är ett hölje (valfri sektion) |
| `LILY` | u16 antal, sedan x, w, slag (0–2, eller 3: ett gungfly) per näckrosblad. Kärnan har två slag till som ingen karta har: 4, ett dimblad (`LILY_MIST`), och 5, märket efter ett blad i ett hölje utan bro (`LILY_HOLE`), som kampanjen sätter. |
| `TOMT` | u16 antal, sedan x, tips per ställe där Tomten står (valfri sektion) |
| `RADE` | u16 antal, sedan x per ställe där skogsrået visar sig (valfri sektion) |
| `WRNG` | u16 antal, sedan x0, y0, x1, y1 per stig som leder fel (valfri sektion) |
| `SEED` | u16 antal, sedan x, y per maskrosfrö (valfri sektion) |
| `DARK` | lyktans x, y: banan ligger i mörker (valfri sektion) |
| `CHKP` | u16 antal, sedan x per lykta, i ordning från vänster (valfri sektion) |
| `WIND` | u16 antal, sedan x0, y0, x1, y1, lift per uppvind (valfri sektion) |
| `STON` | u16 antal, sedan x, y, goal_x per sten (valfri sektion). Sitter någon sten fast följer en fjärde i16 per sten: 1 för fastkilad. |
| `PLTE` | u16 antal, sedan x0, x1, grind, överkant, latch per häll (valfri sektion). Äldre filer har bara x0, x1, grind (6 byte per häll), och då ligger hällen på marken utan latch. Har någon häll ett ljud (`chime`) följer en sjätte i16 per häll: ljudet som `GIVES_*` (bell 1, whistle 2, cowbell 4, churchbell 8, lur 16, fiddle 256), eller 0. Utan ljudställen är det 10 byte per häll som förut. |
| `GATE` | u16 antal, sedan x (mitten), överkant per grind eller klippa, sorterade efter x (valfri sektion). Har någon grind en springa (`crack`) följer en tredje i16 per grind: halva högens bredd, eller 0. Utan springor är det 4 byte per grind som förut. Är någon grind en gärdesgård följer en fjärde i16: 1 för gärdesgård. Står någon grind på en hylla följer en femte i16: grindens underkant (hyllans ovansida), eller 0 för marken. |
| `SHLF` | u16 antal, sedan x, y (ovansidan), bredd, höjd per hylla, sorterade efter x (valfri sektion) |
| `CAVE` | u16 antal, sedan x0, x1, tak per grotta (valfri sektion) |
| `RIDE` | u16 antal, sedan z, fil (0–2), sort (0 sten, 1 gren, 2 virvel, 3 stock, 4 klocka, 5 växel, 6 bjälke, 7 glapp, 8 vittra, 9 gärdesgård, 10 höna, 11 tvättlina, 12 något uppifrån), sorterade efter z |
| `BUSH` | u16 antal, sedan x0, x1 per buske (valfri sektion) |
| `FOG ` | u16 antal, sedan x0, x1 per dimbank (valfri sektion) |
| `QUAG` | u16 antal, sedan x0, x1 per gungfly (valfri sektion) |
| `TRAP` | u16 antal, sedan x, sort (0 snubbeltråd, 1 mossboll) per fälla, sorterade efter x (valfri sektion) |
| `MUSH` | u16 antal, sedan x, fotens y per flugsvamp, sorterade efter x (valfri sektion) |
| `PITS` | u16 antal, sedan x0, x1 per klyfta, sorterade efter x (valfri sektion) |
| `MOVE` | u16 antal, sedan stockens index bland `platforms`, sort (0 i x, 1 i y, 2 murken), sträcka (px, med tecken), period (steg) per stock som rör sig (valfri sektion) |
| `SSAW` | u16 antal, sedan x, y (mittens ovansida), bredd per gungbräda (valfri sektion) |
| `NEST` | u16 antal, sedan x, bottnens y, vad den ger (0 smultron, 1 blomma, 2 tre smultron), blomma per holk (valfri sektion) |
| `ROLL` | u16 antal, sedan x, intervall (steg) per ställe där stenar rullar (valfri sektion) |
| `PINE` | u16 antal, sedan x, y per kotte (valfri sektion) |
| `BURR` | u16 antal, sedan mynningens x, utgångens x, smultron per gryt (valfri sektion) |

Okända sektioner hoppas över. Då kan nya verktyg lägga till data utan att äldre spel slutar fungera. Banornas ordning, region och sagoboksida står i `assets/levels/levels.c`.
