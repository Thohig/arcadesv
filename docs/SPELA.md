# Så spelar man

Allt som spelaren möter: figurerna, banorna, tangenterna, menyerna och de olika sätten att spela. Hur det är byggt står i de andra dokumenten (se [README.md](README.md)).

## Tre figurer, välj två

Före jakten väljer man två av tre i sagoboken: Pappa Lasse, storasyster Majken och lillasyster Stina.

| | Pappa Lasse | Majken | Stina |
| --- | --- | --- | --- |
| Roll | närkamp | allround | distans |
| Vapen | stålnyckeln, som slås nära framför honom | slangbellan, som skjuter kottar | sälgpipan, en ljudvåg rakt fram |
| Kan | bära den andra på axlarna, lyfta stenar, tränga sig genom buskar, stå emot väsen framifrån | krypa, glidtackla, skjuta stenar | krypa, också under gärdesgårdar; gungflyet bär henne; hennes lykta viker undan dimman |
| Special | fickuret och magplasket | maskrosfrön som söver | en lång ton som skrämmer fåglar och söver irrbloss |

Saknar paret någon som bär, tar den större över: med Majken + Stina bär Majken Stina på ryggen och lyfter stenarna. Tomtens tips, sagosidorna och deras bilder följer paret som spelar. Allt om figurerna och paren: [FIGURER.md](FIGURER.md).

## Banorna

Spelet har tjugo banor i sex regioner, och en bonusbana i varje region:

| Region | Banor |
| --- | --- |
| 1. Trädgården | 1-1 Trädgården med Tomten, 1-2 skottkärran nerför backen, 1-3 jakten över ängen |
| 2. Skogen | 2-1 Skogen med skogsrået, 2-2 glidflykten över trädtopparna, 2-3 mötet med skogsrået |
| 3. Tjärnen | 3-1 Tjärnen, 3-2 färdbanan Bäcken, 3-3 båten över tjärnen, 3-4 mötet med Näcken |
| 4. Myren | 4-1 Myren i mörker, 4-2 ritten på bäckahästen, 4-3 lyktgubbarnas ringdans |
| 5. Berget | 5-1 Berget med stenar och grottor, 5-2 gångarna som delar sig, 5-3 mötet med bergtrollet, 5-4 gruvvagnen |
| 6. Kullen | 6-1 Mosslurvens kulle i gryningen, där de återfunna ljuden väcker de stulna sakerna, 6-2 Gryningsjakten upp mot toppen, 6-3 Mot soluppgången, där Mosslurven till sist sätter sig, och finalen, där man ger honom en av tre gåvor och han dansar på midsommarfesten |

- **Natten:** varje region har en egen bit av natten. Hinner man inte igenom den kallnar spåret, och regionen börjar om.
- **Musiken** växer med ett instrument för varje möte. På Mosslurvens kulle är allt tyst utom speldosan, tills spelarna spelar de återfunna ljuden vid ställningarna.
- **Regionernas väsen och hinder:** grävlingen som gräver hål i Trädgården, ugglan som dyker mot den som står still i Skogen, dimbanken vid Tjärnen där den som går först visar vägen, gungflyn på Myren, vättarna som rullar ihop sig till sten på Berget och skatorna och Mosslurvens fällor på Kullen. Mötena har två faser och färdbanorna har något som följer efter.
- **Hinder som går igen** (`core/hinder.c`): den som landar ovanpå ett väsen söver det och studsar upp, och flugsvamparna kastar högt. Fågelholkar ger något när man slår huvudet i dem underifrån, och i grävlingsgryt kryper den lilla ner med ↓ och kommer upp längre fram. Somliga stockar åker fram och tillbaka, och de murkna rasar en stund efter att någon ställt sig på dem. Det finns klyftor att hoppa över, stenar som kommer rullande, grankottar som faller på den som står under och gungbrädor som kastar den andra högt. Smultron i bågar visar vägen för ett hopp. Tomten lär ut hindren i Skogen 2-1, Tjärnen 3-1 och Berget 5-1, och på Kullen kommer allt tillsammans.
- **Bonusbanorna:** den som klarar en bana med fem sorters blommor öppnar regionens bonusbana, en minut med smultron i en bild som loopar: "Kring midsommarstången" i Trädgården, "I grantopparna" i Skogen, "Näckrosdansen" i Tjärnen, "Irrblossens smultron" i Myren, "Stentrappan" i Berget och "Bland de stulna sakerna" på Kullen. En öppnad bonusbana kan spelas igen från sagoboken.
- **Modigt läge:** svarar man *modigast i hela socknen (tändstickor)* på Tomtens fråga får man en tändsticksask med tre stickor, som syns till vänster om fickuret. När båda har tappat alla dalahästar går en sticka åt för att tända lyktan igen, och man börjar om som vanligt. Gryningen, toppen av Kullen, drömmen och bonusbanorna tar inga stickor, och den hemliga speldosan i varje region ger en till, högst fem. Är asken tom blir det game over: sagosidan *Asken är tom*, och jakten börjar om från regionens början med en full ask. I modigt läge har den sista gölen i Myren 4-1 inga gungflyn: det är ett bottenlöst hölje, och ingen kommer över vaken, inte heller Lasse med någon på axlarna. Den som faller i kommer upp på kanten utan att förlora en häst. Man kommer bara vidare genom Maran (se nedan). Läget väljs när en ny jakt börjar och följer med när man fortsätter. I pausmenyn kan man gå ner till det vanliga läget, men inte upp igen förrän nästa jakt. Det finns inte i nätspel eller på Macen. Hur det kom till: [planer/PLAN_MODIGT.md](planer/PLAN_MODIGT.md).
- **Maran:** står båda stilla för länge i en plattformsbana kommer Maran, en gång per region, och rider in dem i en dröm. Där är banan spegelvänd, och en större och mörkare Mosslurv jagar dem tillbaka till banans början. Den som kommer fram får en drömstämma, och den som blir tagen vaknar utan att förlora något. I modigt läge går en bro av dimma över höljet i drömmen om Myren 4-1. Når de banans början i den drömmen ligger dimbladen kvar över höljet när de vaknar, resten av jakten, även efter en game over, gryningen och en tom ask. Blir de tagna kan Maran komma igen i 4-1 så länge bron inte finns; ett nytt försök kostar bara natten de står stilla. Talgoxen tipsar vid höljet, och sagosidan före 4-1 har en mening om det. Hur det kom till: [planer/PLAN_DROMBRON.md](planer/PLAN_DROMBRON.md).

## Tangenterna

Standardtangenterna gäller platserna: den första i paret har den vänstra uppsättningen och den andra den högra. Stina är alltid den andra, och med Majken + Stina har Majken den vänstra. På tangentkortet kan var och en välja egna tangenter.

| | Pappa Lasse | Majken |
| --- | --- | --- |
| Gå (håll in för att springa) | A / D | ← / → |
| Hoppa | W | ↑ |
| Attack | E: stålnyckel | Enter: slangbella |
| Ner | S i luften: magplask | ↓ i spring: glidtackling |
| Special | S + E: fickuret | ↓ + Enter: maskrosblås |
| Axlarna | E kastar upp Majken när hon sitter på hans axlar | hoppa ner på pappas axlar; ↑ hoppar högt därifrån, ↓ tar henne ner |
| Stina | | Enter: ljudvåg i sälgpipan, ↓ + Enter: lång ton, ↓ vid en springa eller gärdesgård: kryp |
| Sten (Berget) | S bredvid en sten lyfter den, E kastar, S ställer ner, S i luften släpper | |

- Lyktan i Myren tas av den som går fram till den, och attack ställer ner den; bäraren kan inte kasta eller skjuta.
- Maskrosfröet i Skogen tas på samma sätt: håll in hopp i luften för att glida, och attack släpper det.
- Smultron ger tillbaka en dalahäst, och med alla sju sorters blommor får båda alla hästar tillbaka.
- I finalen tar man en gåva genom att stanna vid den en kort stund och bär den sedan fram till Mosslurven.

**Tangenter som gäller överallt:**

| Tangent | Gör |
| --- | --- |
| Piltangenterna, W / S | väljer i menyerna |
| Mellanslag, Enter, E | bekräftar; på sagosidorna vänder hopp eller attack bladet |
| Esc | går tillbaka, och öppnar pausmenyn i en bana |
| R | börjar om banan |
| M | ljudet av eller på, också i menyerna |
| F (på webben också dubbelklick) | helskärm på webben och i SDL; SDL minns det |
| F1 | felsökningsinformation och bildfrekvens |
| F2 | detaljnivån för hand |

Spelet pausar av sig självt när fönstret tappar fokus.

## Det som syns i bilden

I hörnen syns figurerna och deras tre dalahästar. Fickuret i mitten visar natten, med en ljus kil för regionens del av den, och ringen blinkar rött när tiden håller på att ta slut. De sju blommorna sitter i en krans under uret och säcken med de återfunna ljuden bredvid. Banans namn syns de första sekunderna och i pausmenyn. Hur HUD:en valdes: [planer/FORSLAG_HUD.md](planer/FORSLAG_HUD.md).

## Titeln och sagoboken

Titelskärmen visar Mosslurven som retas med kameran och knackar på glaset. Titeln är en kort meny: **Spela**, **Ljud**, **Musik**, på webben **Spela på en gammal Mac** och på Mac och i SDL **Avsluta**. Det finns ingen skärm med inställningar.

**Spela** slår upp sagobokssidan *Innan natten börjar*. Tomten frågar, och svaren fylls i som en saga:

- I jultiden först: julnatt eller midsommarnatt ([JUL.md](JUL.md)).
- Om man fortsätter där man somnade, börjar om vid grinden eller plockar smultron i en öppnad bonusbana först.
- Vilka två som smyger ut.
- Om man är två vid samma tangentbord, en med datorn eller två vid varsin dator (och på webben framför tv:n med telefoner).
- Vem man själv är, med en spelare.
- Var kompisen finns, i nätspel ([NATVERK.md](NATVERK.md)).
- Hur modiga man känner sig: lite pirriga (lätt läge), modiga som bergtroll (som vanligt) eller modigast i hela socknen (modigt läge med tändstickor).
- Om talgoxen ska viska ett råd när man kör fast (hjälpen).

← → byter ordet, och **Vänd blad** börjar. Bredvid finns **Tangentkort**, där man ser och byter tangenterna. Första gången är raderna tomma tills man svarat; sedan minns spelet svaren, så det räcker att trycka Enter. Bilden bredvid visar de två vid grinden. Längst ner på sidan står vilka av tangenterna F och M som finns.

Hur man spelar lär man sig i spelet: Tomten visar tangenterna i 1-1, med de tangenter man har valt, och i Trädgården förklaras fickuret, dalahästarna och blommorna första gången de dyker upp.

**Pausmenyn** har **Tangentkort**, **Ljud**, **Musik** och **Hjälp**, och i modigt läge en rad som går ner till det vanliga läget.

Hur sagoboken kom till: [planer/PLAN_MENY.md](planer/PLAN_MENY.md).

## Webben, telefonen och den gamla Macen

- På webben fyller spelet hela webbläsarfönstret. Spelar man över nätet och den andra kan vara en Mac visar webben samma del av banan som Macen.
- Spelet ritas i 2,5D som en papperteater: kulisser i djup, ljus från lyktorna och figurerna som pappersdockor ([PLAN_25D.md](planer/PLAN_25D.md)). Med `?3d=0` i adressen ritas det med SVG som förut. 2,5D spelar bara nätspel med andra på webben, inte med Macen. Den klassiska versionen under `klassisk/` ritar som förut och spelar också med Macen. `?fps` visar en mätare med bildfrekvensen i hörnet.
- På en telefon spelar man en figur med knappar på skärmen i liggande läge, och datorn spelar den andra. Hålls telefonen på höjden fortsätter himlen ovanför bilden och marken under den; titeln säger att spelet fungerar bäst på en dator med tangentbord.
- Guiden **Spela på en gammal Mac** finns i titelmenyn och som egen sida på `…/arcadesv/mac/` (`platform/web/mac.html`). Den visar vägen efter vad man har: ingen gammal Mac (Infinite Mac i webbläsaren), en emulator (diskavbilden) eller en riktig gammal Mac (BinHex-filen, som den gamla Macens webbläsare kan hämta från reläet över vanlig http).
- Detaljnivån väljs av sig själv på Mac och i SDL: går de första tre sekunderna under 24 bilder i sekunden blir den låg, med tre sammanslagna bakgrundslager i stället för sex ([PRESTANDA.md](PRESTANDA.md)).
- Ljudeffekterna och musiken är desamma överallt. De räknas fram av `platform/common/sfx.c` och `platform/common/music.c`, på webben i WebAssembly med Web Audio ([MUSIK.md](MUSIK.md)).
