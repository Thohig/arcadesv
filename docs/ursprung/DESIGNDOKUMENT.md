# Arcade Sverige – spelidéer för Mac OS 7 PPC

Dec 9, 2026 · Stefan

## Översikt

Huvudförslaget är **Arcade Sverige**: ett sidoskrollande arkadspel för Mac OS 7 på PowerPC där två spelare jagar en tjuv genom nordisk folktro under en enda midsommarnatt. Inspirationen är Arcade America (7th Level, 1996): korta platformsbanor, tecknad humor och en resa genom ett lands stereotyper. Storyn är inspirerad av Dunderklumpen och nordiska sagoväsen.

| Koncept | Idé | Status |
| --- | --- | --- |
| 1. Arcade Sverige | Midsommarnattsjakt genom nordisk folktro | Huvudspår, utvecklat nedan |
| 2. Arcade Europa – Interrail '96 | Tågluff med kartval mellan städer | Reserv |
| 3. Arcade Nostalgia | En rymd muspekare inne i en Mac | Reserv |

## Så blev det i spelet (läget 2026-12-11)

Dokumentet nedan är den ursprungliga designen. Under bygget har några beslut ändrats. Det som gäller står i [PLAN_SPELET.md](../planer/PLAN_SPELET.md); här är de avvikelser som en läsare av designen behöver känna till.

| Designen säger | I spelet | Varför |
| --- | --- | --- |
| En komplett bukett per region ger ett extraliv och öppnar bonusbanan | Alla sju sorter i en bana ger båda alla dalahästar tillbaka. Buketten börjar tom i varje bana. Bonusbanorna öppnas av något annat (se fas D i planen) | Spelet har inga extraliv, bara dalahästar |
| Tre kast per region med stålnyckeln | Ingen gräns: nyckeln flyger som en bumerang och kommer tillbaka | Besvarat 2026-12-10 |
| Varje återfunnet ljud lägger till ett instrument | Varje *möte* lägger till ett instrument: klockorna efter jakten 1-2, koskällan efter skogsrået, fiolen efter Näcken, visselpipan efter lyktgubbarna, näverluren efter bergtrollet. Nära-fångsterna ger ljud som räknas i HUD:en | Med ett instrument per ljud var musiken full redan efter Trädgården |
| Näcken släpper kyrkklockan / den återfunna kyrkklockan ringer mot bergtrollet | Näcken ger en av Mosslurvens små klockor. Kyrkklockan tappar Mosslurven i slutet av Berget 5-1, och den ringer mot trollet i 5-2 | Beslut 2026-12-11: klockan hittas nära där den används |
| Fickuret visar en enda natt från skymning till gryning | Natten i etapper: varje region äger en sjättedel av urtavlan och har en egen tid (4–8 minuter). Tar tiden slut kallnar spåret och regionen börjar om | Beslut 2026-12-11: den som kom sent till en region kunde fastna där |
| Banlängd 1–3 minuter | Plattformsbanorna tar 1–2 minuter för vana spelare; regionens tid räcker för alla dess banor | |
| Irrbloss lockar ut i gungflyn | Irrblossen svävar i en åtta och lyser upp mörkret; gungflyn sjunker under den som står still. Ingen lockning | Skogsrået lockar redan |
| En gemensam palett för hela spelet | En palett per region: 96 gemensamma färger för figurer och föremål, resten från regionens bilder. Paletten byts bakom sagoboksidan | Beslut 3, 2026-12-09 |
| 8–12 MB minne | Partitionen är 7 MB; regionernas bilder läses en i taget från resursfilen | Mäts på riktig Mac innan den ändras |
| 22 kHz 8-bit `snd `-resurser, musik som MOD | Musik och ljudeffekter syntas i heltal (`platform/common/music.c`, `sfx.c`), samma bytes på alla plattformar | Korsspel och liten diskavbild |
| Svensk och engelsk text | Bara svenska | Beslut 2026-12-10 |
| CodeWarrior | Retro68 (gcc) | |
| Relä i molnet | Relä på hemnätverket (`tools/relay/relay.mjs`); GitHub Pages kan inte köra det | |

## Koncept 1: Arcade Sverige – Midsommarnattens tjuv

Det är midsommaraftonskväll. Medan familjen dansar kring stången smyger Mosslurven, ett ensamt och mossigt skogsväsen, in i huset och stjäl farmors speldosa: en gammal, nött trälåda som gått i arv i generationer och som spelar familjens midsommarvisa. Pappa Lasse och dottern Majken följer spåret av mossa ut i skogen.

De har till soluppgången på sig. Då stängs midsommarnattens trolldom, och speldosan blir kvar under Mosslurvens kulle för alltid.

Mosslurven visar sig inte vara elak utan ensam: han samlar på saker som låter för att slippa tystnaden i skogen. Finalen är därför ingen strid utan en försoning. Speldosan kommer hem, och Mosslurven bjuds in till midsommarfesten.

Storyn är inspirerad av stämningen i Dunderklumpen, med en midsommarnatt där naturens väsen vaknar. Figurerna och handlingen är egna.

- **Stulna ljud:** längs vägen hittar spelarna andra saker som Mosslurven tagit, som koskällor, visselpipor och en kyrkklocka. Varje återfunnet ljud lägger till ett instrument i musiken, så soundtracket växer under resan.
- **Sju sorters blommor:** enligt folktron plockar man sju sorters blommor på midsommarnatten. En komplett bukett per region ger ett extraliv och öppnar regionens bonusbana.
- **Stål:** farfars gamla stålnyckel. Folktron säger att stål skyddar mot väsen, så den kastas för att få dem att vika undan. Tre kast per region.
- **Tid:** farfars gamla fickur sitter i HUD:ens hörn och visar hur långt natten har gått, från skymning till gryning. Urtavlan har en sol och en måne i stället för siffror, tickandet blir högre när gryningen närmar sig och locket slår igen med ett klick när en region är klar.
- **Mellan banorna:** en sida ur farmors sagobok med en tecknad gag och berättarröst.
- **Struktur:** 6 regioner med 3 banor vardera: en plattformsbana, en färdbana och mötet med regionens väsen.
- **Banlängd:** 1–3 minuter, med en hemlig bonusbana per region.
- **Humor:** idle-animationer, pappas dåliga skämt och Majken som himlar med ögonen.

### Jakten: alltid nästan

Spelarna ska hela tiden vara nära att fånga Mosslurven men aldrig riktigt lyckas, förrän i gryningen vid kullen. Det är spelets drivkraft.

- **Varje bana slutar med en nära-fångst:** han syns precis framför spelarna och slipper undan i sista stund. Han kryper genom en springa som pappa är för stor för, eller Majken får tag i svansen men står kvar med bara en mosstofs i handen.
- **Han tappar alltid något:** vid varje nära-fångst tappar han ett av de stulna ljuden. Det blir spelarnas belöning och lockar dem vidare.
- **Gummibandsjakt i färdbanorna:** han håller sig alltid strax framför. Kommer spelarna efter saktar han in, kommer de för nära ökar han.
- **Spår att följa:** klockornas klang, mossa på marken, en tappad svamp och talgoxens pip.
- **Han vill nästan bli fångad:** han tittar bakåt, tvekar och väntar ibland en sekund för länge. Det är en tidig ledtråd till att han är ensam, inte elak.
- **Upplösningen:** i gryningen kan han inte springa längre. Den första riktiga fångsten blir försoningen.

### Två spelare på samma tangentbord

Spelet ska gå att spela två på samma tangentbord, i samarbete på en delad skärm.

- **Spelare 2:** Majken, Lasses dotter. Hon är liten och snabb och kryper genom smala springor. Pappa Lasse är tung, kan lyfta stenar och bära Majken över vatten.
- **Kamera:** en gemensam skärm som följer mittpunkten mellan spelarna. Den som hamnar utanför bild svävar tillbaka i en bubbla efter några sekunder.
- **Delat och eget:** blommor, stål och återfunna ljud är gemensamma, medan liv räknas per spelare. HUD:en får en hörna per spelare.
- **Samarbete:** spelarna kan stå på varandras axlar för att nå högre, och bossarna får mer liv i tvåspelarläge.
- **Valfritt tävlingsläge:** den som plockar flest blommor på en bana vinner sagoboksidan.

|  | Spelare 1 (Lasse) | Spelare 2 (Majken) |
| --- | --- | --- |
| Gå | A / D | ← / → |
| Klättra, ducka | W / S | ↑ / ↓ |
| Hoppa | Control | Return (eller 0 på numeriska tangentbordet) |
| Kasta stål | Tab | Enter på numeriska tangentbordet, alternativt . |
| Paus | Esc | Esc |

Tekniska krav:

- Läs tangenterna med `GetKeys` varje bildruta i stället för keyDown-händelser, eftersom händelser bara ger en tangent i taget med autorepeat.
- Undvik Shift som speltangent: många ADB-tangentbord skiljer inte vänster och höger Shift åt.
- Undvik Command, som krockar med menygenvägar.
- Testa ghosting på vanliga tangentbord (Apple Extended Keyboard II, AppleDesign Keyboard och PowerBook), eftersom ADB-tangentbord kan tappa vissa kombinationer av tre eller fler samtidiga tangenter.
- Gör tangenterna omkonfigurerbara i en inställningsdialog och spara dem i en preferensfil.
- PowerBooks saknar ofta numeriskt tangentbord, så spelare 2 behöver ett alternativ utan det.

## Regionerna

Resan går under en enda natt, från trädgården genom skog, vatten, myr och berg fram till Mosslurvens kulle. Varje region har ett väsen ur nordisk folktro.

**Resrutten under en natt:** 1. Trädgården och ängen → 2. Skogen → 3. Tjärnen → 4. Myren → 5. Berget → 6. Mosslurvens kulle.

| # | Region | Väsen | Mekanik | Möte |
| --- | --- | --- | --- | --- |
| 1 | Trädgården och ängen | Tomten (hjälpare) | Introduktionsbana kring midsommarstången. Tomten visar spåret av mossa och ger tips. | Jakt: Mosslurven flyr in i skogen |
| 2 | Skogen | Skogsrået | Stigar som ser rätt ut leder fel, och rået lockar bort en spelare i taget från den andra. | Vänd skogsrået om så att den ihåliga ryggen syns, då flyr hon |
| 3 | Tjärnen | Näcken och bäckahästen | Vattenbana där näckrosbladen rör sig i takt med näckens fiol. Bäckahästen går att rida men försöker springa ner i vattnet, så man måste hoppa av i tid. | Kasta stål i vattnet när fiolen tystnar. Näcken släpper då en av de stulna klockorna |
| 4 | Myren | Lyktgubbar (irrbloss) | Mörk bana där den ena spelaren bär lyktan. Irrbloss lockar ut i gungflyn. | Lyktgubbarnas ringdans: följ rätt ljus |
| 5 | Berget | Vittror och bergtrollet | Grottor där vittrorna bor. Stör man dem rasar gångarna. | Ring den återfunna kyrkklockan, för bergtrollet tål inte klockklang |
| 6 | Mosslurvens kulle | Mosslurven | Kullen är full av stulna saker som låter, och banan förändras när ljuden återförs. | Jakt mot soluppgången, sedan försoning i stället för strid |

Maran kan bli en hemlig drömbana: står spelarna stilla för länge rider hon dem in i en baklängesvärld.

### Baninspiration: Hugo och Rummel och Rabalder

Färdbanorna och hinderbanorna hämtar inspiration från två av 90-talets nordiska barnspel.

- **Färdbanor (Hugo):** banan rusar framåt av sig själv och spelaren har bara två eller tre knappar: hoppa, ducka, byta fil. Hinder kommer i ett fast mönster som går att lära sig, och varje krasch får en kort, rolig animation. Passar två spelare på ett tangentbord perfekt.
- **Hinderbanor med samlarföremål (Rummel och Rabalder):** fart genom trånga passager på något märkligt fordon, där man plockar godis och extraliv längs vägen. Krascher kostar tid och en gag, aldrig hela banan.

| Region | Färdbana |
| --- | --- |
| 1. Trädgården och ängen | Skottkärra nerför backen efter Mosslurven |
| 2. Skogen | Glidflykt under ett jättelikt maskrosfrö mellan trädtopparna |
| 3. Tjärnen | Näckrosbladsflotte nerför bäcken, med Näckens virvlar som suger in den som styr fel |
| 4. Myren | Ritt på bäckahästen över tuvorna, hoppa av innan den når vattnet |
| 5. Berget | Gruvvagn genom vittrornas gångar, med växlar som spelare 2 lägger om |
| 6. Mosslurvens kulle | Jakt i gryningsljuset mot kullen |

Finalen lånar Hugos repval: framme vid kullen väljer spelarna en av tre gåvor att ge Mosslurven. Fel gåva ger en rolig scen och ett nytt försök, rätt gåva (speldosans egen melodi, spelad på de återfunna ljuden) avslutar spelet.

## Reservkoncept

### Koncept 2: Arcade Europa – Interrail '96

Spelaren har ett tågkort och ska hinna med en avgång i varje stad. Mellan banorna väljer man rutt på en karta, så ordningen blir ett litet strategiskt val.

- Schweiz: rullande ostar som hinder.
- Amsterdam: cykelkaos.
- Spanien: siesta – fienderna somnar om du väntar.

### Koncept 3: Arcade Nostalgia – inne i datorn

En meta-resa där spelaren är en muspekare som rymt och tar sig från Skrivbordet genom Systemmappen till Papperskorgen.

- Kontrollpaneler: reglage som blir plattformar.
- Extensions-konflikter: ikoner paraderar förbi vid uppstart, och fel ikon kraschar banan.
- Bombrutan som boss.
- Rebuild Desktop: banan byggs om bit för bit.

## Grafisk stil

Stilen ritas i vektor och görs om till 256-färgers bitmappar när spelet byggs, på samma sätt som 7th Levels tecknade spel.

### Vald stil: tusch och lavering

Spelet ritas i tusch och lavering, men i en vuxen, målerisk stil snarare än barnbok. Förebilderna är John Bauers och Theodor Kittelsens sagoillustrationer.

- **Palett:** dämpade grågröna, gråbruna och ockra toner. Inga rena, klara färger.
- **Ljus:** stark stämning med dimma, skymning och ofta en enda varm ljuskälla, som speldosans sken.
- **Proportioner:** naturliga och tunga, inte runda och söta. Ögonen är små och mörka med en ljusglimt, aldrig stora vita serieögon.
- **Linje:** tunna, brutna tuschlinjer och skuggning med streck och korsstreck i stället för tjocka konturer.
- **Textur:** hår och skägg av hundratals tunna strån, akvarell som flyter ut och samlas i kanterna, synligt papper och en mörk vinjett.

Figurerna hålls ändå läsbara i spelet: tydlig siluett mot en ljusare bakgrund, och bakgrunderna får en egen palett per region.

![Stilnyckel i vuxen stil: Mosslurven i en dimmig granskog i skymningen, med speldosan som enda varma ljus](images/10_mosslurven_vuxen.png)

Skisserna under Skisser är gjorda i en tidigare, mer barnboksaktig riktning. De visar story och komposition, men ska ritas om i den här stilen.

Kännetecken att hålla fast vid:

- Svarta tuschkonturer med lite ojämn tjocklek, cirka 3–4 px vid 640×480.
- Platta cel-färger med högst ett skuggsteg.
- Mörk vinjett runt en ljusare mittdel, målad direkt i bakgrunden.
- Sneda, skeva former där inget är helt rakt.
- Överdrivna figurer med stora huvuden och tydliga siluetter.

Arbetsflöde:

1. Rita i vektor (Illustrator, Inkscape eller Affinity).
2. Rasterisera varje animationsruta till PNG.
3. Kvantisera allt till en gemensam 256-färgspalett, med 10–16 platser reserverade för konturer och mörka toner.
4. Konvertera till PICT eller en egen spriteresurs med 1-bitarsmask för transparens.

Pixelgrafik direkt fungerar också, men drar stilen mot Commander Keen eller Lemmings – skarpare och mindre tecknad.

### Alternativa grafikstilar

Sex stilar att välja mellan. Alla ryms i 256 färger på en PowerPC 601, men de skiljer sig i arbetsinsats och känsla.

| Stil | Kännetecken | Fördel | Nackdel |
| --- | --- | --- | --- |
| 1. Tecknad tusch | Svarta konturer, platta cel-färger, mörk vinjett | Närmast Arcade America; tydliga siluetter | Mycket handritad animation |
| 2. Pixelgrafik | 320×240 uppdubblat, cirka 64 färger, skarpa kanter | Snabbast att rita och blitta; lätt att ändra | Mindre tecknad humor i ansiktsuttryck |
| 3. Förrenderad lera | Modellerat i 3D eller fotograferad lera, mjuka högdagrar | Unik och påkostad känsla | Tunga sprites; svårt att hålla paletten |
| 4. Pappersklipp | Urklippta platta former, vita kanter, lätt sneda | Billig animation: delar roteras i stället för att ritas om | Kan kännas stel i snabba hopp |
| 5. Kurbits och folkkonst | 4–6 färger, dalmålningsmönster, ornamenterade ramar | Tydligt svensk; liten palett passar 8-bit perfekt | Nischad stil; svår att göra rörlig |
| 6. Klassisk 1-bit | Svartvitt med raster, som tidiga Mac-spel | Går på allt, minimal minnesåtgång, stark nostalgi | Begränsad läsbarhet i fartfyllda banor |

Stilarna går att blanda: till exempel pappersklipp för figurer mot kurbitsbakgrunder, eller 1-bit för vykortsskärmarna och färg i själva spelet.

## Skisser

Skisser i den valda stilen, i storyns ordning.

**Karaktärer.** Pappa Lasse är stor och tung och bär stålnyckeln. Majken är liten och snabb, med blomkrans. Mosslurven är rund och mossig, med en svamp på huvudet och långa armar.

![Karaktärsblad med pappa Lasse, Majken och Mosslurven](images/02_karaktarer.png)

**Mosslurven, slutlig design.** Ett troll i John Bauers anda: stor och hopsjunken, med långa armar, lång hängande näsa och små snälla ögon. Han har bar överkropp, bara byxor med lappar och fransiga ben, och ett bälte av en vriden rot där de stulna klockorna hänger. Håret och skägget är långa, ovårdade och toviga och faller ner över ryggen nästan till marken, fullt av kvistar, lav, en svamp och talgoxen som bor där. Färgerna är Bauers dämpade gråbruna och mossgröna toner mot en dimmig skog. Den här designen ersätter den runda Mosslurven i karaktärsbladet.

![Mosslurven som troll i John Bauers anda: bar överkropp, lappade byxor, långt tovigt hår och skägg, vandringsstav och den gamla speldosan](images/08_mosslurven_bauer.png)

**Mosslurven, detaljer.** Små saker som berättar vem han är utan ord:

- **Skogen bor i håret:** kvistar, lavfläckar och en röd svamp sitter i det toviga håret, och talgoxen har bosatt sig på hans huvud. Den är hans enda sällskap och kan bli spelarnas tips om vart han tagit vägen.
- **Samlarens småsaker:** en röd tygbit är knuten vid vandringsstaven, och de stulna klockorna hänger i rotbältet.
- **Ansiktet:** lång hängande näsa med en vårta, tunga ögonbryn, påsar under ögonen och stora öron som sticker ut ur håret. Han ser gammal och trött ut snarare än farlig.
- **Kroppen:** bar, hängande mage med lite brösthår, stora bara fötter och lappade byxor med fransiga ben.
- **Speldosan:** en gammal trälåda som gått i arv i generationer. Träet är mörkt och repigt, mässingshörnen har ärgat, lockets insida har ett blekt, fläckigt papper och framsidan ett nött snidat medaljongmotiv. Uppdragningsnyckeln sitter på sidan.

![Närbild på Mosslurven: talgoxen och svampen i håret, den hängande näsan och speldosan i handen](images/09_mosslurven_bauer_narbild.png)

**Midsommarafton.** Familjen dansar kring stången medan Mosslurven smyger ut genom huset med farmors speldosa.

![Midsommarafton: Mosslurven smyger ut med speldosan medan familjen dansar kring midsommarstången](images/03_midsommarafton.png)

**Tjärnen.** Näcken spelar fiol på en sten i månskenet, och pappa och Majken hoppar mellan näckrosbladen i takt med musiken.

![Näcken spelar fiol medan pappa Lasse och Majken hoppar mellan näckrosblad](images/04_nacken.png)

**Mosslurvens kulle.** I gryningen når de kullen, där de stulna klockorna hänger. Mosslurven håller speldosan och ser mer ledsen än farlig ut.

![Mosslurven med speldosan framför sin mossiga kulle i gryningen](images/05_mosslurvens_kulle.png)

## Animationer för Mosslurven

Mosslurven behöver tio animationer, räknat med 12 bildrutor per sekund så att det går runt på en PowerPC 601. Små detaljer som blink, klockor och talgoxen läggs som egna, små sprites ovanpå kroppen, så att hela figuren inte behöver ritas om för varje rörelse.

| Animation | När | Rutor | Rörelse |
| --- | --- | --- | --- |
| Viloläge | Står still | 8, loop | Andning, blink, svansen vippar, klockorna dinglar, svampen gungar, talgoxen hoppar, toner stiger ur speldosan |
| Lunka | Går undan i banorna | 8, loop | Tung, vaggande gång med staven. Håret svajar och klockorna klingar i takt, så spelarna kan spåra honom på ljudet |
| Fly | När spelarna kommer nära | 6, loop | Framåtböjd, speldosan tryckt mot bröstet, staven som ett tredje ben |
| Kika fram | Gömmer sig bakom träd och stenar | 4 + 4 | Bara näsan och ögonen syns. Talgoxen avslöjar gömstället |
| Skrämd av stål | Träffas av stålnyckeln | 6 | Rycker till, skyddar speldosan med kroppen, håret reser sig och han backar |
| Snubbla | Krasch i färdbanorna | 8 | Tappar nästan speldosan och fångar den i sista stund |
| Försvinna | Slutet av en bana | 6 | Kliver in i dimman eller sjunker ner i mossan tills bara svampen syns |
| Sorgsen | Finalen vid kullen | 8, loop | Sjunker ihop, tittar ner på speldosan, en tår faller |
| Räcka fram speldosan | Försoningen | 10 | Tvekar, sträcker fram lådan med båda händerna, ler försiktigt |
| Dansa | Midsommarfesten i slutet | 8, loop | Klumpig ringdans, klockorna klingar och talgoxen flyger runt honom |

Talgoxen får egna sprites: hopp (4 rutor), vingflax (6 rutor) och ett pip som varnar spelarna när Mosslurven är i närheten.

**Gå (8 rutor, 0,9 s per cykel).** Tung, vaggande lunk: kroppen gungar ±3° och studsar lätt, fötterna lyfts växelvis, klockorna slänger i takt och svansen vippar åt motsatt håll.

![Gå-animation för Mosslurven i 8 rutor](images/11_ga_sprite.png)

**Spring (6 rutor, 0,5 s per cykel).** Studsande galopp: kroppen trycks ihop och sträcks ut, gungar ±6°, fötterna lyfts högt, svansen står rakt ut och talgoxen flyger upp från staven och fladdrar ovanför honom.

![Spring-animation för Mosslurven i 6 rutor](images/12_spring_sprite.png)

Rutorna är ritade framifrån för att visa rytm och tyngd. I ett sidoscrollande spel behöver gå och spring även ritas i profil.

## Figurer i profil: gå, spring och hopp

Alla tre figurer är nu ritade i profil i samma tecknade stil som Mosslurven, med tjocka tuschkonturer, platta laveringstoner och stora vita ögon. Varje figur är uppbyggd av delar (lår, smalben, fötter, armar, bål, huvud) som roteras för att skapa rörelserna. De har testats i en spelbar prototyp med två spelare på samma tangentbord.

- **Pappa Lasse:** blå keps, rödrutig flanellskjorta, hängslen, stort rödbrunt skägg och röd potatisnäsa. Farfars fickur hänger i en kedja på magen, och stålnyckeln håller han i handen.
- **Majken:** blomkrans, en lång fläta med rött band som fladdrar bakom henne, fräknar, gul klänning, röda stövlar och en korg med midsommarblommor.
- **Mosslurven:** i profil syns den långa näsan, svansen, rotbältet med klockorna och speldosan som han håller tryckt mot sig.

|  | Gå | Spring | Hopp |
| --- | --- | --- | --- |
| Pappa Lasse | 95 px/s, lugna kliv | 185 px/s, framåtlutad | 330, lägst av de tre |
| Majken | 110 px/s | 215 px/s, flätan fladdrar | 370, högst |
| Mosslurven | 100 px/s, vaggande | 240 px/s, snabbast | 330 |

Gå blir spring om spelaren håller in riktningsknappen i drygt en halv sekund. I hopp viks benen upp och armarna åker upp, och figuren trycks ihop lite när den landar.

![Pappa Lasse, Majken och Mosslurven i profil som går](images/13_profil_ga.png)

![Pappa Lasse, Majken och Mosslurven i profil som springer](images/14_profil_spring.png)

![Pappa Lasse, Majken och Mosslurven i profil mitt i ett hopp](images/15_profil_hopp.png)

## Attacker

Attackerna skrämmer bort väsen i stället för att döda dem, i linje med folktron om att stål skyddar och med slutets försoning. Alla attacker nedan finns i prototypen.

| Figur | Attack | Knappar i prototypen | Effekt |
| --- | --- | --- | --- |
| Pappa Lasse | Stålnyckelkast | E | Nyckeln flyger som en bumerang och kommer tillbaka. Små väsen den passerar skräms bort. En nyckel åt gången |
| Pappa Lasse | Magplask | S i luften | Tung landning som skakar marken. Väsen i närheten ramlar omkull |
| Pappa Lasse | Farfars fickur | S + E på marken | Alla väsen och Mosslurven står still i 3 sekunder medan natten rusar (6 procent av områdets natt). Den som hinner fram till Mosslurven tar ett stulet ljud ur hans säck, en gång per fickur |
| Majken | Slangbella med kottar | Enter | Snabba skott, högst tre i luften. Väsen ramlar, kråkor skräms bort |
| Majken | Glidtackling | ↓ i spring | Glider fram lågt och knuffar bort väsen i vägen |
| Majken | Maskrosblås | ↓ + Enter på marken | Ett moln av maskrosfrön som sövar alla väsen det når i 3,5 sekunder |

- **Små väsen i prototypen:** vittror som patrullerar mark och stockar, grodor som hoppar och kråkor som flyger i vågor. När de skräms bort tappar de ibland en blomma, som räknas mot de sju sorternas bukett.
- **Om ett väsen träffar spelaren** knuffas figuren bakåt och blinkar en stund, men förlorar inget liv. Det håller tempot uppe i jakten.
- **Mosslurven** kan aldrig skadas. Träffas han av stål, en kotte eller ett magplask blir han skrämd, skuttar undan och tappar ett stulet ljud.
- **Senare:** axelkastet, där pappa kastar upp Majken, och läget där hon sitter på hans axlar och skjuter.

## Gränssnitt i allmogestil

Gränssnittet ligger ovanpå spelfönstret som tre smala, låga skyltar i svensk allmogestil, utan egen rad: en för pappa Lasse uppe till vänster, en för Majken uppe till höger och en i mitten med blommor, fickur och stulna ljud. Skyltarna är gräddvita med röd kant och en tunn turkos linje inuti, med platta färger, tulpaner och rankor. De tar bara cirka 45 pixlar i höjd, och resten av skärmen är spelyta.

- **Porträtt:** varje figur har ett porträtt i en rund ram med blå kant och röda och gula prickar.
- **Liv som dalahästar:** tre dalahästar per figur, röda med blå sadel och gul blomma. Ett väsen tar en häst, och ett smultron ger tillbaka en. När hästarna är slut hämtar figuren andan och dyker upp bredvid den andra spelaren, men tappar en blomma.
- **Attacker:** pappas stålnyckel och Majkens slangbella syns bredvid hästarna och bleknar när de inte är redo.
- **Farfars fickur i mitten:** visaren går från månen till solen under natten, och under uret står Skymning, Midnatt, Sen natt eller Snart gryning.
- **Sju sorters blommor:** sju rosetter i olika färger fylls i när spelarna plockar blommor. En hel bukett ger alla dalahästar tillbaka.
- **Stulna ljud:** en koskalla med antalet återfunna ljud.

![Prototypen med månskensbakgrunden och tre smala allmogeskyltar ovanpå spelet](images/18_gui.png)

Månsken vid tjärnen är vald som standardbakgrund i prototypen.

### Förslag på utformning

Sex förslag på hur gränssnittet kan se ut. Nummer 3, 4 och 6 ligger ovanpå spelet utan egen rad, och nummer 6 är det som finns i prototypen.

| Förslag | Placering | Kännetecken |
| --- | --- | --- |
| 1. Bonad | Egen rad nedtill | Gräddvit panel med tulpaner och porträtt i prickiga ramar |
| 2. Kistlock | Egen rad nedtill | Mörkgrön målad träpanel med tre ljusa speglar, som en allmogekista |
| 3. Hörnmedaljonger | Ovanpå spelet | Porträtt och dalahästar i de nedre hörnen, fickuret upptill |
| 4. Bandvävning | Ovanpå spelet, upptill | Röd vävd bård med rutmönster och fickuret i mitten |
| 5. Sagobok | Egen rad nedtill | Bokmarginal med tuschrankor och kapitelrubrik |
| 6. Skyltar | Ovanpå spelet, upptill | Tre smala skyltar, lägst av alla |

![Sex förslag på gränssnittets utformning ovanpå samma spelscen](images/20_gui_forslag.png)

### Dalahästar och de sju blommorna

Dalahästarna har formen av en snidad dalahäst: rundad rygg, brant hals, platt huvud med tvär mule, korta raka ben med en båge under magen och målad blå sadel, vita seldon och man i blått och gult.

De sju sorternas blommor är riktiga svenska midsommarblommor, ritade i spelets tecknade stil:

- **Prästkrage:** vita kronblad runt en gul mitt.
- **Rödklöver:** rund rosaröd blomhuvud med trebladig klöver.
- **Blåklocka:** näckande blålila klocka.
- **Midsommarblomster:** fem violetta kronblad med vit mitt.
- **Humleblomster:** näckande ljusrosa klocka med mörkröd foderblad.
- **Kråkvicker:** ensidig klase av små blålila ärtblommor och en klänge.
- **Käringtand:** gula ärtblommor i krans med orangeröda spetsar.

I prototypen står en av varje sort utspridd längs banan, på marken och på stockarna, och skrämda väsen tappar ibland en sort som saknas. Blommorna fylls i en efter en i mittskylten. När alla sju är plockade får båda figurerna alla dalahästar tillbaka.

![Dalahästar och de sju blommorna: prästkrage, rödklöver, blåklocka, midsommarblomster, humleblomster, kråkvicker och käringtand](images/19_blommor_dalahast.png)

## Nätverksspel på två Macar

Spelet får tre lägen: en spelare, två spelare på samma tangentbord och två spelare på varsin Mac i ett lokalt nätverk.

### Teknik

- **AppleTalk:** finns inbyggt i alla Macar med System 7 och fungerar över både LocalTalk och Ethernet. Det är huvudvalet.
- **Hitta varandra:** spelarna hittar varandra med NBP i en lista i stil med Väljaren (”Välj medspelare”), och spelet skickar data över en ADSP-förbindelse.
- **Open Transport:** kan läggas till senare som alternativ för System 7.5.3 och senare.

### Synkronisering

- **Värd:** ena Macen är värd och räknar ut hela spelet, alltså fysik, Mosslurvens AI, föremål och tidtagning.
- **Gäst:** den andra Macen skickar bara sina knapptryckningar, några byte per bildruta, och får tillbaka figurernas positioner och tillstånd, några tiotal byte per bildruta.
- **Bandbredd:** det ryms med god marginal även i LocalTalk.
- **Slump:** Mosslurvens slumpbeteende räknas bara fram på värden, så att båda skärmarna visar exakt samma sak.

### Design

- **Egen kamera:** varje spelare har sin egen kamera, så pappa och Majken kan dela på sig. Det passar till exempel skogen, där skogsrået lockar bort en spelare i taget.
- **Gummiband:** ett mjukt gummiband mellan spelarna hindrar dem från att hamna för långt ifrån varandra under jakten på Mosslurven.
- **Tappad förbindelse:** om nätverket bråkar pausar spelet på båda skärmarna och visar en sagoboksida tills förbindelsen är tillbaka.

### Webbversion med korsspel

Spelet kan även gå att spela i webbläsaren från GitHub Pages, och då mot en spelare på en riktig Mac med Mac OS 7. GitHub Pages visar bara statiska filer, och en webbläsare kan inte prata AppleTalk med en gammal Mac. Därför behövs ett litet relä mellan dem.

- **Gemensam spelkärna:** fysik, AI och banor skrivs i vanlig C med heltalsmatematik. Samma kod kompileras till Mac OS 7 med CodeWarrior och till WebAssembly för webben, så spelet beter sig exakt likadant på båda.
- **Webbversionen** ligger på GitHub Pages och ansluter till reläet med WebSocket.
- **Mac-versionen** ansluter till samma relä med vanlig TCP via MacTCP eller Open Transport. AppleTalk används bara när två Macar spelar mot varandra.
- **Reläet** är ett litet program i Node eller Python på en billig molntjänst. Det skickar bara meddelanden mellan spelarna, och spelet räknas fortfarande ut av värden.
- **Kryptering:** webbsidan är krypterad (https) och måste ansluta krypterat, men gamla Macar klarar inte modern kryptering. Reläet tar därför emot krypterad trafik från webben och okrypterad TCP från Macen.
- **Protokoll:** samma som på nätverket mellan två Macar. Värden skickar figurernas lägen och gästen skickar sina knapptryckningar, oavsett om värden är en Mac eller en webbläsare.

Ett alternativ är att köra själva Mac-spelet i webbläsaren i en emulator, som [Infinite Mac](https://blog.persistent.info/2022/07/infinite-mac-networking.html) gör med AppleTalk mellan emulatorer. Då är det exakt samma spel överallt, men emulatorn är tung att ladda, och den kräver ytterligare en AppleTalk-brygga för att nå en riktig Mac. Den gemensamma spelkärnan är därför huvudspåret.

## Miljöer och förrenderade bakgrunder

Bakgrunderna är förrenderade: varje region målas en gång som några bildlager som sedan scrollas i olika takt (parallax). Det ger rika miljöer utan att datorn behöver rita om dem varje bildruta, som i många Mac OS 7-spel.

- **Stil:** lager på lager av taggiga gransiluetter utan konturer, som ljusnar mot ett gröngyllene skymningsljus och försvinner i dimma längst bort. Figurerna och allt man kan röra vid har tuschkonturer, så de syns tydligt mot bakgrunden.
- **Lager:** himmel och fem skogslager som scrollar med 8, 16, 28, 42 och 60 procent av kamerans fart. Marken och plattformarna rör sig med kameran, och några förgrundsväxter rör sig snabbare än kameran.
- **Marken:** mossiga stenar, stubbar med årsringar, ormbunkar, blåbärsris, flugsvampar och ängsblommor, med tuschkonturer.
- **Plattformar:** tecknade timmerstockar med bark, kvist, årsringar i änden, mossa, flugsvampar och rötter som hänger ner.
- **På Mac OS 7:** varje lager blir en PICT-resurs med regionens egen 256-färgspalett, som ritas med CopyBits och en mask. På en PowerPC 601 räcker 2–3 lager. Dimma och ljus målas in i bilderna i stället för att räknas fram.

![Prototypen med förrenderad granskog i lager, tecknade stockar som plattformar och detaljerad skogsmark](images/16_prototyp_miljo.png)

Möjliga källor för fritt material att utgå från eller studera:

- [Tecknad gran med svart kontur](https://freesvg.org/cartoon-evergreen-fir-tree) och [gran med lager i flera gröna toner](https://freesvg.org/layered-green-fir-tree-drawing) på FreeSVG. Båda är public domain (CC0), ligger nära stilen och går att använda fritt.
- [Cartoon Forest 2D Backgrounds](https://opengameart.org/content/cartoon-forest-2d-backgrounds) från CraftPix på OpenGameArt: handmålade tecknade skogsbakgrunder, kräver namngivning (OGA-BY 3.0).
- [2d Platformer Forest Kit](https://opengameart.org/content/2d-platformer-forest-kit) från ArtByte: tecknade träd, stockar och plattformar i PNG och SVG, kräver namngivning (CC-BY 4.0).

De flesta fria skogsbakgrunder är pixelgrafik och passar inte stilen. Bäst resultat ger egna målade lager med källorna ovan som studiematerial.

### Bakgrundsförslag

Sex förrenderade bakgrunder i samma silhuettstil, en per stämning. Alla finns i prototypen och kan växlas med knapparna under spelrutan. Varje bakgrund har också en ljuston som läggs över marken och figurerna, så att hela scenen får samma ljus.

| Bakgrund | Stämning | Passar till |
| --- | --- | --- |
| 1. Grön skymning | Gröngyllene kvällsljus | Trädgården och skogen, början av natten |
| 2. Midsommarnattens ljus | Lila himmel som blir rosa vid horisonten | Skogen och myren, mitt i natten |
| 3. Gryning vid kullen | Orange och gyllene sol bakom mörka granar | Mosslurvens kulle och finalen |
| 4. Månsken vid tjärnen | Mörkblå natt med stjärnor och måne | Tjärnen och Näcken |
| 5. Bauers dimskog | Grågrön dimma, några björkar | Skogsrået och berget |
| 6. Björkhage i sommardag | Ljus och grön, mycket björk | Sagoboksidor, titelskärm eller ett ljust minne |

Nattens gång kan visas genom att regionerna följer ordningen 1, 2, 4, 5 och sist 3, från skymning till gryning, i takt med farfars fickur.

![Sex bakgrundsförslag: grön skymning, midsommarnattens ljus, gryning, månsken, Bauers dimskog och björkhage](images/17_bakgrunder.png)

## Tekniska ramar för Mac OS 7 PPC

Spelet ska gå runt på en PowerPC 601 eller 603 med System 7.5 och 8–12 MB minne.

| Område | Val |
| --- | --- |
| Upplösning | 640×480 i 256 färger, med 512×384 som läge för 601-maskiner |
| Palett | En gemensam palett för hela spelet, så att paletten inte blinkar mellan banor |
| Rendering | Egen blitter till ett offscreen-GWorld, sedan CopyBits; eller dirty rectangles direkt till skärmen |
| Bakgrund | En stor bild per bana (statisk eller långsam parallax); bara figurerna är sprites |
| Tiles och sprites | 16×16 eller 32×32 |
| Ljud | Sound Manager med 22 kHz 8-bit ` snd  `-resurser; musik som MOD eller QuickTime-musik |
| Minne | 8–12 MB partition, en region i taget laddad från resursfilen |
| Input | Tangentbord. InputSprocket kom senare, så bygg inte på den om spelet ska gå på 7.5 |
| Utvecklingsmiljö | CodeWarrior |

## Webbprototyp

Prototypen `Midsommarnattens tjuv - prototyp.html` är en enda fil som körs i webbläsaren och är facit för hur spelet ska kännas. Den innehåller:

- **Figurer i profil:** pappa Lasse, Majken och Mosslurven med gå, spring och hopp, och två spelare på samma tangentbord.
- **Attacker:** stålnyckelkast, magplask och farfars fickur för Lasse. Slangbella, glidtackling och maskrosblås för Majken.
- **Små väsen:** vittror, grodor och kråkor.
- **Mosslurvens jakt:** han är alltid strax utom räckhåll och skuttar undan med "Nästan!".
- **Samlarföremål:** smultron, de sju blommorna och stulna ljud.
- **Gränssnitt:** tre smala allmogeskyltar ovanpå spelet, med dalahästar som liv.
- **Bakgrunder:** sex förrenderade bakgrunder i lager. Månsken vid tjärnen är standard.
- **Visningslägen:** knappar som visar gå, spring och hopp var för sig.

|  | Pappa Lasse | Majken |
| --- | --- | --- |
| Gå och spring | A / D (håll in för spring) | ← / → (håll in för spring) |
| Hoppa | W | ↑ |
| Attack | E: stålnyckel | Enter: slangbella |
| Ner | S i luften: magplask | ↓ i spring: glidtackling |
| Special | S + E: fickuret | ↓ + Enter: maskrosblås |

Prototypen kan skickas som fil och öppnas i vilken modern webbläsare som helst.

## Filer

Följande filer togs fram tillsammans med dokumentet och ligger i `docs/`:

- `Midsommarnattens tjuv - prototyp.html`: den spelbara prototypen.
- `Prompt till Claude Code - Midsommarnattens tjuv.md`: uppdraget till Claude Code, även återgivet som bilaga sist i dokumentet.
- `images/`: alla skisser, stilnycklar, animationsrutor, bakgrunder och gränssnittsförslag.
- `Mosslurven - viloanimation.html` och `Mosslurven - ga och spring.html`: animationsstudier av Mosslurven framifrån.

## Utvecklingsplan

Spelet kan bli klart på ungefär 18 månader, räknat från start. Första stora milstolpen är en vertikal skiva: regionen Tjärnen helt färdig efter sju månader. Planen utgår från ett litet team på deltid: en programmerare, en tecknare och en musiker. Med fler personer eller heltid kortas den.

**Översikt:** 1. Förproduktion (månad 1–2) → 2. Teknisk grund (2–4) → 3. Vertikal skiva (4–7) → 4. Banproduktion (7–14) → 5. Nätverk och webb (10–15, parallellt) → 6. Polering och beta (15–17) → 7. Lansering (18). Varje fas avslutas med en grind, se tabellen nedan.

Varje fas slutar med en grind som måste vara uppfylld innan nästa fas börjar på allvar. Nätverk och webb går parallellt med banproduktionen.

### Milstolpar

| # | Milstolpe | Klar | Innehåll | Godkänd när |
| --- | --- | --- | --- | --- |
| 1 | Förproduktion | Månad 2 | Designdokumentet låst för Tjärnen. Stilguide för tusch och lavering. Utvecklingsmiljö med CodeWarrior eller Retro68 och en emulator (SheepShaver) för snabb testning, plus en riktig PowerPC-Mac. | Plan för vertikala skivan godkänd |
| 2 | Teknisk grund | Månad 4 | Spelkärna i C med heltalsmatematik: fysik, kollision, figurer och tillstånd. Mac-skal med helskärm, GWorld-ritning, Sound Manager och GetKeys. Bildflöde från tecknad vektor till 256-färgs PICT med palett per region. | Pappa Lasse går, springer och hoppar i 25 bildrutor per sekund på en Power Macintosh 6100 |
| 3 | Vertikal skiva | Månad 7 | Tjärnen: plattformsbana, färdbana med näckrosflotte och mötet med Näcken. Båda figurerna med alla attacker, Mosslurvens jakt, små väsen, musik där de stulna ljuden läggs till, en sagoboksida och HUD med fickuret. | Fem personer har spelat den och tycker att jakten och attackerna känns roliga |
| 4 | Banproduktion | Månad 14 | Trädgården, skogen, myren, berget och kullen med samma innehåll. Bonusbanor, Maran, alla sagoboksidor och slutsekvensen med försoningen. | Spelet går att spela igenom från början till slut |
| 5 | Nätverk och webb | Månad 15 | AppleTalk mellan två Macar, relä i molnet, WebAssembly-version på GitHub Pages och korsspel mellan Mac och webb. | En Mac och en webbläsare spelar en hel region tillsammans |
| 6 | Polering och beta | Månad 17 | Svårighetsbalans, prestanda på 601, buggrättning, svensk och engelsk text, manual och betatest. | Inga kända allvarliga buggar och stabilt på tre olika Mac-modeller |
| 7 | Lansering | Månad 18 | Diskavbild och StuffIt-arkiv för Mac OS 7, webbversionen på GitHub Pages, hemsida och släpp på retro-Mac-arkiv. | Spelet är släppt |

### Arbetsfördelning per fas

- **Programmerare:** teknisk grund och spelkärnan först, sedan banverktyg, AI för väsen och Mosslurven, och från månad 10 nätverk och webb.
- **Tecknare:** stilguide och figurer under förproduktionen, sedan animationer och Tjärnens bakgrunder, och därefter en region i taget, ungefär sex veckor per region.
- **Musiker:** grundmelodin, midsommarvisan i speldosan, under den vertikala skivan, sedan ett tema per region där instrument läggs till när stulna ljud återfinns.

### Risker

- **Prestanda på PowerPC 601:** för många parallaxlager eller för stora sprites. Testa tidigt på riktig hårdvara och förenkla till 2–3 lager om det behövs.
- **Grafiken tar längre tid än planerat:** tecknad animation är dyr. Begränsa antalet rutor och använd delade överlagrade sprites för blink och detaljer.
- **Nätverket:** AppleTalk och reläet kan dra ut på tiden. Det ligger parallellt, så en försening flyttar inte resten av spelet.
- **Tangentbord:** ghosting på ADB-tangentbord kan ställa till det i tvåspelarläget. Testa under den tekniska grunden och gör tangenterna valbara.
- **Rättigheter:** storyn är inspirerad av Dunderklumpen men har egna figurer. Håll det så, och använd bara fritt material med rätt licens.

## Nästa steg

- [ ] Skissa animationscykler för pappa Lasse och Majken: gå, hoppa, falla, kasta stål
- [ ] Rita mötet med Näcken i tjärnen i tusch och lavering
- [ ] Ta fram den gemensamma 256-färgspaletten
- [ ] Designa sagoboksidan mellan banorna
- [ ] Bygga en prototypbana (Tjärnen 3-1) för att testa näckrosblad i takt med musiken

## Bilaga: prompt till Claude Code

Uppdraget som gavs till Claude Code för den tekniska grunden och första banan finns i sin helhet i filen `Prompt till Claude Code - Midsommarnattens tjuv.md` i `docs/`. I korthet:

- **Arbetssätt:** skriv först en plan i `docs/planer/PLAN.md` och vänta på godkännande. Fråga innan beslut som är svåra att ändra.
- **Arkitektur:** en deterministisk spelkärna i C99 med 16.16 fixpunkt och fast tidssteg i `core/`. Tunna skal för Mac OS 7 (Retro68, GWorld, Sound Manager, GetKeys), webb (Emscripten och GitHub Pages) och SDL2 för utveckling.
- **Mac-krav:** System 7.5, PowerPC 601, 640×480 i 256 färger och minst 25 bildrutor per sekund.
- **Speldata:** hastigheter, hopp, kontroller, attacker, väsen, Mosslurvens gummiband, dalahästar, de sju blommorna och gränssnittets skyltar, med värdena från prototypen.
- **Bildflöde:** verktyg som gör SVG till PNG, kvantiserar till regionens palett, skapar masker och packar för Mac och webb. Banor ritas i Tiled.
- **Leveranser:** plan, kärna med tester, utvecklingsskal med Tjärnen 3-1 för två spelare, bildflöde, Mac-bygge i emulator, webbygge och README.
- **Utanför omgången:** nätverksspel, övriga regioner, Näcken, musik, sagoboksidor och finalen.
