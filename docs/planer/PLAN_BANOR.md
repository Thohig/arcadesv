# Plan: de åtta banor som återstod

*Alla åtta är byggda 2026-12-11, och finalen också. Tabellen och avsnitt 1 visar läget när planen skrevs. Varje bana har en anteckning "Byggd" med det som blev annorlunda. Det som fortfarande saknas står i [PLAN_SPELET.md](PLAN_SPELET.md), avsnitt 1.*

Den här planen bygger på [PLAN_SPELET.md](PLAN_SPELET.md) (besluten och faserna), designdokumentet ([Arcade Sverige - designdokument.md](../ursprung/DESIGNDOKUMENT.md)), [LEVEL_FORMAT.md](../LEVEL_FORMAT.md), [PROVSPELNING.md](../PROVSPELNING.md) och koden i `core/`, som den såg ut 2026-12-11. Det är en plan; ingen kod är skriven.

Bonusbanorna och Maran byggs i en annan session och ingår inte här.

## 1. Stämmer siffran 8?

Spelet ska ha 6 regioner med 3 banor var, alltså 18 banor. `assets/levels/levels.c` har 10:

| Region | Plattformsbana | Färdbana | Möte |
| --- | --- | --- | --- |
| 1. Trädgården | 1-1 finns | **saknas** (skottkärran) | 1-2 jakten finns |
| 2. Skogen | 2-1 finns | **saknas** (maskrosfröet) | 2-2 skogsrået finns |
| 3. Tjärnen | 3-1 finns | 3-2 Bäcken finns | 3-3 Näcken finns |
| 4. Myren | 4-1 finns | **saknas** (bäckahästen) | 4-2 ringdansen finns |
| 5. Berget | 5-1 finns | **saknas** (gruvvagnen) | **saknas** (bergtrollet) |
| 6. Kullen | **saknas** | **saknas** | **saknas** |

18 − 10 = 8. Siffran stämmer.

**Men den stämmer inte med beslut 4.** Beslut 4 säger att färdbanor görs bara i Tjärnen, Berget och Kullen till en början. Planen lägger därför färdbanorna i Trädgården, Skogen och Myren i fas D ("Färdbanorna som väntat"), inte i fas C. För fas C, alltså för att spelet ska gå att spela igenom, återstår alltså **5 banor**: 5-2, 5-3, 6-1, 6-2 och 6-3. De andra tre hör till fas D. Planen nedan tar med alla åtta, men byggordningen följer beslut 4 (se avsnitt 4), och beslut 7 bekräftar det.

Två andra saker att känna till:
- **Numren.** Banorna har nummer efter sin plats i regionen. Trädgårdens jakt heter 1-2, men en färdbana i designdokumentets ordning (plattformsbana, färdbana, möte) skulle bli 1-2 och jakten 1-3. Tabellen över målningar i PLAN_SPELET.md talar redan om "1-3" och "2-3". Här kallas de nya banorna 1-F, 2-F och 4-F; enligt beslut 11 blir de 1-2, 2-2 och 4-2 när de byggs.
- **Sparfilen.** Sparfilen sparar banans plats i `LEVELS`. Nya banor sist i listan (Berget och Kullen) flyttar inget, men en ny bana i Trädgården, Skogen eller Myren flyttar alla banor efter den, och då måste `progress_unpack` flytta gamla sparade spel, som när Skogen kom till (version 1). Bonussessionen gör samtidigt sparblocket till version 3 med 40 byte. Se beslut 11.

## 2. Det som redan finns att bygga på

- **Färdbanan** (`core/ride.c`, 139 rader): två flottar, tre filer, hinder i fast mönster (`rock`, `branch`, `whirl`, `log`, `bell`), krascher som kostar 2 % av regionens natt och aldrig en dalahäst. Bilden ser bakifrån med perspektiv. Mosslurven flyter på ett eget blad 650 enheter före. Mac och SDL ritar om hela bilden varje gång, och det är inte mätt på en 601 (PLAN_SPELET.md och [PRESTANDA.md](../PRESTANDA.md)). `msnt_bench` mäter bara Tjärnen 3-1, inte färdbanan.
- **Mötena** (`encounter.c`, `rade.c`, `ring.c`): en enda bild, 613 enheter bred, med ett litet tillståndsschema per väsen, tre träffar, en svårighet som stiger efter varje träff och ett stulet ljud på slutet. Tar hästarna slut börjar mötet om.
- **Jakten** (`chase.c`): Mosslurven springer, kastar mosstussar, snubblar efter tre träffar.
- **Berget** (`stone.c`): stenar som Lasse bär och kastar, Majkens knuff, tornet, hällar och grindar (med `latch`), klippor och grottor där taket rasar.
- **Glidflykten** (`seed.c`) och uppvindarna, **bäckahästen** (`horse.c`), **mörkret och lyktan** (`bog.c`) och **gungflyn** (`lilies` med `soft`).
- **Kyrkklockan:** Mosslurven tappar den i slutet av 5-1 (`SOUND_CHURCHBELL`), och texten säger redan "Bergtrollet tål inte klockklang." Men klockan är bara ett stulet ljud som räknas; den finns inte som föremål i nästa bana.
- **Musiken** har sex kanaler, och alla sex används (speldosan två, klockan, visselpipan, koskällan och fiolen). Näverluren efter bergtrollet har ingen kanal (beslut 12).
- **Provspelningen:** varje bana ska klaras av de vana datorspelarna i minst 80 % av rundorna i CI, och varje obligatoriskt pussel ska gå att klara med datorn som medspelare.

**Två former av färdbanor.** Bäcken ser bakifrån. Det passar fordon som åker framåt i filer: flotten, gruvvagnen och skottkärran. Glidflykten och ritten på bäckahästen handlar om höjd och om att hoppa av i tid, och det syns bäst från sidan. Därför finns en andra form (beslut 14): **en färdbana från sidan**, där kameran rullar framåt av sig själv i jämn takt och figurerna rör sig med den vanliga fysiken. Den återanvänder plattformsbanornas ritning, som redan är mätt och trimmad för Mac, i stället för perspektivet. Se beslut 14.

## 3. Banorna

Svårighet jämförs med provspelningssiffrorna. "Vana" är de vana datorspelarna; "människolika" är det lugna och det ivriga paret. Tiderna gäller datorspelare, och människor är långsammare.

Referens: plattformsbanorna tar 31–56 s för de vana (69 s för de människolika i Berget), mötena 17–89 s och Bäcken cirka 40 s. Barnen klarar plattformsbanorna i 50–78 % av rundorna; Myren är svårast.

### 3-3 Båten över tjärnen (färdbana)

*Byggd 2026-12-12.* En roddbåt för båda (`vehicle` = `boat`, `assets/levels/tjarnen_baten.tmx`, id 0x34), mellan Bäcken och Näcken. Lasse ror vänster åra och Majken höger, med hopp. En åra som ror ensam svänger båten bort från sin sida, och två årtag i takt ger extra fart. Båten glider mellan filerna i stället för att hoppa. En sten eller en virvel stoppar den (virveln kastar ut den åt sidan), under en gren duckar båda, och Majken skjuter det som kommer uppifrån. Datorspelarna väljer fil som på flotten och ror bara när deras åra drar åt rätt håll. Tjärnens natt är 7 minuter i stället för 6. Provspelningen: alla spelartyper och par klarar banan i 100 % av rundorna. *Återstår:* ett eget plask för årtagen på Mac (ljudet finns), och en vidare tjärn i bilden (nu ritas bäckens stränder).

### 5-2 Gångarna delar sig (plattformsbana)

*Byggd 2026-12-12.* Gången delar sig i två (`assets/levels/berget_gangarna.tmx`, id 0x54), före Bergtrollet. Ett nytt lager `shelves` ger en hylla av berg: man går på den, och den är ett tak för den som går under. Grindar med `shelf` står uppe på hyllan. Hällarna på den ena vägen öppnar grindarna på den andra, tre gånger åt var sitt håll: först en låst häll var, sedan håller Majken en häll medan Lasse går igenom, och sist håller han en åt henne. Datorspelarna tar varsin väg (Majken uppe, Lasse nere) och väntar på varandra. Bubblan som för tillbaka den som hamnat utanför bilden är avstängd under hyllan, så att ingen förs upp på fel väg. Bergets natt är 9 minuter i stället för 8. Provspelningen: de vana och nybörjarna 100 %, barnen 83 % (de förlorar mot väsena efter hyllan), alla par med medspelare och de människolika 100 %.

### 5-2 Bergtrollet (möte)

*Byggd 2026-12-11.* Trollet (`core/troll.c`) gör sina drag i en fast ordning: stampar, rullar ett block och vrålar. Klockan är en sten med flaggan `bell` som kärnan lägger ut. Den ringer när nyckeln eller en kotte träffar den, eller när den landar hårt, så Lasse kan också kasta den mot trollet. Webben ritar trollet i fem ställningar (stå, stampa, rulla, vråla, hålla för öronen). Mac och SDL använder samma bilder. Nya ljud: klockans klang och trollets vrål. Provspelningen ger 47 s för de vana och 98 % för barnen. *Återstår:* näverlurens kanal i musiken (beslut 12); luren finns som ljudföremål och i `GIVES_LUR`, men den hörs inte än. Sagoboksidans målning saknas, som för de andra sidorna.

**1. Idé och väsen.** Bergtrollet står i Bergaporten (Bauers *Bergaporten*, 1918) och vaktar vägen in i berget, där gruvvagnen väntar. Det är stort, långsamt och tål inte klockklang. Kyrkklockan som Mosslurven tappade i 5-1 ligger i början av bilden.
- **Klockan är tung:** bara Lasse kan bära den, som en sten (`stone.c`), och med den i famnen kan han inte kasta nyckeln. Den ringer när stål eller en kotte träffar den, eller när den ställs ner hårt.
- **Trollet anfaller:** det stampar så att stenar faller från taket där spelarna står (grottans ras från `stone.c`, men utlöst av trollet), och det rullar stenblock längs marken som man hoppar över, som tonerna hos Näcken.
- **Att ringa:** när trollet böjer sig ner och vrålar (öronen fria, munnen öppen) ska klockan ringa nära det. Lasse ställer ner klockan inom räckhåll, och Majken skjuter en kotte på den, eller så kastar Lasse nyckeln på den när han har händerna fria. Trollet håller för öronen och backar ett steg mot porten. Klockan som ringer långt från trollet får det bara att skratta.
- **Samarbete:** Lasse bär och placerar, Majken ringer. Den som spelar ensam med datorn kan göra båda delarna själv, långsammare.
- **Slutet:** efter tre ringningar flyr trollet in i berget och tappar näverluren (`gives` blir näverluren). Porten står öppen.

*Återanvänds:* mötets tillståndsschema och tre träffar, stenens bärande, rasen, rullande hinder som tonerna. *Nytt:* klockan som föremål som ringer, trollet som väsen, och att trollet backar så att avståndet ändras.

**2. Längd och svårighet.** 40–60 s för de vana, som mötet med Näcken (34 s) och ringdansen (40–85 s). Lätt till medel; barnen ska klara det nästan alltid, som de andra mötena. Mötena är hittills lättare än plattformsbanorna, och det här bör vara lite svårare än skogsrået (17 s, det lättaste i spelet).

**3. Nytt som måste byggas.**
- *Kärnan:* `core/troll.c` med trollets faser (gå fram, stampa, rulla block, vråla, hålla för öronen, fly), klockan som föremål (bärs som en sten men ringer), en ny `kind` (`troll`, `GOAL` 6) i `tools/banor/build_level.py`, `core/level.c` och [LEVEL_FORMAT.md](../LEVEL_FORMAT.md). Datorspelarna: Lasse bär klockan dit trollet står, Majken skjuter när det vrålar, båda hoppar över blocken och springer från raset.
- *Webben:* trollet i SVG (stå, gå, stampa, rulla, vråla, hålla för öronen, fly: ungefär 14 bilder), klockan (vila, buren, svänga), blocken och porten.
- *SDL och Mac:* samma bilder genom `tools/capture` till region 5:s block. Trollet är stort (cirka 200 px högt), men mötet är en enda bild som inte rullar, så ritningen kostar mindre än en plattformsbana på en 601. Region 5:s block växer från 0,64 MB till ungefär 0,9 MB, fortfarande under Trädgårdens 1,10 MB.
- *Ljud:* kyrkklockans klang (en ny `sfx` med låga deltoner som klingar länge), trollets vrål och stamp, blocken som rullar. Näverluren i musiken (beslut 12).
- *Sagoboksida:* `PAGE_TROLLET`, med Bauers *Bergaporten* som målning.

**4. Omfång: medel.** Mönstret för möten är känt från tre möten, och klockan återanvänder stenen. Trollet är den största figuren hittills.

### 5-3 Gruvvagnen (färdbana)

*Byggd 2026-12-11.* Färdbanans kod i `core/ride.c` har nu två fordon, valda med kartans `vehicle`. Bäcken är oförändrad: samma banfil byte för byte och samma bilder. Gruvvagnen har fyra nya sorters hinder: växel, bjälke, glapp och vittra. Majken flyttar sin pekning ett steg i taget, och varje växel ställer tillbaka den på huvudspåret. Varje sidospår har ett stulet ljud, och det andra sidospåret slutar i ett ras. En krasch på ett sidospår kastar vagnen tillbaka till huvudspåret, så ljudet längre fram på det spåret går förlorat; det gör det svårare sidospåret till ett verkligt val. Provspelningen: de vana tar 5,6 av 6 ljud, nybörjarna 3,5 och barnen 1,1. Webben, Mac och SDL ritar gången med enkla former, utan nya bilder. *Återstår:* egna ljud för rälsen och växeln (växeln låter nu som Majkens glidning, och krascherna som en vanlig smäll), och sagoboksidans målning.

**1. Idé och väsen.** Bakom porten går en gruvvagn genom vittrornas gångar. Designdokumentet: "Gruvvagn genom vittrornas gångar, med växlar som spelare 2 lägger om."
- **En vagn för båda** (beslut 10): Lasse och Majken åker i samma vagn. Spåret har tre spår (filerna), men vagnen byter spår bara vid växlar.
- **Majken lägger om växlarna:** en skylt visar växeln en stund före, och vänster eller höger byter spåret som vagnen tar. Ett spår som slutar i ett ras eller ett hål ger en krasch.
- **Lasse är lång:** en låg bjälke tar honom om han inte duckar; Majken går fri. Ett glapp i rälsen klarar vagnen bara om båda hoppar (vagnen tippar och skuttar).
- **Vittror** hänger i taket eller står på rälsen. Majkens kottar och Lasses nyckel skrämmer bort dem, annars blir det en krasch.
- **Stulna ljud** hänger på sidospåren, så det lönar sig att välja det svårare spåret.
- **Mosslurven** åker i en egen vagn före dem, och i en växel ibland på ett annat spår.

*Återanvänds:* `ride.c` (rörelsen, krascherna, hindren, slutet), perspektivet bakifrån, Mosslurven före. *Nytt:* ett gemensamt fordon där var och en har sin roll, växlar som spår i stället för fria filer, bjälkar som bara Lasse träffas av, hinder som skjuts bort.

**2. Längd och svårighet.** Cirka 14 000 enheter, 45 s, som Bäcken (40 s). Krascherna kostar natt, aldrig hästar, så banan går inte att förlora. Bäcken var för lätt: alla datorspelare tog alla sex klockor, eftersom två flottar täckte två av tre filer. Med en vagn och sidospår blir klockorna ett verkligt val. Målet: de vana tar 4–5 av 6 ljud, barnen 2–3.

**3. Nytt som måste byggas.**
- *Kärnan:* `ride.c` görs om till färdbanor med ett fordon per bana: egenskapen `vehicle` (`raft`, `cart`, och senare `barrow`) i kartan och i `GOAL`. Nya hinder i `RIDE`: `switch` (med vilka spår den leder till), `beam` (bara Lasse), `gap` (båda hoppar), `vittra` (skjuts bort). Flytten av Bäcken till den nya koden görs först, i en egen commit där självtestets kontrollsummor och provspelningen är oförändrade. Datorspelarna: Majken väljer spår (ett med ljud om det går), Lasse duckar, båda hoppar vid glapp.
- *Webben:* gången i perspektiv (mörka väggar, räls, stolpar och bjälkar), vagnen med båda i, växlar med skyltar, ras och hål, hängande vittror.
- *SDL och Mac:* samma perspektivritning som Bäcken, med enkla former. **Den måste mätas först.** Bäcken ritar om hela bilden varje gång och är kanske för tung för en 601. `msnt_bench` bör få en körning av Bäcken innan 5-3 byggs. En gång under jorden kan bli billigare än bäcken: väggarna är nästan svarta, och ljuset faller bara nära vagnen (som mörkret i Myren). Låg detalj kan behöva vara standard här (risken står redan i PLAN_SPELET.md).
- *Ljud:* vagnen på rälsen (ett takfast rassel som följer farten), växeln som slår om, gnistor vid bromsen, krasch i ras.
- *Sagoboksida:* `PAGE_GRUVAN` (Bauers *Bergaporten* igen, eller en egen bild av gången).

**4. Omfång: stort.** Själva banan är medel, men omgörningen av `ride.c` till flera fordon och mätningen på Mac hör hit. Den betalar sig i 6-2 och i skottkärran.

### 6-1 Kullen (plattformsbana)

*Byggd 2026-12-11.* Banan (`assets/levels/kullen_6_1.tmx`) är 6 800 px. Den har fem ljudställen: bjällran, koskällan, fiolen, visselpipan och näverluren. Ett ljudställe är en häll med egenskapen `chime`. ↓ vid den tomma ställningen spelar ljudet, vikt trycker inte ner det, och grinden reser sig för gott. Grindarna på kullen är högar av gamla stolar. Fiolens ställning står bakom en hög med en springa: Majken kryper igenom (krypandet byggdes först, se 5-1), och högen reser sig när hon har spelat fiolen. Två klippor klättras från en sten som Lasse bär dit, och i tre raszoner rasar sakerna om man låter. Musiken på kullen börjar med bara speldosan, och varje spelat ställe slår på sitt instrument för resten av banan. Provspelningen: de vana 100 % på 47 s, barnen 91 %, barn med medspelare 100 %. *Avvikelser från planen nedan:* springan är en egenskap `crack` på en grind i stället för ett eget lager. Ljudställena öppnar grindar; trappor och broar som reser sig, och ett ställe där den andra står på det som reser sig, är inte byggda. Instrumenten står kvar resten av banan i stället för en stund. Vid nära-fångsten spelar musiken som den är, utan ett eget slut. Banan är kortare än planens 60–75 s för de vana och lättare än Berget för barnen (91 % mot 73 %), men inom kraven. *Återstår:* egna ljud för varje ställe (alla spelar nu samma ljud som ett hittat ljud) och sakernas skrammel, näverlurens kanal (beslut 12), sagoboksidans målning (*Soria Moria*), och egna bilder för kullens raszoner (de ritas som bergets).

**1. Idé och väsen.** Mosslurvens kulle i gryningen (bakgrunden `gryning`, med Kittelsens *Soria Moria* som förlaga). Kullen är full av stulna saker som låter: klockor, bjällror, kittlar, en spinnrock, koskällor och vindspel i träden. Designdokumentet: "banan förändras när ljuden återförs."
- **Ljudställen:** längs banan står tomma ställningar, en för vart och ett av de ljud spelarna har fått tillbaka i mötena (klockan, koskällan, fiolen, visselpipan och näverluren). Den som står vid ett ställe och trycker ner spelar ljudet. Då svarar sakerna på kullen: högar av saker reser sig till trappor, en grind av gamla stolar fälls ner, eller kvistar böjer sig till en bro. Det är hällar och grindar från `stone.c` med en ny utlösare, och de står kvar (`latch`).
- **Musiken växer i banan:** varje ljudställe slår på sin kanal en stund, och vid nära-fångsten spelar alla instrument visan tillsammans, utom speldosan, som Mosslurven fortfarande har.
- **Väsen:** kullen är Mosslurvens, så här bor inga nya väsen. Vittror och kråkor som följt med finns, och sakerna själva kan rasa (rasen från grottorna) om någon magplaskar på en hög.
- **Samarbete:** ett par ställen kräver båda: ett ljud spelas medan den andra står på det som reser sig, eller Lasse bär en sten och Majken knuffar. Majken kryper genom en springa i en hög och öppnar från andra sidan (beslut 13).
- **Nära-fångsten:** i gryningsljuset springer Mosslurven upp mot toppen.

*Återanvänds:* plattformsbanans allt, stenarna, hällarna och grindarna, lyktorna, rasen. *Nytt:* region 6 (bakgrund, palett, block för Mac), ljudställena som utlösare, de stulna sakerna som föremål och dekor, och krypandet.

**2. Längd och svårighet.** Cirka 6 000 px, 60–75 s för de vana, med två lyktor. Den sista plattformsbanan får vara den svåraste efter Myren, men inte svårare: barnen ska klara den i minst 70 % av rundorna, som Berget (73 %), och med medspelare minst 90 %. Kullens natt är 6 minuter; den bör räcka (se beslut 15).

**3. Nytt som måste byggas.**
- *Krypandet (beslut 13):* Majken kryper med ↓ i spring in i en springa (ett nytt lager `cracks`: en låg öppning som Lasse inte ryms i), rör sig långsamt och kan inte anfalla där inne. Springan i 5-1 läggs in samtidigt. Majkens bilder för att krypa (4 rutor) på webben, i SDL och på Mac, och datorspelaren som Majken kryper när kartan säger att springan behövs.
- *Kärnan:* ett lager `chimes` (ett ljudställe: vilket ljud, och vilken grind eller häll det styr) och en sektion `CHME`. Det kan vara en ny sorts häll i `stone.c` som trycks ner av ett ljud i stället för av vikt. Datorspelarna: gå till stället, tryck ner, vänta på det som reser sig.
- *Webben:* region 6: bakgrunden `gryning` med *Soria Moria* som förlaga för himlen och de bortre lagren, mark och stockar av mossa och gamla saker, högarna, ställningarna och de stulna sakerna.
- *SDL och Mac:* ett nytt regionblock `art_r6.bin` (ungefär 0,7–1,0 MB) och en palett för region 6. Gryningens varma färger är andra än alla tidigare regioners, så paletten blir helt ny. Ritningen kostar som andra plattformsbanor.
- *Ljud:* varje ljudställe spelar ljudets egen effekt, och sakerna som svarar får ett skrammel. Musiken behöver ett läge där en kanal slås på tillfälligt, inte bara för gott (`gives`).
- *Sagoboksida:* `PAGE_KULLEN` med *Soria Moria*.

**4. Omfång: stort.** Krypandet gör den något större. En ny region kostar alltid mest i bilder (PLAN_SPELET.md räknar 3–4 arbetsomgångar per region). Själva banans regler är medel.

### 6-2 Gryningsjakten (färdbana)

*Byggd 2026-12-11.* Banan (`assets/levels/kullen_6_2.tmx`) är 6 800 px, en jakt (`kind` `chase`) med egenskapen `scroll` 130 px/s. När Mosslurven börjar springa rullar bilden av sig själv, och fortare om spelarna ligger före. Den som hamnar vid bildens vänstra kant knuffas fram av gryningsljuset och tappar en sorts blomma, högst en gång på 2,5 s. En smäll tar ingen häst, bara 1 % av natten, så banan går inte att förlora. På kullen travar Mosslurven långsammare än på ängen (125 mot 165 px/s), eftersom han bär sina tunga högar. Fyra hyllor med stulna saker rasar när han springer förbi. Webben ritar gryningsljuset som ett gyllene sken vid vänsterkanten, och SDL och Mac ritar det som ett gyllene raster. Kullens raszoner, också de i 6-1, är nu hyllor av plankor på björkstolpar, och det som rasar är kittlar, klockor, pallar och spinnrockar. Provspelningen: de vana 100 % på 43 s med 2,1 ljud, barnen 100 % på 46 s med 0 ljud. *Avvikelser från planen:* stigarna går inte upp och ner, eftersom banan är plattformsfysik på plan mark med plattformar. Mosslurven kastar mosstussar som på ängen, inte saker ur högarna. Kameran räknas i kärnan bara för jakten med `scroll`; för andra banor ritar skalen fortfarande själva. Musiken är inte fortare. *Återstår:* ljudet av saker som rasar, och sagoboksidans målning (Karl XV).

**1. Idé och väsen.** Designdokumentet: "Jakt i gryningsljuset mot kullen." Solen går upp bakom spelarna, och Mosslurven springer före dem runt kullen mot toppen.
- **Från sidan** (beslut 14): kameran rullar framåt av sig själv. Den som hamnar efter i skuggan vid bildens vänstra kant knuffas fram av gryningsljuset och tappar en blomma, men inga hästar. Banan går inte att förlora, som en färdbana.
- **Mosslurven** springer före med jaktkoden (`chase.c`): han kastar saker från sina högar bakåt i stället för mosstussar, och tre träffar får honom att snubbla och tappa ljud. Han håller sig strax framför (gummibandet).
- **Hindren** är högarna av stulna saker som rasar när han springer förbi, och stigar som går upp och ner runt kullen.
- Det här är skillnaden mot 1-2: där springer man ikapp på egen hand över en äng; här styr kameran farten, och marken förändras framför spelarna.

*Återanvänds:* jakten, plattformsfysiken, region 6:s bilder från 6-1. *Nytt:* färdbanan från sidan (kameran som rullar och skuggan som knuffar). Den återanvänds sedan av glidflykten och bäckahästen i fas D.

**2. Längd och svårighet.** 45–50 s. Lätt att klara, svårt att få alla ljud: de vana ska få 2–3 snubbel, barnen 0–1, som jakten 1-2.

**3. Nytt som måste byggas.**
- *Kärnan:* en färdbana från sidan: `kind` `ride` med `view` = `side` och en fart. Kameran räknas i kärnan (i dag är den skalens sak), så att skuggan vid kanten är deterministisk. Saker som rasar på en utlösare. Datorspelarna: springa med kameran, hoppa över det som rasar, kasta på Mosslurven.
- *Webben, SDL och Mac:* region 6:s bilder från 6-1, plus högar som rasar och skuggan vid kanten. Ritningen är plattformsbanans, så det kostar som en vanlig bana på en 601, mindre än perspektivet.
- *Ljud:* saker som rasar, och musiken något fortare.
- *Sagoboksida:* `PAGE_GRYNING_JAKT` (Karl XV, *Norskt landskap i morgonbelysning*).

**4. Omfång: medel.** Jakten finns; kameran som rullar och skuggan är nya.

### 6-3 Mot soluppgången (möte)

*Byggd 2026-12-11.* En bild (`assets/levels/kullen_6_3.tmx`, `kind` `kulle`, `GOAL` 8) med tre högar av stulna saker, boet i mitten (`KULLE_PILE_X` i `core/tuning.h`), och reglerna i `core/kulle.c`. Mosslurven gömmer sig i boet. Talgoxen sitter på den hög han är i och piper, och ibland kikar han fram och kastar en mosstuss. Kastet knuffar men tar ingen häst. Den som står stilla vid hans hög i 0,6 s, eller träffar den med stål eller en kotte, skrämmer ut honom. Den som bara går förbi gör det inte. Han rusar till den hög som ligger längst bort på andra sidan, och han är fortare än båda. Den som väntar där får honom nästan. Han slingrar sig loss och springer till den hög som ligger längst från dem båda. Efter tre gånger sätter han sig, trött, med speldosan i knät, och musiken tystnar till bara speldosan. Efter 5 s är banan klar, och sagan går vidare till slutsidan. Datorspelarna klarar den alla på 27,6 s: den som är närmast högen ställer sig där, och den andra väntar där han kommer att springa. *Avvikelser från planen:* han springer inte i cirklar runt boet. Det finns ingen egen solnedgång i bilden. Alla sorters datorspelare spelar likadant, eftersom deras roller i 6-3 inte beror på vilken sorts spelare de är. Banan är något kortare än planens 30–60 s. Finalen är byggd i banans slut (2026-12-11, se PLAN_SPELET, fas D), och datorspelarna klarar hela banan på 56–60 s, med festen. *Återstår:* sagoboksidans målning, ett eget ljud när solen går upp, och att datorspelarna gör misstag här som människor gör.

**1. Idé och väsen.** Designdokumentet: "Jakt mot soluppgången, sedan försoning i stället för strid." Uppe på kullen kan Mosslurven inte springa längre. Det är spelets enda riktiga fångst.
- **En bild** på kullens topp, med hans bo av stulna saker. Han springer i cirklar runt boet, gömmer sig i högarna och kikar fram (animationerna finns), och talgoxen piper och visar var han är.
- **Ingen strid:** stål och kottar skrämmer honom ur gömstället men tar honom inte. Lasse och Majken måste komma åt honom från var sitt håll: den ena driver, den andra väntar där han kommer ut. Tre gånger nästan, och sedan sätter han sig ner, trött, och solen går upp.
- **Inga dalahästar står på spel:** sakerna han kastar knuffar men tar inga hästar. Här ska ingen förlora.
- Mötet leder direkt till finalen i fas D (de tre gåvorna, försoningen och festen). Utan finalen slutar det med en sagoboksida, `PAGE_END`, som i dag.

*Återanvänds:* mötets form, Mosslurvens animationer (kika fram, fly, försvinna), talgoxen, samarbetet från skogsrået (den ena håller, den andra tar). *Nytt:* Mosslurven som väsen i ett möte, och att mötet slutar i en fångst.

**2. Längd och svårighet.** 30–60 s. Lätt: det är slutet, inte en boss. Alla typer ska klara det i alla rundor.

**3. Nytt som måste byggas.**
- *Kärnan:* `core/kulle.c` med Mosslurvens tillstånd (springa runt, gömma sig, kika, sätta sig), fångsten och en ny `kind` (`kulle`, `GOAL` 7). Datorspelarna: ställa sig på var sin sida, som i mötet med skogsrået.
- *Webben, SDL och Mac:* toppen av kullen i gryning, boet och högarna. Mosslurven sittande och trött, en ny bild; "sorgsen", att räcka fram speldosan och dansen kom med finalen 2026-12-11.
- *Ljud:* solen som går upp: musiken tystnar till bara speldosan, som han håller.
- *Sagoboksida:* `PAGE_SOLUPPGANG` (Karl XV, morgonljuset), eller finalens första sida.

**4. Omfång: medel.** Litet i regler, men Mosslurven får nya rörelser, och slutet måste passa ihop med finalen.

### 1-F Skottkärran (färdbana, fas D enligt beslut 4)

*Byggd 2026-12-11, som 1-2; jakten är nu 1-3 (beslut 11).* Skottkärran är gruvvagnens kod med `vehicle` `barrow`. Banan (`assets/levels/tradgarden_1_2.tmx`) är 10 400 lång. Den har tre nya sorters hinder. Lasse lyfter kärran över en gärdesgård (`fence`) när han hoppar. En tvättlina (`line`) går över hela stigen och tar Majken om hon inte duckar. En höna (`hen`) schasas bort med nyckeln eller en kotte, eller så styr man runt den. Lasse styr fritt mellan de tre filerna, utan växlar. Det finns tre stulna ljud. Gamla sparfiler (före version 3) räknade banorna efter plats, så de flyttas nu via den gamla ordningen till rätt bana. Webbens och fartmätningens val av bana sker efter id. Provspelningen: alla klarar den på 35–36 s, och barnen använder 17 % av Trädgårdens natt (alla tre banorna tillsammans omkring 45 %). *Avvikelser:* ingen ko och ingen Tomte som vinkar; Majken skjuter inte själv bort hönorna (vem som helst kan). *Återstår:* egna ljud (kackel, gärdesgården, hjulet), sagoboksidans målning, och hönans fjädrar när den flaxar undan.

**1. Idé och väsen.** "Skottkärra nerför backen efter Mosslurven." Lasse kör, Majken sitter i kärran. Backen går genom gårdarna och ängen: gärdesgårdar, hässjor, hönor, en ko, tvättlinor. Tomten står vid kanten och vinkar med lyktan.
- Bakifrån, som gruvvagnen och med dess kod: ett gemensamt fordon. Lasse styr (fil) och hoppar, Majken duckar under tvättlinan (hon sitter högt) och skjuter bort hönorna.
- Lätt, eftersom det är spelets andra eller tredje bana: få hinder, en sak i taget, som 1-1.

**2. Längd och svårighet.** 30–35 s, lättast av färdbanorna. Trädgårdens 4 minuter räcker (i dag 22–30 % använt).

**3. Nytt som måste byggas.** *Kärnan:* fordonet `barrow` och hindren `fence`, `hen` och `line` i den omgjorda `ride.c`; banan läggs mitt i regionen och blir 1-2, och jakten blir 1-3 (beslut 11); sparfilens fasta id gör att inga sparade spel behöver flyttas. *Webben:* backen i perspektiv med `skymning`, kärran, hindren. *SDL och Mac:* samma perspektivritning som Bäcken och gruvvagnen; Trädgårdens block är redan störst (1,10 MB) och växer lite. *Ljud:* kärrhjulet som gnisslar, hönor som kacklar. *Sagoboksida:* `PAGE_KARRAN` (Zorns *Midsommardans*).

**4. Omfång: litet** efter gruvvagnen, medel om den byggs först.

### 2-F Glidflykten (färdbana, fas D enligt beslut 4)

*Byggd 2026-12-11, som 2-2; mötet med skogsrået är nu 2-3 (beslut 11).* Banan (`assets/levels/skogen_2_2.tmx`) är 5 400 px, en plattformsbana med `scroll` 100 px/s som börjar rulla efter 3 s. Ett frö som tas där räcker hela banan. Sjutton grenar högt uppe bär, och sex uppvindar lyfter. Fem granstammar är grindar utan häll (`gates`, ritade som stammar i Skogen) från y 240 ner till marken, så marken är ingen väg framåt. Den som faller går till uppvinden före nästa stam och glider upp i den. Den som hamnar vid bildens vänsterkant bärs vidare av vinden, också förbi en stam. Står den då på marken kostar det 1 % av natten, en gång för varje gång den blir efter. Fem kråkor flyger i luften, och skogsrået visar sig två gånger. Datorspelarna har lärt sig att ta ett frö, glida, hoppa från grenarnas ände och stanna i en uppvind tills de är högt uppe. Skogsråets lockelse släpper nu också när den andra sitter på offrets axlar, eller när vinden har burit offret långt bort från henne. Utan det fastnade Lasse mot en stam med Majken på axlarna. I 2-1 och 2-3 ändrade det inga siffror. Provspelningen: alla klarar banan på omkring 50 s och använder 33–35 % av Skogens natt, och barnen hela Skogen på omkring 60 %. *Avvikelser:* banan är en plattformsbana, inte en färdbana. Grenarna är sedan 2026-12-11 egna grantoppar: täta grenar att stå på, en topp och en stam ner till mossan (`spruceTop` i `platform/web/index.html`, fångade som banans stockar). Mosslurven springer på marken och glider inte. 50 s i stället för 40, eftersom datorspelarna ofta slås tillbaka av kråkorna. *Återstår:* vindens ljud och sagoboksidans målning.

**1. Idé och väsen.** "Glidflykt under ett jättelikt maskrosfrö mellan trädtopparna." Båda håller var sitt frö, högt i granskogen i midsommarnattens ljus.
- Från sidan (beslut 14), med kameran som rullar från 6-2: fröna och uppvindarna från `seed.c` som de är. Att hålla hopp glider, uppvindar lyfter, grantopparna är hinder och vilplatser.
- Kråkor flyger i vågor, och skogsrået sjunger från en topp och drar den som glider ensam mot sig, som i 2-1. Den andra tar den i handen genom att glida nära.
- Släpper man fröet faller man till en lägre gren och tar ett nytt frö; det kostar tid, aldrig en häst.

**2. Längd och svårighet.** 40 s. Lätt till medel. Skogens 4 minuter räcker (i dag 23–33 %).

**3. Nytt som måste byggas.** *Kärnan:* nästan inget utöver 6-2:s färdbana från sidan; fröet får räcka hela banan i stället för 10 sekunder. *Webben, SDL och Mac:* grantoppar i ett eget lager högt upp, med Skogens bilder; ritningen som en plattformsbana. *Ljud:* vinden. *Sagoboksida:* `PAGE_FROET`.

**4. Omfång: litet** efter 6-2.

### 4-F Ritten på bäckahästen (färdbana, fas D enligt beslut 4)

*Byggd 2026-12-11, som 4-2; lyktgubbarnas ringdans är nu 4-3 (beslut 11).* Banan (`assets/levels/myren_4_2.tmx`) är 6 400 px, en plattformsbana med `scroll` 60 px/s och hästen. Den som landar på hästens rygg sitter upp. Hästen väntar 2,5 s på den andra, som sitter bakom (`horse_t.rider2`). Den springer i 280 px/s och dyker i var och en av de fyra gölarna. Den som hoppar av i tid landar på gungflyna och tar sig över. Den som sitter kvar ramlar i och förlorar natt, inte en häst, som i alla banor med `scroll`. Hästen kommer upp 70 px bortom gölen efter 1,5 s, och efter den sista gölen stannar den före nära-fångsten. Datorspelarna har lärt sig att sitta upp och att vänta där hästen kommer upp. Provspelningen: alla klarar ritten på omkring 45 s. Den lugna och den ivriga människan använde 73 % av Myrens 5 minuter i 4-1–4-3. Enligt beslut 15 har Myren nu 6 minuter, och då använder de 63 % och barnen omkring 65 %. *Avvikelser:* vem som sitter fram beror på vem som kom upp först. *Mörkret, byggt 2026-12-11:* banan ligger i 4-1:s mörker. Lyktan ligger mellan spelarna och hästen vid starten, och den som bär den behåller den uppe på hästen (`bog.c`: i en bana med `scroll` ställs den inte ner där). Irrblossen över gölarna lyser upp vägen ner. Datorspelarna klarar ritten lika bra som förut, på omkring 45 s. Mörkret ovanpå den rullande bilden är inte mätt på en 601. *Återstår:* hovar och plask.

**1. Idé och väsen.** "Ritt på bäckahästen över tuvorna, hoppa av innan den når vattnet." Myren i mörker.
- Från sidan, med kameran som rullar. Båda sitter på hästen (Lasse fram, Majken bak med lyktan), och hästen springer i 280 px/s som i `horse.c`.
- Hästen vill ner i gölarna. Före varje göl drar den mot vattnet; båda måste hoppa av i tid och landa på tuvor (gungflyn), och hästen kommer upp på andra sidan och de sitter upp igen. Den som sitter kvar ramlar i och förlorar tid, inte en häst.
- Irrblossen lyser upp vägen; utan dem syns bara lyktans sken.

**2. Längd och svårighet.** 40–45 s. Medel, eftersom Myren redan är svårast. Myren använder 31–45 % av sina 5 minuter för datorspelarna, och de människolika är långsammare; en ritt till på 45 s tar 15 % till. Använder de människolika mer än två tredjedelar av Myrens tid får Myren 6 minuter (beslut 15).

**3. Nytt som måste byggas.** *Kärnan:* hästen med två ryttare och lyktan, och dess väg mot vattnet längs en bana i stället för till en enda sjö. *Webben, SDL och Mac:* hästen med två ryttare; mörkret som i 4-1 (`draw_darkness`), ovanpå en rullande bild, vilket inte är mätt på en 601. *Ljud:* hovar, plask. *Sagoboksida:* `PAGE_HASTEN` (Kittelsens *Nøkken som hvit hest*).

**4. Omfång: medel.** Mest för att hästen ska bära två och för mörkret.

### Sammanfattning

| Bana | Sort | Fas | Ny mekanik | Mac-risk | Omfång |
| --- | --- | --- | --- | --- | --- |
| 5-2 Bergtrollet | möte | C | klockan som ringer, trollet | liten | medel |
| 5-3 Gruvvagnen | färdbana bakifrån | C | ett fordon för båda, växlar, bjälkar | **stor:** perspektivet är omätt | stort |
| 6-1 Kullen | plattformsbana | C | ny region, ljudställen, krypandet | liten (som andra banor) | stort |
| 6-2 Gryningsjakten | färdbana från sidan | C | kameran rullar, skuggan knuffar | liten | medel |
| 6-3 Mot soluppgången | möte | C | fångsten | liten | medel |
| 1-F Skottkärran | färdbana bakifrån | D | kärran (från 5-3) | som 5-3 | litet |
| 2-F Glidflykten | färdbana från sidan | D | fröet hela banan (från 6-2) | liten | litet |
| 4-F Bäckahästen | färdbana från sidan | D | två ryttare, mörker | mörker som rullar | medel |

## 4. Byggordning

**Fas C (fem banor, så att spelet går att spela igenom):**

1. *Gjort 2026-12-11 i modellen, se PRESTANDA.md; mätningen på en riktig Mac återstår.* **Mät färdbanan på Mac.** Lägg till en körning av Bäcken 3-2 i `msnt_bench` och mät den i Infinite Mac och helst på en riktig 601, innan gruvvagnen byggs. Om perspektivet är för tungt ska det ändras innan två färdbanor till bygger på det. Litet arbete.
2. **5-2 Bergtrollet.** Kyrkklockan väntar redan i slutet av 5-1, och berättelsen hänger i luften tills den används. Mötet följer ett känt mönster, och klockan återanvänder stenen. Det ger också näverluren till musiken.
3. **5-3 Gruvvagnen.** Gör om `ride.c` för flera fordon här, med Bäcken som första fall och oförändrade kontrollsummor. Berget blir då en hel region, och fas C:s första region är klar.
4. **6-1 Kullen.** Den nya regionen: bakgrund, palett och block, och krypandet (beslut 13), som också ger 5-1 sin springa. Allt i 6-2 och 6-3 använder dess bilder, så den måste komma först i regionen.
5. **6-2 Gryningsjakten.** Bygger färdbanan från sidan, som sedan bär två av fas D:s tre färdbanor.
6. **6-3 Mot soluppgången.** Sist, eftersom den ska passa ihop med finalen. Efter den går spelet att spela igenom, och fas C är klar.

**Fas D (tre banor):**

7. **1-F Skottkärran**, med gruvvagnens fordonskod.
8. **2-F Glidflykten**, med 6-2:s färdbana från sidan.
9. **4-F Bäckahästen**, sist, eftersom den är svårast att rita (mörker som rullar) och ligger i den redan svåraste regionen.

Banorna i fas D läggs mitt i sina regioner och får nya nummer (beslut 11). Med sparfilens fasta id behöver inga sparade spel flyttas, så de kan släppas en i taget.

**Samordning med bonusbanorna:** de ändrar `core/campaign.c`, sparblocket och `assets/levels/levels.c`. Banorna här bör börja efter att det arbetet har kommit in, och 5-2 och 5-3 kan läggas sist i `LEVELS` utan att röra sparfilens version.

**Ungefärlig storlek** i PLAN_SPELET.md:s arbetsomgångar: Berget färdigt 3–4, Kullen 5–6 (ny region och spelets slut), fas D:s färdbanor 3–4.

## 5. Besluten

Numren fortsätter efter beslut 1–6 i PLAN_SPELET.md. *Besvarade 2026-12-11: rekommendationerna följs.* Där frågan inte hade någon uttalad rekommendation står det nedan vilket svar som gäller och varför.

**7. Omfånget.** *Besvarad: fem banor nu.* Beslut 4 gäller. Fas C bygger 5-2, 5-3, 6-1, 6-2 och 6-3; skottkärran, glidflykten och bäckahästen kommer i fas D. (Valdes bort: alla åtta i fas C.)

**8. Kullens färdbana och möte.** *Besvarad: jakten och fångsten skiljs åt.* 6-2 är jakten, en färdbana från sidan där kameran rullar. 6-3 är fångsten på toppen, en kort bild utan dalahästar på spel som leder till finalen. (Valdes bort: att slå ihop dem och låta finalen vara regionens möte.)

**9. Kyrkklockan mot bergtrollet.** *Besvarad: Lasse bär klockan.* Han bär den som en sten och ställer den nära trollet. Stål eller en kotte på klockan ringer den, och det räknas när trollet vrålar. (Valdes bort: en ställning som Majken når från tornet, och en klocka som ringer medan Lasse springer.)

**10. Gruvvagnen.** *Besvarad: en vagn för båda.* Majken lägger om växlarna, Lasse duckar under bjälkarna och båda hoppar vid glapp. (Valdes bort: en vagn var.)

**11. Färdbanornas plats, numren och sparfilen.** *Besvarad:*
- **Plats:** mitt i regionen, i designdokumentets ordning: plattformsbana, färdbana, möte. Mosslurven flyr nerför backen och sedan över ängen.
- **Numren:** banorna numreras efter sin plats, som de alltid har gjort. När färdbanorna kommer i fas D blir skottkärran 1-2, glidflykten 2-2 och bäckahästen 4-2, och jakten, skogsrået och ringdansen blir 1-3, 2-3 och 4-3. Det följer av platsen och stämmer med tabellen över målningar i PLAN_SPELET.md, som redan talar om 1-3 och 2-3. Omnumreringen görs i samma commit som färdbanan i regionen, inte före, så att dokumenten stämmer med spelet hela tiden. Fram till dess heter de nya banorna 1-F, 2-F och 4-F i den här planen.
- **Sparfilen:** sparblocket sparar ett fast id per bana (region och plats i regionen) i stället för platsen i `LEVELS`, så att nya banor aldrig behöver flytta gamla sparade spel. Det görs i samma version som bonusbanornas (version 3, 40 byte), och måste stämmas av med bonussessionen innan den släpper version 3. Om version 3 redan har släppts blir det version 4, en gång för alla.

**12. Näverluren.** *Besvarad: en sjunde kanal.* Näverluren spelar långa toner i B-delen. Mixningen blir lite tyngre på en 601, så den mäts i `msnt_bench` eller på Mac när kanalen finns. (Valdes bort: att dela kanal med visselpipan.)

**13. Krypandet.** *Besvarad: byggs med 6-1.* Planen ställde frågan utan rekommendation, men lutade åt att bygga det nu: springan i 5-1 väntar redan, och designdokumentet gör krypandet till Majkens kännetecken och till ett sätt för Mosslurven att slippa undan. Kullen får alltså en springa där Majken kryper igenom och öppnar från andra sidan, och springan i 5-1 byggs samtidigt. Datorspelaren som Majken ska klara båda, så att den som spelar Lasse ensam kommer igenom. 6-1 blir något större av det.

**14. Färdbanor från sidan.** *Besvarad: ja.* Gryningsjakten 6-2, glidflykten och bäckahästen blir färdbanor från sidan, där kameran rullar av sig själv. Gruvvagnen och skottkärran ses bakifrån, som Bäcken.

**15. Regionernas tid.** *Besvarad: provspelningen avgör.* Planen gav ingen rekommendation. Berget behåller 8 minuter och Kullen 6. Myren behåller 5 minuter tills bäckahästen finns; om de människolika datorspelarna (eller människor) då använder mer än två tredjedelar av Myrens tid i rundor som klaras, höjs den till 6 minuter (`REGION_NIGHT_S` i `core/tuning.h`).

### Vad besluten ändrar i planen ovan

- 6-1 Kullen får krypandet och springorna (beslut 13), också springan i 5-1. Omfånget är fortfarande stort.
- Fas C:s ordning är oförändrad. Sparfilens fasta id (beslut 11) görs tillsammans med bonusbanornas version 3 och behövs först i fas D, men ska vara på plats innan den första färdbanan i fas D läggs in.
- PLAN_SPELET.md bör få en hänvisning till besluten här när bonussessionen är klar med den filen.
