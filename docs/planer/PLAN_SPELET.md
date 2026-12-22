# Plan: resten av Midsommarnattens tjuv

*Faserna A–E är byggda. Det som återstår står i fas F: provning på riktiga Macar, prestanda på en 601, ghostingtest och släppet. Avsnitt 1 visar läget 2026-12-11 och uppdateras inte. Avsnitten efter "6. Risker" är tillägg från 2026-12-12. Hur spelet är nu står i [SPELA.md](../SPELA.md) och de andra dokumenten i [docs/README.md](../README.md).*

Den här planen tar vid där [PLAN.md](PLAN.md) slutar. Den bygger på designdokumentet ([Arcade Sverige - designdokument.md](../ursprung/DESIGNDOKUMENT.md)) och på det som redan är byggt.

## 1. Var vi stod 2026-12-11

Läget 2026-12-11. Det som finns, och som fungerar på webben, i SDL och på Mac OS 7.5–9 (Mac-versionen är bara byggd, inte prövad på en riktig Mac):

- **Spelkärnan:** en deterministisk C-kärna med fysik, de sex attackerna, vittror, grodor, kråkor och irrbloss, Mosslurvens gummibandsjakt, dalahästar, de sju blommorna, smultron, stulna ljud, fickuret, axlarna, Bäckahästen, maskrosfröet, lyktan i mörkret och stenarna som Lasse lyfter. Hoppen förlåter lite: Lasse och Majken kan hoppa fyra steg (80 ms) efter att de har gått över en kant, och ett hopp som trycks upp till fyra steg före en landning görs när de landar. I långa banor står lyktor (lagret `checkpoints`): de tänds när spelarna passerar dem, och vid game over börjar spelet om vid den senast tända lyktan i stället för vid sidan före banan. Trädgården 1-1 och Tjärnen 3-1 har en lykta var; Skogen 2-1, Myren 4-1 och Berget 5-1 har två. Idén kommer från trifle-psychotic; hos oss sparas kopian av `game_state` i spelflödet, så spelreglerna och självtestets kontrollsummor är oförändrade.
- **Spelets ram:** titelmeny, sagoboksidor, banföljd, game over, natten i etapper och sparade framsteg (fas A).
- **Tre figurer, välj två** (2026-12-12): Pappa Lasse (närkamp, med stålnyckeln), Majken (allround, med slangbellan) och lillasyster Stina (distans, med sälgpipan och lyktan). Före jakten väljer man två, också i nätspel. Texterna och sagobilderna följer paret. Se [PLAN_STINA.md](PLAN_STINA.md).
- **Natten i etapper** (2026-12-11): varje region har en egen tid och börjar alltid på sin timme; tar tiden slut kallnar spåret och regionen börjar om (se fas A nedan).
- **Blommorna:** sju sorters midsommarblommor ligger längs banorna, och skrämda väsen tappar ibland en sort som fattas. Med alla sju får båda alla dalahästar tillbaka, och buketten börjar om. Den som hämtar andan tappar en blomma. Buketten börjar tom i varje bana.
- **Alla 18 banor i sex regioner** (de sista byggda 2026-12-11, se [PLAN_BANOR.md](PLAN_BANOR.md)):
  - Trädgården: 1-1 med Tomten, 1-2 skottkärran, 1-3 jakten över ängen.
  - Skogen: 2-1 med skogsrået och stigarna som leder fel, 2-2 glidflykten, 2-3 mötet med skogsrået.
  - Tjärnen: 3-1, 3-2 färdbanan Bäcken, 3-3 mötet med Näcken.
  - Myren: 4-1 i mörker, 4-2 ritten på bäckahästen, 4-3 lyktgubbarnas ringdans.
  - Berget: 5-1 med stenar, grottor och tornet, 5-2 bergtrollet, 5-3 gruvvagnen.
  - Kullen: 6-1 med ljudställena, 6-2 gryningsjakten, 6-3 mot soluppgången med finalen.
- **Bonusbanorna:** alla sex, en per region (se fas D nedan). De öppnas med fem sorters blommor i en bana (beslut 2026-12-11, var en hel bukett) och kan spelas igen från titeln.
- **Marans drömbana:** står båda stilla för länge i en plattformsbana kommer Maran, en gång per region (se fas D).
- **Finalen:** de tre gåvorna, visan på alla instrument, speldosan och festen på kullens topp, och en slutsida om försoningen (se fas D).
- **Datorspelare och provspelning:** datorspelare av flera slag, bland annat två som spelar som människor, provspelar banorna ([PROVSPELNING.md](../PROVSPELNING.md)).
- **Grafiken:** prototypens figurer, väsen, föremål och skyltar, och bakgrunder för alla sex regioner: `skymning` (Trädgården), `midnattsljus` (Skogen), `manskensnatt` (Tjärnen), `bauerdimma` (Myren och Berget) och `gryning` (Kullen). `bjorkhage` används inte än. På Mac och i SDL är de kvantiserade till 256 färger, med en palett per region.
- **Ljud:** musiken med speldosans visa och syntade ljudeffekter. Musiken växer med mötena (beslut 2026-12-11): klockorna efter jakten 1-3, koskällan efter skogsrået, fiolen stannar efter Näcken, visselpipan efter lyktgubbarna; näverluren efter bergtrollet; i finalen spelas visan på alla instrument, och de stämmor man har vunnit nynnar med (`gives` i `assets/levels/levels.c`, se [MUSIK.md](../MUSIK.md)). Det Mosslurven tappar följer regionen, och i slutet av Berget 5-1 tappar han kyrkklockan, som ringer mot bergtrollet i 5-2.
- **Nätspel:** två Macar över AppleTalk, och webb och Mac över internet med en kod genom ett relä, eller via ett relä på hemnätverket ([NATVERK.md](../NATVERK.md)).
- **Menyer:** parval (**Välj två**), spelarval (två, eller en med datorn), ljud, detaljnivå, helskärm och egna tangenter. Tomtens tips nämner de tangenter man har valt.
- **Korsspel:** webben, datorn och PowerPC räknar bit för bit lika på alla banor, och det kontrolleras i CI.

Det som saknas för att det ska bli ett helt spel (2026-12-11, efter finalen):

- **Prov på riktiga Macar.** Inget av det som byggts 2026-12-11 har körts på en riktig PowerPC-Mac. Mac-bygget går igenom, och fartmätningen är gjord i modellen ([PRESTANDA.md](../PRESTANDA.md)).
- **Sagoboksidornas bilder** är ritade 2026-12-11, men inte de fria målningarna från planen. Beslut 2026-12-11: egna bilder i spelets stil i stället för att ladda ner målningarna (se *Sagoboksidornas bilder* nedan).
- **Mindre avvikelser från planerna:** de fyra som var kvar är byggda 2026-12-11 (se *Byggt 2026-12-11, efter finalen*). Det som återstår står vid varje del i PLAN_BANOR och nedan.
- **Inte provat:** drömmen och finalen över nätet, och finalen spelad hela vägen på webben (festen är sedd där genom felsökningskroken `MSNT_DEBUG.finale`).
- **Manual och släpp.**

### Byggt 2026-12-11, efter finalen

- **Nya ljud** (`platform/common/sfx.c`): varje ljudställe på Kullen har sitt instrument (bjällran, koskällan, fiolen, visselpipan och näverluren). Gruvvagnens växel slår om med ett klonk, och vagnen landar på rälsen med ett klack-klack. De stulna sakerna som rasar på Kullen skramlar. Solen som går upp när Mosslurven sätter sig har ett eget ackord. I finalen nyser han åt buketten och trillar av dalahästen.
- **Musiken:** näverluren har en egen kanal, och stämmorna från bonusbanorna och drömmen hörs som en nynnad stämma (se [MUSIK.md](../MUSIK.md)).
- **Bergets bonusbana:** taken rasar i takt. De knarrar en takt och faller på första slaget var fjärde takt, och grottorna turas om en takt i taget. Oväsen får dem inte att rasa där. Kullens bonusbana rasar fortfarande vid oväsen.
- **Festen i finalen:** en midsommarstång reser sig mitt på toppen. Gästerna kommer in från kanterna: Tomten, skogsrået och två lyktgubbar dansar runt stången ett varv på fyra takter, Näcken spelar fiol på sin sten och bergtrollet stampar takten. Gåvorna läggs undan. Festen varar 14 s i stället för 8. Gästernas platser räknas i kärnan (`kulle_guest`), så webben och SDL/Mac ritar dem likadant, men inget i reglerna beror på dem.
- **Sagoboksidornas bilder:** varje sida har en bild, 480 × 150, ritad av spelets egna figurer, väsen och föremål i regionens färger (`pageArt` i `platform/web/index.html`). På webben ligger den under texten. I SDL och på Mac är sidans ruta nu nästan hela skärmen, så att texten blir kortare och bilden får plats under den. Bilderna fångas som regionens egna (`kind` `page`), så en Mac behöver bara ha en regions sidor i minnet. Gryningens sida kan komma var som helst, så dess bild är gemensam.
- **Ritten på bäckahästen i mörker:** 4-2 ligger i 4-1:s mörker. Den som bär lyktan behåller den på hästen, och irrblossen över gölarna lyser upp vägen.
- **Glidflyktens grantoppar:** grenarna i 2-2 är egna grantoppar i stället för stockar.
- **Kullens bonusbana:** när en hylla rasar faller tre smultron med sakerna, utanför omgången, men en vittra vaknar i högen (högst fyra vittror). Datorspelarna plockar 18,4 smultron mot förut 10,7.
- **Myrens bonusbana:** irrblossen driver till smultronen och hänger över dem, men vartannat leder ut över gölen där gungflyna sjunker och inget smultron ligger. Datorspelarna plockar 9,3 mot förut 8,8.
- **Medspelaren som Lasse:** provspelningen mäter nu datorn i båda rollerna. Två ställen där paret fastnade är rättade: det djupa vattnet i Tjärnen 3-1 och stenen i Berget 5-1 (se [PROVSPELNING.md](../PROVSPELNING.md)).
- **Trailern** (`platform/common/trailer_shots.c`, `tools/trailer/trailer.c`, `tools/trailer/`): en lång version på 69 s och en kort på 15 s, inspelade ur spelet med datorspelarna, både med webbens vektorgrafik i 1920×1080 (webbsidans trailerläge, filmat av `record.mjs`) och med Macens 8-bitarsbilder. Den långa: Mosslurven vid glaset, stölden, ett klipp per region med dess nya väsen medan musiken växer, bäckahästen, Näcken, gruvvagnen, Maran och drömmen, gryningen, gåvan, festen och titeln. `tools/trailer/make.sh` gör alla fyra.

## 2. Beslut som behövs innan arbetet börjar

Beslut 1–3 påverkar allt annat och är svåra att ändra senare.

**1. Grafisk stil.** *Besvarad 2026-12-09: prototypens stil, alternativ A.* Designdokumentet har valt en "vuxen, målerisk" stil i John Bauers anda, med ett nytt Mosslurven-troll. Allt som är byggt använder prototypens runda, tecknade stil med stora vita ögon.
- **A (rekommenderas):** behåll prototypens stil för hela spelet. Jag kan rita nya figurer, väsen och föremål i samma SVG-stil, och de går rakt genom bildflödet till alla tre versionerna. Den målade Bauer-stilen kan då leva kvar i sagoboksidorna, som stillbilder.
- **B:** byt till Bauer-stilen. Då behövs en tecknare som ritar alla figurer och animationsrutor. Bildflödet tar emot PNG-rutor lika gärna som SVG, men arbetet med att rita blir många gånger större, och den befintliga grafiken byts ut.

**2. Vem gör bilder och musik?** *Besvarad 2026-12-09: förslaget godtogs.* Med A ritar jag figurerna och väsen i kod, som i prototypen. Bakgrunder kan jag inte måla i den kvalitet prototypens sex förrenderade bakgrunder har. Förslag:
- återanvänd de sex bakgrunderna en per region, i den ordning designdokumentet föreslår;
- bygg varje banas egenart med förgrund, plattformar och föremål.

För musiken kan jag skriva en enkel, egen midsommarvisa och regionteman som noter i kod. En riktig musiker skulle göra det bättre.

**3. Palett.** *Besvarad 2026-12-09: förslaget godtogs.* Designdokumentet säger en gemensam palett för hela spelet, medan PLAN.md föreslog en per region.
- **Förslag:** en fast del på cirka 100 färger för figurer, föremål och skyltar, och resten per region. Paletten byts bakom sagoboksidan, som ändå är en helbild, så inget blinkar. Den som inte vill ha byten alls kan få en gemensam palett, men bakgrunderna förlorar då färger.

**4. Omfång för första hela versionen.** *Besvarad 2026-12-09: förslaget godtogs.* 18 banor plus 6 bonusbanor och Maran är mycket.
- **Förslag:** gör alla 6 regioner med plattformsbana och möte, men färdbanor bara i 3 regioner till en början: Tjärnen, Berget och Kullen. Bonusbanorna och Maran kommer efter att spelet går att spela igenom.

**5. Nätverk.** *Besvarad 2026-12-09: förslaget godtogs.* Designdokumentet tänker sig att värden räknar och skickar positioner till gästen. Eftersom kärnan räknar bit för bit lika överallt går det billigare och enklare med låst takt: båda sidorna kör hela spelet och skickar bara knapptryckningar till varandra.
- **Förslag:** låst takt med två bildrutors fördröjning, över ett relä (WebSocket för webben, TCP för Mac) och över AppleTalk (ADSP) mellan två Macar.

**6. Öppna frågor sedan tidigare** (PLAN.md, frågorna 10–12):
- Mosslurvens fart nära spelarna.
- Nyckeln och kottarna som missar väsen på marken.
- Om ett väsen tar en dalahäst.
- Tre kast per region med stålnyckeln.

De bör avgöras i fas A, eftersom de styr hur jakten känns i alla banor.

## 3. Faser

Varje fas slutar med något som går att spela på GitHub Pages och i Infinite Mac. Precis som förut stämmer jag av med dig efter varje fas.

### Fas A: spelets ram

Målet är att Tjärnen 3-1 blir en riktig bana i ett riktigt spel.

- **Spelflöde i kärnan:** titel, sagoboksida, bana och slut på banan. Därefter nästa bana, eller game over och försök igen. Flödet ligger i kärnan, så det fungerar likadant överallt och i korsspel.
- **Slut på banan:** en nära-fångst i slutet. Mosslurven syns precis framför spelarna, slinker undan och tappar ett stulet ljud.
- **Liv:** när hästarna är slut dyker figuren upp bredvid den andra och tappar en blomma, som designdokumentet säger. Game over kommer först när båda figurerna saknar hästar.
- **Bubblan:** en figur som hamnar utanför bild svävar tillbaka efter några sekunder.
- **Sparade framsteg:** bana, blommor och stulna ljud sparas i en preferensfil på Mac och i `localStorage` på webben.
- **Sagoboksidan:** en bild med text, i första versionen utan berättarröst.
- **Nya sektioner i banformatet** (formatet är fortfarande version 1, eftersom okända sektioner hoppas över):
  - banans sort: plattformsbana, färdbana eller möte;
  - var nära-fångsten sker;
  - vatten och rörliga plattformar;
  - springor som bara Majken ryms i;
  - stenar som Lasse kan lyfta;
  - utlösare för händelser.

  Äldre banfiler fungerar fortfarande, eftersom okända sektioner hoppas över.
- **Frågorna 10–12:** jakten justeras efter dina svar.

**Klart när:** man kan starta från titeln, läsa en sagoboksida, spela Tjärnen 3-1 till nära-fångsten, förlora alla liv och börja om, och fortsätta efter att ha avslutat spelet.

**Läget 2026-12-10: fas A är klar.** Allt under "Klart när" fungerar på webben, i SDL och på Mac.
- `core/campaign.c` styr sagoboksidor, banföljd (`assets/levels/levels.c`), natten och ljuden mellan banor, gryningen och game over. Allt räknas deterministiskt i kärnan.
- Nära-fångsten: Mosslurven väntar vid `catch_x` och tittar bakåt. Den som först kommer nära får nästan tag i honom, och han tappar ett stulet ljud och försvinner i dimman. Tre sekunder senare är banan klar.
- Liv: en figur utan hästar hämtar andan i tre sekunder, borta ur spelet, och kommer sedan tillbaka bredvid den andra med alla hästar men en blomma mindre. Tar den andra slut på hästar under tiden blir det game over, och banan börjar om från sin sagoboksida.
- **Natten i etapper** (beslut 2026-12-11): varje region äger en sjättedel av urtavlan och har en egen tid för alla sina banor: Trädgården och Skogen 4 minuter, Tjärnen 6, Myren 6 (5 fram till ritten på bäckahästen, beslut 15), Berget 8 och Kullen 6 (`REGION_NIGHT_S` i `core/tuning.h`). En region börjar alltid på sin timme, så sparad tid följer inte med, och ingen kommer för sent till en region. Fickuret och färdbanornas krockar kostar procent av regionens tid. Vid tre fjärdedelar säger HUD:en "Spåret kallnar". Tar tiden slut kallnar spåret, och regionen börjar om från sin första bana. Gamla sparfiler börjar regionen med full tid. Provspelningen 2026-12-11: datorspelarna använder 12–50 % av regionens tid, mest "barnen" i Tjärnen och nybörjare med datorn som medspelare i Berget (44 %).
- Bubblan: en figur som varit utanför bild i två sekunder svävar tillbaka till den andra. *Ändrat 2026-12-22:* också den som är kvar vid djupt vatten i två sekunder när Lasse redan är över, även om hon syns i bild. Han vadar bara med någon på axlarna och kommer därför inte tillbaka. Detsamma gäller omvänt: är alla som Lasse kan bära redan över har han ingen att vada med, och då hämtar bubblan honom (i nätspel höll gummibandet annars kvar den som gått vidare). Den som är på väg över på den rörliga plattformen får vara i fred. Hämtar någon andan eller är i en bubbla väntar Lasses bubbla tills hon är tillbaka.
- Sparat: en checkpoint vid varje sagoboksida före en bana (40 byte från `progress_pack`, version 3; se bonusbanorna i fas D). Den ligger i Preferences-mappen på Mac, i `localStorage` på webben och i SDL:s preferensmapp. Titelmenyns "Spela" fortsätter den sparade jakten.
- Banformatet har en ny sektion `GOAL` med banans sort och `catch_x`. Vatten, rörliga plattformar, springor, stenar och utlösare kommer med fas B, när banorna som behöver dem byggs.
- Provspelning: två datorspelare (`core/bot.c`) spelar varje bana i CI. Se [PROVSPELNING.md](../PROVSPELNING.md), som också tar upp de designfrågor provspelningen har väckt.
- Menyer (2026-12-10): titeln och pausen (Esc) är menyer med samma val på Mac, i SDL och på webben. Mac och SDL delar koden i `platform/common/menu.c`, och webben har samma val i HTML.
  - Titelskärmen (2026-12-11): namnet, "Tryck på en tangent" och ett litet skådespel där Mosslurven gäckar spelarna och kameran (`platform/common/titleshow.c`, samma på Mac, SDL och webben): han kikar ur mossan, flyr när kameran kommer närmare, dyker upp bakom dess rygg, dansar, smiter igen, knackar med nosen på rutan och smyger tillbaka. Därefter titelmenyn: Spela (fortsätter eller börjar), Ny jakt (bara med en sparad jakt; frågar först), Bonusbana, Spela över nätet, Så spelar man, Inställningar (Spelare, Ljud, Detaljnivå, Helskärm, Tangenter) och Avsluta.
  - Slutskärmen (2026-12-11): efter sista sagosidan "Hemma igen" visas festbilden, de stulna ljuden som kom hem, stämmorna i musiken och "Tack för att ni spelade!". En tangent leder till titelskärmen.
  - Pausen: Fortsätt, Börja om banan, Läs sidan igen (banan börjar om; i modigt läge kostar båda en sticka), samma inställningar och Till titeln.
  - Inställningarna sparas mellan körningarna: spelarvalet, ljudet och en detaljnivå som valts för hand. På Mac ligger de i filen "Midsommarnattens tjuv val" i Preferences-mappen, i SDL i `installningar.bin` bredvid framstegen och på webben i `localStorage`. Om ingen har valt detaljnivå mäter Mac-versionen fortfarande farten på första banan och väljer själv.
  - Ett val som skalet inte kan erbjuda visas inte: Mac saknar helskärm (spelet tar redan hela skärmen), SDL saknar ljud och webben detaljnivå och Avsluta.
  - "Spelare" väljer två personer, eller en person som Lasse eller Majken med datorn (`BOT_COMPANION` i `core/bot.c`) som den andra. Datorn går strax bakom och lämnar väsen framför personen åt personen. Den som spelar ensam styr sin figur med båda tangentuppsättningarna. Datorn är bara en källa till knapptryck, så reglerna är desamma. Valet sparas mellan körningarna överallt.
- Frågorna 10–12 är besvarade 2026-12-10, se PLAN.md: Mosslurven tröttnar efter varje skutt, nyckeln och kottarna träffar väsen på marken, ett väsen tar en dalahäst och nyckeln har ingen gräns för antal kast.

### Fas B: Tjärnen färdig (den vertikala skivan)

Det här är designdokumentets milstolpe 3: en hel region som visar hur hela spelet ska kännas.

- **Musiksystemet:** en liten tracker i C med samples, mönster och 4–6 kanaler, mixad i 11 kHz i 8 bitar.
  - Samma kod spelar på Mac via Sound Manager med dubbelbuffring, och på webben via Web Audio.
  - Varje återfunnet ljud slår på en kanal: klockan, visselpipan eller koskällan.
  - Midsommarvisan i speldosan blir grundmelodin.
- **Tjärnen 3-1:** finputs, och sedan näckrosbladen som rör sig i takt med Näckens fiol. Det kräver att musiken och kärnan delar takt. Takten räknas i kärnan, i steg, så den är deterministisk, och musiken följer kärnan.
- **Tjärnen 3-2, färdbana:** näckrosbladsflotten nerför bäcken. Banan rullar av sig själv, och spelarna kan bara hoppa, ducka och byta fil. Näckens virvlar suger in den som styr fel. En krasch kostar tid och visar en gag, men aldrig hela banan.
- **Tjärnen 3-3, möte med Näcken:** kasta stål i vattnet när fiolen tystnar. Näcken släpper då en stulen klocka.
- **Bäckahästen:** går att rida men vill ner i vattnet, så man måste hoppa av i tid. Den används här och i Myrens färdbana. *Byggt 2026-12-10 (`core/horse.c`):*
  - En blek häst med vattengräs i manen, efter Kittelsens *Nøkken som hvit hest*, betar vid stranden före den första tjärnen i Tjärnen 3-1 (x 1380). Banformatet har fått en valfri sektion `HRSE` ([LEVEL_FORMAT.md](../LEVEL_FORMAT.md)).
  - Den som landar på ryggen sitter upp. Hästen stegrar sig och galopperar sedan mot vattnet i 280 px/s, fortare än någon springer men långsammare än Mosslurvens skutt. Väsen i vägen skingras, och ryttaren kan inte skadas.
  - Vid vattnet dyker hästen i. Den som sitter kvar ramlar i och förlorar en dalahäst. Den som hoppar av i tid får hästens fart och ett högre hopp, cirka 140 px upp och 250 px fram, och kan inte styra förrän den landar. Tre smultron hänger i luften över tjärnen och nås bara så (eller från Lasses axlar).
  - Efter sju sekunder betar hästen på sitt ställe igen.
  - Datorspelaren hoppar av före vattnet om den hamnar på hästen, men rider den inte med flit.
- **Mosslurvens berättande animationer** (fly, kika fram, försvinna) och talgoxen som pipande ledtråd. *Byggt 2026-12-10:*
  - **Fly:** i ett "Nästan!" springer han framåtböjd med speldosan tryckt mot bröstet.
  - **Kika fram:** när han har väntat på spelarna i 1,5 sekunder hukar han sig ner i en mosstuva. Bara svampen, ögonen och näsan sticker upp, och han tittar bakåt mot spelarna. Talgoxen sitter på tuvan och piper ("titi-pyh!") var 1,8:e sekund, och då avslöjar den gömstället. När spelarna kommer närmare far han upp och iväg.
  - **Försvinna:** efter nära-fångsten dyker han ner i mossan medan han springer, tills bara svampen syns, och sedan är han borta. Talgoxen flyger iväg över träden.
  - **Talgoxen** bor på hans huvud. Den hoppar där ibland, och fladdrar ovanför honom när han springer eller hoppar. Den ritas bara; kärnan säger när den piper.
  - Mac och SDL har fått 20 nya bilder av Mosslurven och 5 av talgoxen.
- **Samarbete:** Majken på Lasses axlar, och Lasse som bär Majken över vatten. *Byggt 2026-12-10:*
  - Majken som landar på Lasses huvud sätter sig på hans axlar. Han går lite tyngre och hoppar lägre med henne.
  - Från axlarna hoppar hon med ↑ ungefär 165 px högt, mot 70 px annars. ↓ tar henne ner.
  - Hon kan skjuta kottar uppifrån, men inte blåsa maskros.
  - Lasses E med henne på axlarna är **axelkastet**: hon flyger cirka 185 px högt och 270 px fram och kan inte styra förrän hon landar. Mosslurven skuttar undan om hon kommer nära.
  - Med henne på axlarna vadar Lasse genom djupt vatten, långsamt. Hoppar hon av mitt i vattnet vadar han ut, men hon faller i.
  - Slås Lasse, hamnar i en bubbla eller hämtar andan, ramlar hon av.
  - I Tjärnen 3-1 har den andra tjärnen (3960–4260) inga näckrosblad längre: där måste Lasse bära Majken. Blomma 7 ligger på en hög stock (148 px upp) som bara nås från axlarna eller med axelkastet.
  - Datorspelaren klarar det: Lasse väntar vid stranden, Majken hoppar upp, och hon hoppar ner på andra sidan.

**Klart när:** fem personer har spelat hela Tjärnen och tycker att jakten och attackerna är roliga.

**Läget 2026-12-10:** musiksystemet är byggt, se [MUSIK.md](../MUSIK.md). Det är en tracker med sex kanaler i `platform/common/music.c`, som spelar på Mac, på webben och i SDL. Speldosans visa är skriven, och klockan, visselpipan och koskällan läggs till när stulna ljud återfinns. Takten räknas i kärnans steg (`MUSIC_STEPS_PER_ROW`).

Näckrosbladen finns: Tjärnen 3-1 har en sjö (x 1850–2240) i stället för stocken vid 2000, med fyra blad som går under på sina slag medan Näckens fiol spelar. Den som ramlar i hamnar på stranden före sjön och förlorar en dalahäst. Mosslurven vadar. Banformatet har fått lagren `water` och `lilies` ([LEVEL_FORMAT.md](../LEVEL_FORMAT.md)), och datorspelaren hoppar i takt. Bladen ritas på webben, i SDL och på Mac (oprövat på riktig Mac).

Finputsen av Tjärnen 3-1 (2026-12-10): banan är 5 400 px med en andra sjö, väsen träffar inte längre den som precis hoppar över dem, och Mosslurven vadar långsamt genom sjöarna så att spelarna hinner ikapp. Vid sjöarna krusas vattnet när ett blad går under. Se [PROVSPELNING.md](../PROVSPELNING.md).

Bäcken 3-2, den första färdbanan (2026-12-10), finns i `core/ride.c`. Bäcken bär båda flottarna framåt, och bilden ser nerför den bakifrån. Var och en har sin egen flotte och byter fil, hoppar och duckar själv. En sten eller en stock hoppar man över, under en gren duckar man, och runt en virvel styr man. En krasch kostar 2 % av natten och visar en gag, men aldrig en dalahäst, så färdbanan går inte att förlora. Klockor på vattnet är stulna ljud. Bäcken är 12 000 enheter lång, 40 sekunder. Webben ritar den med perspektiv. Mac och SDL ritar den med enkla former och figurernas vanliga bilder, och ritar om hela bilden varje gång (oprövat på riktig Mac, och kanske för tungt för en 601). Datorspelaren kan åka den.

Mötet med Näcken 3-3 (2026-12-10) finns i `core/encounter.c`. Det är en enda bild: stranden, två näckrosblad, en holme och Näcken på sin sten. Medan han spelar sjunker bladen i takt och tonerna från fiolen flyger mot spelarna; en ton kostar en dalahäst. Majkens kottar skjuter ner tonerna. När han sänker stråken tystnar fiolen i musiken, bladen stiger och ligger stilla, och då binder Lasses nyckel honom om den landar i vattnet vid stenen. Nyckeln medan han spelar får honom bara att skratta. Efter varje träff spelar han fortare och tystnar kortare stunder. Efter tre träffar släpper han en stulen klocka. Tar dalahästarna slut för båda börjar mötet om. Näcken är ritad efter målningarna (2026-12-10): Ernst Josephsons *Näcken* ger den bleka ynglingen med långt mörkt hår, bakåtkastat huvud, slutna ögon och fiolen högt, och forsskummet döljer honom nedtill. När fiolen tystnar öppnar han blekgröna, lysande ögon, och när stålet binder honom syns bara hårtovan och ögonen i vattenytan, som i Theodor Kittelsens *Nøkken*. Mac och SDL använder samma bilder. Finputsen samma dag: Näcken spelar långsammare och sänker stråken innan fiolen tystnar, en träff syns som ett stort plask, och tre märken över hans huvud visar hur många träffar som är kvar. Tonerna kommer glesare och flyger lågt, så att man kan hoppa över dem. En rad överst säger: kasta nyckeln i vattnet när fiolen tystnar. Bladet vid holmen flyter ut mot stenen i tystnaden, och en träff därifrån räknas dubbelt, men när han spelar igen flyter bladet tillbaka och sjunker. När han släppt klockan spelar han igen, ler och stryker fortare, och figurerna dansar på holmen i takt.

### Fas C: de andra regionerna, en i taget

Varje region får en plattformsbana, ett möte och en sagoboksida, och några av dem en färdbana. Regionerna görs i spelordning, men efter Tjärnen.

| Region | Bakgrund | Nytt i banan | Möte | Färdbana |
| --- | --- | --- | --- | --- |
| 1. Trädgården och ängen | Grön skymning | Introduktion runt midsommarstången. Tomten visar spåret och ger tips och lär ut kontrollerna en i taget | Jakt: Mosslurven flyr in i skogen | (senare) Skottkärra nerför backen |
| 2. Skogen | Midsommarnattens ljus | Stigar som leder fel, och skogsrået som lockar bort en spelare i taget | Vänd skogsrået om så att den ihåliga ryggen syns | (senare) Glidflykt under ett maskrosfrö |
| 4. Myren | Bauers dimskog, mörkare | Mörker där den ena spelaren bär lyktan, och gungfly | Lyktgubbarnas ringdans: följ rätt ljus | (senare) Ritt på bäckahästen över tuvorna |
| 5. Berget | Bauers dimskog | Vittrornas grottor där gångarna rasar om man stör, och stenar som Lasse lyfter | Ring kyrkklockan så att bergtrollet flyr | Gruvvagn där spelare 2 lägger om växlarna |
| 6. Mosslurvens kulle | Gryning vid kullen | Kullen full av stulna saker. Banan förändras när ljuden återförs | Jakt mot soluppgången | Jakt i gryningsljuset |

**Trädgården och ängen, region 1 (2026-12-10).** Två banor ligger nu först i spelet, före Tjärnen. Gamla sparade spel flyttas så att de fortsätter där de var.
- *1-1 Trädgården* (`core/tomte.c`) börjar vid midsommarstången. Tomten står med sin lykta vid nio ställen längs banan, ger ett tips i taget om tangenterna, och travar vidare när spelarna gått förbi honom. Väsendena kommer först ett i taget.
- *1-2 Skottkärran* (`core/ride.c`, `vehicle` `barrow`, 2026-12-11) är regionens färdbana: nerför backen i Tomtens skottkärra, sedd bakifrån. Lasse skjuter och styr och lyfter kärran över gärdesgårdarna, Majken sitter högt i den och duckar under tvättlinorna, och hönorna schasas bort med nyckeln eller en kotte.
- *1-3 Jakten över ängen* (`core/chase.c`, 1-2 fram till skottkärran) är regionens möte. Mosslurven springer mot skogen och kastar mosstussar bakåt, och den som träffas förlorar en dalahäst. Kottarna skjuter ner tussarna. Tre träffar på honom får honom att snubbla och tappa stulna ljud. När han når skogsbrynet är banan klarad.
- Bakgrunden är `skymning`, med stugor, gärdesgårdar, björkar och hässjor i stället för stockar.
- Tomtens tips nämner de tangenter man själv har valt i menyn. I texterna står platshållare som `{L0}` (Lasses tangent för vänster) och `{M4}` (Majkens attack), och skalen fyller i namnen (`menu_expand_keys`, och samma sak på webben).
- Väsendena kommer först ett i taget, så att den som spelar för första gången hinner lära sig. Se [PROVSPELNING.md](../PROVSPELNING.md).
- Mac och SDL har nu bilder per bana och en palett per region (beslut 3): 96 färger är gemensamma för figurer, föremål och skyltar, och resten tas från regionens egna bilder. Paletten byts när en bana i en annan region kommer, bakom sagoboksidan. Figurerna fångas nu utan regionens färgton, så på Mac ser de likadana ut i alla regioner; i Tjärnen saknar de alltså månskenstonen de hade förut.
- Bilddatan var då 2,5 MB och Mac-programmet fick 6 MB minne. Sedan 2026-12-10 laddas bilderna per region och partitionen är 7 MB, se "Minne på Mac" under avsnitt 4.
- Målningarna nedan är ännu inte med på sagoboksidorna, eftersom de måste laddas ner först.
- Oprövat på riktig Mac.

**Skogen, region 2 (2026-12-10).** Två banor ligger mellan Trädgården och Tjärnen. Gamla sparade spel flyttas så att de fortsätter där de var (sparfilens version 2).
- *2-1 Skogen* (`core/rade.c`) går genom granskogen i midsommarnattens ljus (bakgrunden `midnattsljus`). Tre stigar av stockar klättrar uppåt med smultron och blommor, och vid var och en pekar en skylt mot "Kullen". Den som följer en sådan stig till slutet har gått i ring och står där den började. Mossan på marken visar rätt väg. Den som hoppar ner i tid får behålla bären.
- Skogsrået visar sig tre gånger, bakom den som går först, och sjunger. Den av spelarna som har kommit ifrån den andra (minst 110 px) och är närmast henne går som i drömmar mot henne och kan varken hoppa eller anfalla; att hålla åt andra hållet saktar bara ner. Den andra tar hen i handen, eller träffar rået med nyckeln eller en kotte. Då vänder hon sig om, ryggen är ihålig som en murken stubbe, och hon flyr och tappar en blomma. Når den lockade fram till henne kostar det en dalahäst. Tillsammans är de säkra.
- *2-2 Glidflykten* (2026-12-11) är en plattformsbana med `scroll`: bilden rullar av sig själv, och fröna räcker hela banan. Man glider mellan grenarna högt uppe, och uppvindarna lyfter. Granstammar (`gates` i Skogen) stänger marken, så den som faller tar sig upp i uppvinden före nästa stam. Den som blir efter bärs vidare av vinden, och den som då står på marken förlorar 1 % av natten.
- *2-3 Mötet med skogsrået* (2-2 fram till glidflykten) är en bild, som mötet med Näcken. Hon vänder sig mot den som är närmast och lockar den, och stål mot hennes framsida får henne bara att skratta. Bara en träff i den ihåliga ryggen räknas: den ena håller hennes blick medan den andra smyger bakom henne. Då och då vänder hon sig om och lyssnar mot skogen, och då kan också den som spelar ensam med datorn träffa henne. Efter varje träff är hon borta en stund och vänder sig fortare. Efter tre träffar flyr hon och tappar koskällan.
- Skogsrået är ritad i prototypens stil: framifrån en ung kvinna med långt ljust hår, krans och mossgrön klänning, och längs ryggen syns kanten av hålet; bakifrån en öppen stubbe med två lysande ögon, och en kosvans under fållen. Hon sjunger med ett eget ljud (`SFX_SING`), och noter svävar över den hon lockar.
- Datorspelaren håller emot när den lockas, går för att ta den andra i handen och ställer sig i mötet på andra sidan om henne än den andra spelaren.
- Bilddatan är 3,2 MB. Sedan 2026-12-10 ligger bara de delade bilderna i programmet, och en region i taget läses från resursfilen (se "Minne på Mac" under avsnitt 4).
- *Glidflykten (2026-12-10):* två gånger i 2-1 står ett jättelikt maskrosfrö vid en uppvind (`core/seed.c`). Den som tar det bär det med båda händerna i 10 sekunder och kan inte kasta, skjuta eller blåsa; anfall släpper det, och en knuff blåser bort det. Att hålla hopp i luften glider: fallet går högst 60 px/s (100 px/s för Lasse med Majken på axlarna), och uppvinden lyfter en upp till trädtopparna, där ett smultron och en blomma väntar. Det är frivilligt, och datorspelaren släpper fröet direkt. Skogens färdbana under fröet väntar fortfarande; den blir en variant av `core/ride.c` och kan återanvända fröets bilder.
- Oprövat på riktig Mac.

**Myren, region 4 (2026-12-10).** Två banor ligger efter Tjärnen: 4-1 över myren och 4-2, lyktgubbarnas ringdans.
- *Mörkret och lyktan* (`core/bog.c`): banan ligger i mörker, och lyktan står vid starten. Den som bär den har bara en hand fri, och anfall ställer ner den. En knuff får bäraren att tappa den.
- *Gungflyn:* fyra gölar med tuvor av mossa och ängsull. En tuva sjunker under den som står på den och ger vika efter ungefär 1,6 sekunder, så man måste hålla sig i rörelse.
- *Irrbloss* svävar i en åtta och lyser upp mörkret runt sig. Över vattnet hänger de ovanför hoppen; ett vid stockarna hänger lågt och går att slåss mot.
- *Väsendetabellen* (`CREATURE_DEFS`) är byggd, och irrblosset är det första väsendet i den. Vittror, grodor och kråkor flyttades utan att kontrollsummorna ändrades.
- Två lyktor längs banan, vid 2560 och 3840. Bilderna för region 4 är 0,68 MB och läses från resursfilen på Mac.
- Provspelning: de vana datorspelarna klarar banan i 98 % av rundorna, "barnen" i cirka 65 %, så Myren är svårare än de tidigare regionerna.
- *4-2 Ritten på bäckahästen* (`core/horse.c`, 2026-12-11) är en plattformsbana med `scroll` och hästen. Den bär båda och väntar en stund på den andra. Den dyker i varje göl, kommer upp på andra sidan och kan ridas igen. Den som sitter kvar ramlar i och förlorar natt, inte en häst.
- *4-3 Lyktgubbarnas ringdans* (`core/ring.c`, 4-2 fram till ritten) är regionens möte, en enda mörk bild. Fem lyktgubbar dansar i ring, och en av dem bär visselpipan Mosslurven lämnade hos dem. Före varje dans klingar och lyser den rätta. Under dansen snurrar ringen och två byter plats genom mitten då och då, allt snabbare. När dansen stannar svävar de stilla i 8 sekunder och spelarna kastar på den de tror på. I lyktans sken grinar de falska, men den som bär lyktan kan inte kasta: en lyser, den andra kastar. De främre träffas stående, de bakre med ett hopp. Tre rätt, och de skingras och tappar visselpipan; ett fel får dem att skratta och dansa igen, och priset är natten. Datorspelarna klarar mötet i alla rundor på 40–85 sekunder, men de läser ansiktena perfekt, så mötet bör provspelas av människor.

**Berget (region 5), påbörjad 2026-12-10.** Bakgrunden är `bauerdimma`, som i Myren men utan mörker.
- *5-1 Berget* (`core/stone.c`) går uppför berget förbi vittrornas gångar.
  - *Stenarna:* Lasse lyfter en sten med ner på marken och bär den över huvudet. Attack kastar den, ner ställer den framför honom och ner i luften släpper den rakt ner. En knuff får honom att tappa den. En sten som ligger bär uppifrån som en stock, och stenar står på stenar. En kastad sten fäller väsen. Ställs en sten nära en klippa hamnar den tätt intill, som ett trappsteg.
  - *Klipporna:* två klippor är för höga att hoppa upp på. Man klättrar från en sten vid foten, och Majken kan hoppa från Lasses axlar.
  - *Vittrornas grind:* rötterna reser sig så länge något trycker ner hällen framför dem, en spelare eller en sten. Lasse bär dit stenen så att båda kommer igenom.
  - *Grottorna:* i två gångar tål taket inte oväsen. Magplask, en sten som landar hårt och stålnyckeln under taket får det att knaka, och 1,3 sekunder senare faller stenar där spelarna stod. Den som springer undan klarar sig, och en sten i huvudet kostar en dalahäst.
  - *Datorspelarna:* kartan säger var en sten behövs (`goal_x`). Datorspelaren som Lasse hämtar och ställer stenarna, båda klättrar från stenen i två raka hopp, den som kommer först väntar vid grinden och båda springer när taket knakar.
  - *Provspelning (rättad 2026-12-11; siffrorna i commiten var inaktuella):* de vana klarar banan i alla rundor och förlorar 3,3 dalahästar per runda, "barnen" klarar 78 % och "barnen" med datorn som medspelare 93 %. Med natten i etapper använder de 12–44 % av Bergets 8 minuter.
  - *Majkens del (2026-12-11):* hon kan inte lyfta en sten, men hon knuffar den. Hon lutar sig mot den en stund (0,3 s) och knuffar den sedan sakta framför sig (55 px/s), om inte en grind, en annan sten eller något som står på den hindrar. En liggande sten stoppar henne som en vägg upp till sin överkant, och hon tar sig upp på den med ett hopp. Lasse går förbi stenar som förut.
  - *Tornet (beslut 2026-12-11: obligatoriskt):* står Majken på en sten när Lasse lyfter den, bär han henne däruppe, 134 px över marken. Därifrån hoppar hon cirka 200 px högt, högre än från axlarna (cirka 166) och axelkastet (cirka 184). Med henne på stenen kastar han den inte, och ställer han ner den följer hon med. Den sista klippan i 5-1 är bytt mot tornet. Hällen som öppnar de sista rötterna ligger på en hylla 190 px upp (en häll med `latch`: rötterna står kvar uppe när de väl har rest sig helt). Lasse ställer stenen vid hyllan, Majken ställer sig på den, han lyfter och bär henne under hällen, och hon hoppar upp. Den som är påhittig kan också nå upp med axelkastet från ett hopp, eller från axlarna när Lasse står på en sten; det är tillåtet, för båda behövs ändå. Blomma 6 ligger på hyllan.
  - *Kyrkklockan:* i slutet av banan tappar Mosslurven kyrkklockan, som ska ringas mot bergtrollet i 5-2.
  - *Springan (2026-12-11):* sist i banan står en hög av vittrornas stenar med en låg springa vid foten. Lasse kommer inte igenom den, och bubblan tar honom inte förbi den. Majken kryper in med ↓ (eller glider in i full fart och kryper vidare där glidningen slutar). Där inne kan hon varken hoppa eller skjuta, och hon kryper i 70 px/s. På andra sidan ställer hon sig på en häll med `latch`, och högen reser sig för gott. Mötet med bergtrollet och gruvvagnen byggdes 2026-12-11. Bilderna för region 5 är 0,68 MB.

**Målningar som förlagor (beslutat 2026-12-10).** Fria målningar från tiden runt 1900 (public domain, på Wikimedia Commons) används på två sätt. I banorna är de förlagor till form och färg i de fem bakgrundslagren, som ritas i prototypens stil. På regionens sagoboksida visas en av dem som den är. Tjärnen har redan sin bakgrund.

| Region | Bana | Målning | Används till |
| --- | --- | --- | --- |
| 1. Trädgården och ängen | 1-1 | Prins Eugen, *Sommarnatt på Tyresö* (1895) | Himmel och bortre lager |
| | 1-1, 1-3 | Anders Zorn, *Midsommardans* (1897) | Stången och gårdarna i mitten och nära lagret. Sagoboksidan |
| 2. Skogen | 2-1, 2-3 | John Bauer, *Humpe in the woods* (1913) | Stammar i mitten, nära lagret och förgrunden. Sagoboksidan |
| | | Foto, *Granskog vid Holma* (CC0) | Detaljer i de nära lagren |
| 4. Myren | 4-1 | John Bauer, *Skogsrået* (1916) | Bortre lagren och dimman. Sagoboksidan |
| | 4-1, 4-3 | John Bauer, *I villande skogen* (1906) | Mittlagret i den mörka delen. Irrblossen ritas fritt |
| 5. Berget | 5-1 | John Bauer, *Stugan vid bergets fot* (1914) | Bergväggen, stugan och träden utanför |
| | 5-2 och grottorna | John Bauer, *Bergaporten* (1918) | Porten in i berget, där gruvvagnen börjar. Sagoboksidan |
| 6. Mosslurvens kulle | 6-1, 6-2 | Theodor Kittelsen, *Soria Moria* (1900) | Himmel och bortre lager i gryningen. Sagoboksidan |
| | 6-3 och slutsidan | Karl XV, *Norskt landskap i morgonbelysning* | Morgonljuset när natten tar slut |

De flesta Bauer-bilderna är ungefär kvadratiska och måste komponeras om till de breda lagren. Konstnärerna krediteras i spelets eftertexter.

**Näcken i Tjärnen.** Tjärnen har redan sin bakgrund, men Näcken, tjärnen och sagoboksidorna för 3-2 och 3-3 får förlagor från de här bilderna:

| Bana | Målning | Används till |
| --- | --- | --- |
| 3-3 | Ernst Josephson, *Näcken* (1882), [Commons](https://commons.wikimedia.org/wiki/File:Ernst_Josephson-Näcken.jpg) | Fiolspelarens pose. Sagoboksidan Näcken |
| 3-3 | Ernst Josephson, skiss till *Näcken* (1881), [Commons](https://commons.wikimedia.org/wiki/File:Ernst_Josephson_Sketch_for_the_Water_Sprite_Thielska_166c.tif) | Färgen på vattnet och klipporna runt stenen |
| 3-1, 3-3 | Theodor Kittelsen, *Nøkken* (1904), [Commons](https://commons.wikimedia.org/wiki/File:Nøkken_at_Nasjonalgalleriet.jpg) | Den mörka tjärnen med näckrosor, för de nära lagren |
| 3-2 | Theodor Kittelsen, *Nøkken* (1887–92), [Commons](https://commons.wikimedia.org/wiki/File:Theodor_Kittelsen_-_Nøkken,_1887-92_(The_Water_Sprite).jpg) | Sagoboksidan Bäcken |
| 3-1 | Nils Blommér, *Näcken och Ägirs döttrar* (1850), [Commons](https://commons.wikimedia.org/wiki/File:The_Water-Sprite_and_Ägir's_Daughters_(Nils_Blommér)_-_Nationalmuseum_-_18200.tif) | Månljus och dimma över vattnet |
| (senare) | Theodor Kittelsen, *Nøkken som hvit hest* (1907), [Commons](https://commons.wikimedia.org/wiki/File:Theodor_Kittelsen_-_Nøkken_som_hvit_hest.jpg) | Idé till bäckahästen. Låg upplösning |

Alla är public domain. Göteborgs konstmuseums skarpare foto av Josephsons *Näcken* är CC BY 4.0 och kräver att museet nämns, så den fria versionen ovan används.

- **Mörkret i Myren** ritas med en fast mask runt lyktan, inte med ljus som räknas fram, så att det går i 25 bildrutor per sekund på en 601. *Byggt 2026-12-10:* på webben en SVG-mask med runda hål; på Mac och i SDL rastreras mörkret rad för rad med bläck i schackruta mellan ljuscirklarna (`draw_darkness` i `scene.c`), vid lyktan, de tända lyktorna och varje irrbloss. Hur mycket det kostar på en riktig 601 är inte mätt.
- **Nya väsen** ritas i prototypens stil (beslut 1) och går genom samma bildflöde: skogsrået, irrbloss, bergtrollet, tomten, Näcken och bäckahästen.

**Klart när:** spelet går att spela igenom från trädgården till kullen.

### Fas D: finalen och extramaterialet

- **Finalen:** spelarna väljer en av tre gåvor (designdokumentet lånar Hugos repval). Fel gåva ger en rolig scen och ett nytt försök. Rätt gåva är speldosans melodi, spelad på de återfunna ljuden. Den leder till försoningen och midsommarfesten där Mosslurven dansar.
  - *Byggt 2026-12-11, i slutet av 6-3 (`core/kulle.c`):*
    - Gåvorna valdes 2026-12-11: Majkens bukett, en dalahäst och ett notblad med speldosans visa. Man bär fram gåvan.
    - Mosslurven sitter 5 s när han har gett upp, och sedan blir han sorgsen. Natten står still från det att han sätter sig.
    - De tre gåvorna ligger på den sida av toppen där han inte sitter, i en ordning som slumpas varje natt.
    - Man tar en gåva genom att stanna vid den i 0,3 s, så den som bara går förbi tar ingen. Man bär en gåva i taget ända fram, och den ges när man kommer inom 70 px från honom.
    - Buketten får honom att nysa, och på webben yr blommorna omkring. Dalahästen är för liten, och han trillar omkull. Efter 3,6 s ligger gåvan på sin plats igen.
    - Notbladet: visan spelas på alla instrument i 8 s, han räcker fram speldosan i 3,5 s och dansar på festen i 8 s. Sedan är banan klar och slutsidan visas. Den har fått en ny text om försoningen och festen.
    - Datorspelarna bär fram notbladet. Barn tar först den gåva som ligger närmast.
    - Mosslurven har tre nya rörelser: sorgsen (två bilder), räcka fram speldosan och dansa (fyra bilder).
  - *Avvikelser:*
    - Gåvorna ligger på marken, inte på stenar.
    - Ingen tår faller när han är sorgsen.
    - Festen är bara hans dans på toppen, utan midsommarstång och utan andra gäster.
    - Visan spelas på alla instrument, inte bara på de ljud man har hittat.
    - I SDL och på Mac nyser han med skrämd min, men blommorna yr inte.
    - Finalen har inga egna ljud för nysningen och fallet. Bara spelets vanliga ljud spelas där.
- **Bonusbanor:** en per region, som öppnas med en hel bukett av de sju blommorna. Formen är beslutad 2026-12-10. *Ramen och alla sex bonusbanor är byggda 2026-12-11.*
  - *Formen:* en skärm som loopar (ut till höger, in till vänster), 613 enheter bred som mötena, med stillastående kamera. 30 sekunder med ett timglas. Man samlar midsommarsmultron som kommer i omgångar om sju. Väsen tar inga dalahästar; den som träffas tappar sina tre senaste smultron. Man kan inte förlora.
  - *Vinsten:* var tionde smultron ger en dalahäst, och en hel omgång ger en extra ton, en liten stämma i musiken som sparas. En öppnad bonusbana kan spelas om från titelmenyn.
  - *Regionerna:* Trädgården: midsommarstången snurrar och kransarna är plattformar, Tomtens katt jagar. Skogen: maskrosfrön driver förbi, man glider upp i grantopparna i uppvindar. Tjärnen: näckrosbladen sjunker i dubbel takt. Myren: mörker, irrbloss visar smultronen men hälften leder ut i gungflyn. Berget: stenar rasar i takt, Lasse bygger trappor medan Majken plockar. Kullen: de stulna sakernas högar, en spark ger regn av smultron men väcker en vittra.
  - *Spelflödet:* bonusbanorna ligger i en egen tabell `BONUS_LEVELS[6]`, inte i `LEVELS`, så att gamla sparfiler inte behöver flyttas. En bana som klaras med en hel bukett (`game_state.bouquet`) leder till regionens bonussida och bonusbanan före nästa bana, i ett nytt läge `CAMP_BONUS`. Natten står still där, och gryning och game over finns inte.
  - *Sparandet:* sparblocket växer från 32 till 40 byte (version 3) med en mask för öppnade bonusbanor, antalet extra toner (`voices`, högst 99) och sparade reservhästar. Mac, SDL och webben läser fortfarande gamla block om 32 byte. Version 3 sparar också varje bana med ett fast id (region och plats i regionen, `level_info.id`) i stället för platsen i `LEVELS`, så att nya banor aldrig flyttar gamla sparade spel ([PLAN_BANOR.md](PLAN_BANOR.md), beslut 11).
  - *Byggt i Trädgården:* bonusbanan `tradgarden_bonus.tmx` ("Kring midsommarstången"). Stången mitt i bilden snurrar, och fyra kransar på dess armar är plattformar som bär den som står på dem; de hänger 45 enheter över varandra, så man klättrar uppåt från krans till krans. Tomtens katt (`katt`, rörelsen `MOVE_CHASE`) sitter och tvättar sig en stund och springer sedan efter den närmaste på marken. Nyckeln och kottarna får den att ramla en stund, men den försvinner aldrig. Var tionde smultron ger en reservhäst (högst tre sparade), som kommer springande när någon har slut på dalahästar i en senare bana. Datorspelarna klarar bonusbanan och klättrar på kransarna.
  - *Byggt i de andra regionerna (2026-12-11):* banorna `skogen_bonus`, `tjarnen_bonus`, `myren_bonus`, `berget_bonus` och `kullen_bonus` är byggda av det som regionerna redan har.
    - Skogen: frön och två uppvindar upp till grantopparna, och en kråka.
    - Tjärnen: en göl med fyra näckrosblad som sjunker i dubbel takt (`lily_depth` med dubbla steg när `bonus.on`), och en groda.
    - Myren: mörker med lyktan, tre irrbloss och gungfly i en göl.
    - Berget: två klippor som Lasse når från stenarna, och ett överhäng som rasar.
    - Kullen: två hyllor med stulna saker som rasar, tre vittror och smultron på höga hyllplan.
    - En omgång som inte är helt plockad efter 20 s ger plats åt nästa, utan ny stämma (`BONUS_ROUND_TICKS`), så att ett smultron som är svårt att nå aldrig stoppar banan.
    - Regionens tips visas inte i bonusbanorna.
    - Datorspelarna tar sig över gölen åt höger, runt loopen.
    - Datorspelarna plockar 8–18 smultron per minut, och Trädgården ger 14,5.
    - *Avvikelser:* Skogens fröer räcker 10 s, som i 2-1. Bergets stenar i takt, Kullens smultronregn och Myrens irrbloss som leder fel byggdes 2026-12-11. "Sparken" på Kullen är magplasket under en hylla, som redan fick sakerna att rasa.
  - *Inte gjort än:* de extra tonerna sparas men hörs ännu inte i musiken (`platform/common/music.c`).
  - *Loopen:* x räknas modulo bredden för figurer, väsen och skott, och avståndskontrollerna i loopläget räknar avståndet runt kanten. Det som står nära en kant ritas två gånger. Billigt på en 601, eftersom bakgrunden inte skrollar.
- **Maran:** står spelarna stilla för länge rider hon in dem i en baklängesvärld. Beslutat 2026-12-10: i drömmen jagar Mosslurven spelarna.
  - *Banan:* den bana man nyss klarade, speglad när den laddas (x blir längden minus x), så att man springer åt vänster tillbaka till början. Inget nytt baninnehåll behövs.
  - *Jakten:* Mosslurven, större och mörkare, jagar med jaktkoden från ängen (`chase.c`) och gummibandet vänt, så att han håller sig strax bakom. Den som blir tagen vaknar, och spelet går vidare utan förlust. Den som når början hittar något fint, till exempel en drömblomma eller en extra ton.
  - *Musiken:* speldosans visa baklänges; `music.c` stegar raderna bakifrån.
  - *Utlösaren:* båda spelarnas tangenter släppta och båda på marken i 20 sekunder, bara i plattformsbanor och högst en gång per region (en bit i sparfilen). Efter 12 sekunder hörs hovar, bilden mörknar i kanterna och Marans skugga syns; en knapptryckning avbryter. Den som väntar på den andra spelaren utlöser inget, och pausen stoppar räkningen.
  - *Nytt att rita:* Maran som en mörk ryttare, och en mörkare palett för Mosslurven. Arbetet är medelstort; tyngdkraft upp och ner och att spola tiden bakåt valdes bort.
  - *Byggt 2026-12-11:* `core/mara.c`, `level_mirror` i `core/level.c`, och drömmen i `campaign.c`.
    - Utlösaren räknar steg då båda spelarnas tangenter är släppta och båda står på marken. Efter 12 s hörs gnägget, texten "Hör ni hovarna?" visas, kanterna mörknar och Marans skugga rider över himlen. Efter 20 s rider hon in dem.
    - Hon kommer bara i plattformsbanor som inte rullar. Hon kommer en gång per region, både när man klarar drömmen och när man blir tagen. Det sparas i bitarna 8–13 av sparfilens ord för de öppnade bonusbanorna, så sparfilen är fortfarande version 3.
    - Under drömmen sparas banan som den var (`campaign_t.awake`). Efter drömmen laddas den igen, och spelet går vidare därifrån. Natten står still i drömmen, och inget kostar en dalahäst.
    - Mosslurven svävar i den sista spelarens höjd. Är han mer än 200 px efter rusar han, och närmare springer han 140 px/s, lite långsammare än Lasse. Vid vatten stannar han 120 px före stranden.
    - Den som ramlar i vattnet hamnar på stranden igen, och då viker Mosslurven undan. Den som blinkar efter en smäll kan inte bli tagen.
    - Den som når banans början får en drömstämma (`voices` + 1), likadan som en hel omgång smultron i en bonusbana.
    - Musiken spelar bara speldosan, och raderna spelas bakifrån (`music.c`).
    - *Avvikelser:*
      - Drömmen är banan som man somnade i, inte den som man nyss klarade.
      - Mosslurven jagar med egen kod i `mara.c`, inte med jaktkoden från ängen, och han kastar ingen mossa.
      - Vatten utan näckrosblad, där Lasse vadar med Majken på axlarna, är torrt i drömmen. Bladen behåller sin takt i den ordning man kliver på dem.
      - Väsen, blommor, stenar, grindar och lyktor finns inte i drömmen, och den är inte mörk.
      - Maran har ingen egen bild. På webben är hon en svart siluett, och i SDL och på Mac är hon byggd av ellipser och trianglar.
      - På webben är Mosslurven större och mörkare. I SDL och på Mac är han en bred svart skugga.
      - Drömstämman hörs ännu inte i musiken, precis som bonusbanornas stämmor.
      - Drömmen över nätet är inte provad.
- **Färdbanorna som väntat:** trädgården, skogen och myren.
- **Tävlingsläge:** den som plockar flest blommor på en bana vinner sagoboksidan. Det passar bäst i bonusbanorna, där båda har samma skärm och samma tid och räkningen syns: den som har flest smultron vinner.
- **Lasse kastar upp Majken** (axelkastet).

**Klart när:** spelet har ett slut, alla banor finns och de sex bonusbanorna går att nå.

### Fas E: nätverksspel (kan göras parallellt med fas C och D)

*Påbörjad 2026-12-10, se [NATVERK.md](../NATVERK.md):*
- Låst takt finns i `platform/net/lockstep.c` och har tester.
- Reläet är byggt i Node utan beroenden (`tools/relay/relay.mjs`). Det visar också spelet på hemnätverket.
- Webben har fått menyvalet *Spela över nätet*: bjud in och få en kod (och en länk), eller gå med med koden. Reläet på internet är igång sedan 2026-12-11, och två webbsidor på GitHub Pages har spelat mot varandra genom det.
- SDL-skalet kan spela över TCP.
- Mac har fått AppleTalk (NBP och ADSP) mellan två Macar och MacTCP mot reläet, i menyn *Spela över nätet*. Det är inte prövat på en riktig Mac än.
- En egen bild per spelare, med ett mjukt gummiband (700–1 200 px) i stället för bubblan vid bildkanten.
- Sagoboksidan när förbindelsen bryts finns, och en dold flik på webben spelar vidare med datorn (2026-12-12). Det som återstår är prov på riktiga Macar.

- **Låst takt** (beslut 5): varje steg skickar 1 byte knapptryckningar per spelare. Båda sidor kontrollerar `game_hash` var 50:e steg och avbryter med en sagoboksida om de skiljer sig, vilket inte ska kunna hända.
- **Relä:** ett litet program i Node som tar emot WebSocket med https från webben och vanlig TCP från Macen (MacTCP eller Open Transport). Det skickar bara vidare och räknar ingenting.
- **AppleTalk mellan två Macar:** medspelare hittas med NBP i en lista i stil med Väljaren, och data går över ADSP.
- **Egen kamera per spelare** i nätverksläget, med ett mjukt gummiband mellan spelarna.
- **Tappad förbindelse:** båda skärmarna pausar och visar en sagoboksida.

**Klart när:** en Mac och en webbläsare spelar en hel region tillsammans.

### Fas F: polering och släpp

- **Inställningsdialog** för tangenter, med preferensfil och ett alternativ utan numeriskt tangentbord för PowerBook. *Byggt 2026-12-10, se nedan.*
- **Ghostingtest** av vanliga tangentkombinationer på ADB-tangentbord.
- **Engelsk text:** strängtabellerna finns redan förberedda för fler språk. *Beslutat 2026-12-10: spelet är bara på svenska.*
- **Ljudeffekterna:** de tillfälliga pipen byts mot levande ljud. *Byggt 2026-12-10, se nedan.*

**Läget 2026-12-10, tre putsningar:**
- **Tangenter:** menyvalet Tangenter visar Lasses och Majkens fem tangenter (vänster, höger, hoppa, ner och attack) i två spalter, och vilka rörelser de ger. Välj en tangent och tryck på den nya. En tangent som redan används byter plats med den gamla, så ingen tangent gör två saker. Shift och Kommando kan aldrig bli speltangenter, och inte heller Esc, R, F1, F2, M och F, som skalen använder själva. Esc ångrar. Standardtangenter återställer A D W S E och piltangenterna med Enter. Det numeriska tangentbordets Enter räknas som Enter på Mac och i SDL, så PowerBook-tangentbordet fungerar som förut.
  - Menyn är gemensam för Mac och SDL (`platform/common/menu.c`, `menu_bind`), och webben gör likadant i HTML. Tangenterna sparas som skalets egna koder: Apples tangentkoder på Mac, SDL:s scancodes och webbläsarens `key` i `localStorage` (`msnt-keys`).
  - På Mac visas tangentens tecken enligt Macens tangentbordslayout (KCHR), så ett svenskt tangentbord visar Å, Ä och Ö.
  - Inställningsfilen har blivit version 2 med 32 byte: de tio tangenterna har tillkommit. En fil av version 1 läses fortfarande.
- **Bara svenska:** en engelsk version byggdes och togs bort igen samma dag; det räcker att spelet är på svenska. Webbsidans sista hårdkodade texter (banvalet och tangentraden) ligger nu i `core/strings_sv.c` som allt annat, och ett test (`tests/test_strings.c`) kontrollerar att alla tecken finns i Mac-typsnitten, som bara har ASCII och åäöÅÄÖéÉüÜ×…–←→↑↓·.
- **Ljudeffekter:** `platform/common/sfx.c` är en liten synt med upp till sex lager per ljud: fyrkant med valfri pulsbredd, triangel, sågtand, sinus och filtrerat brus, med tonsvep, arpeggio, vibrato och envelope. Allt räknas i heltal, så Mac, webb och SDL får samma bytes. Nyckeln viner iväg och klingar, slangbellan snärtar, magplasket dunsar, fickuret tickar och slår, maskrosen blåses, en stulen klocka ringer, blommorna glittrar, plasket stänker droppar, talgoxen piper "ti-ti-pyh" och bäckahästen gnäggar och frustar. `./build/msnt_sfx_wav ljud.wav` skriver alla ljuden till en WAV-fil att lyssna på. De är upp till 1,1 sekunder och tar cirka 80 kB på Mac.
- Oprövat på riktig Mac.
- **Svårighetsbalans:** fler liv för bossarna i tvåspelarläget, och farten i jakten.
- **Prestanda på riktig 601 och 603** ([PRESTANDA.md](../PRESTANDA.md)): `dcbz`, och kopiering i assembler om det behövs.
- **Instruktioner i spelet:** *Byggt 2026-12-10.* Titel- och pausmenyn har *Så spelar man*, fem sidor som bläddras med ← →: jakten och natten, dalahästar, blommor och stulna ljud, Pappa Lasse, Majken, och en eller två spelare och nätspel. Sidorna om figurerna nämner de tangenter man har valt. Samma sidor finns på Mac, i SDL (`platform/common/menu.c` och `scene.c`) och på webben.
- **Manual, hemsida och släpp:** diskavbild och StuffIt-arkiv, och utgivning på arkiv för retro-Mac.
- **Test på tre olika Mac-modeller.** Det kräver någon med riktiga maskiner.

**Klart när:** inga kända allvarliga buggar finns, och spelet går stabilt på tre Mac-modeller.

## 4. Teknik som behöver byggas, och var

| Del | Var | Kommentar |
| --- | --- | --- |
| Spelflöde, banföljd, liv, bubbla | `core/game.c`, ny `core/flow.c` | Deterministiskt, så att korsspel och repriser fungerar |
| Nya sektioner i banformatet | `tools/banor/build_level.py`, `core/level.c`, [LEVEL_FORMAT.md](../LEVEL_FORMAT.md) | Byggt: formatet är fortfarande version 1, och nya sektioner läggs till efter hand (okända hoppas över) |
| Färdbanor | ny `core/ride.c` | Rullande kamera, filer, hinder i fast mönster |
| Möten | ny `core/encounter.c` | Ett litet tillståndsschema per väsen, styrt av banfilens utlösare |
| Musik | ny `platform/common/music.c` | Tracker i heltal, samma bytes överallt. Takten kommer från kärnan |
| Sagoboksidor | `platform/common/scene.c`, webbsidan | Helbild med text. Byte av palett sker här |
| Nya figurer och väsen | webbsidans SVG, `tools/capture` | Samma bildflöde som nu |
| Små väsen som data | `core/actors.c` | *Byggt 2026-12-10 med Myren:* `CREATURE_DEFS` med rörelse (`MOVE_PATROL`, `MOVE_HOP`, `MOVE_WAVE`, `MOVE_HOVER`) och flaggan `flies`; irrblosset är det första nya väsendet. Beslutat 2026-12-10: byggs när Myren behöver sitt första nya lilla väsen (troligen irrblosset), inte före. En lätt tabell `CREATURE_DEFS` med rörelse (patrull, hopp, våg), reaktion per vapen och en flagga för flygande, som ersätter de utspridda kontrollerna av kråkan i `bot.c`, `horse.c` och `actors.c`. Flytten av vittror, grodor och kråkor görs först, i en egen commit där självtestets kontrollsummor är oförändrade. Möten och stora väsen förblir egna filer. |
| Stenar och raszoner (Berget) | ny `core/stone.c`, `core/physics.c`, `core/bot.c` | Byggt 2026-12-10 i Berget 5-1 (se ovan), Majkens del (knuffa stenar, stå på den Lasse bär, tornet) och springan 2026-12-11. Beslutet: Lasse lyfter med S på marken, bär stenen över huvudet, kastar med E och ställer ner med S; S i luften släpper den rakt ner. Majken knuffar stenar, står på dem, också på den Lasse bär. Stenarna är trappsteg som bär uppifrån, och träffar skrämmer väsen. Nya lager `stones` (med `goal_x` som tips till datorspelaren), `plates`, `gates` och `cave` (taket rasar om man stör: magplask, stenkast, nyckeln). Fem pusselidéer: trappsteget, tornet, vittrornas grind, gången som rasar och springan. Varje obligatoriskt pussel ska gå att klara med datorn som den andra spelaren. |
| Spara framsteg | skalen | Preferensfil eller `localStorage`. Kärnan ger bara ut ett litet block med data |
| Nätverk | ny `platform/net/` och `tools/relay/` | Låst takt. Kärnan behöver bara en logg över knapptryckningar |
| Tangentval | `platform/common/menu.c`, skalen | Byggt 2026-12-10 som en sida i menyn, inte som en Mac-dialog |

**Minne på Mac:** *byggt 2026-12-10.* `tools/bilder/build_assets.py` delar bilddatan i två delar:
- **De delade bilderna** (figurer, väsen, föremål, skyltar och HUD:en, 0,76 MB) byggs in i programmet som förut.
- **Varje regions egna bilder** (himmel, bakgrundslager, mark, stockar, näckrosblad, förgrund, dekor och sagobilder) blir ett eget block. Sedan 2026-12-12 är blocket delat i åtta delar, `platform/mac/art_r<plats>_<del>.bin`: midsommarens bilder (0), julens (1) och sagobilderna för ett par i ett läge (2 + 2 × par + jul). Mac-bygget lägger dem i resursfilen som `'ARTR'` 128 + plats × 8 + del.
- **Laddningen:** när banans region byts släpper `platform/mac/art_res.c` alla delar och läser in den nya regionens midsommardel. Det sker bakom sagoboksidan, eftersom regionen byts där. Juldelen och sagobilderna läses första gången en av deras bilder ritas (`art_codes` i `scene.c`), och de förra sagobilderna släpps då. En Mac håller alltså aldrig de andra parens sagobilder, och julens bara i julen.
- **SDL och mätprogrammet** har alla block inbyggda (`platform/common/art_regions.c`). Webben ritar i SVG och påverkas inte.
- **Storlek (2026-12-12), med delarna:** som mest hålls 1,71 MB (Trädgården), 2,83 MB (Skogen), 2,07 MB (Tjärnen), 0,89 MB (Myren), 0,87 MB (Berget) och 1,33 MB (Kullen), i julen med juldelen. Det mesta är midsommardelen; ett pars sagobilder i en region är 0,06–0,16 MB. Skogen är då lika stor som när partitionen bestämdes (2,8 MB).
- **Storlek (2026-12-12), innan blocken delades, med julbilderna, Stina och sagobilderna för de tre paren:** blocken var 2,27 MB (Trädgården), 3,28 MB (Skogen), 2,73 MB (Tjärnen), 1,28 MB (Myren), 1,17 MB (Berget) och 2,02 MB (Kullen); de delade bilderna 1,5 MB. `MSNT.bin` är 15,9 MB. Varje region har alla tre parens sagobilder fast bara ett par spelar; behövs minnet kan de läggas i egna block per par.
- **Storlek (2026-12-11):** blocken var 1,10 MB (Trädgården), 0,70 MB (Skogen), 0,68 MB (Tjärnen), 0,68 MB (Myren), 0,68 MB (Berget) och 0,68 MB (Kullen); de delade bilderna 0,89 MB. Programkoden med de delade bilderna är 1,2 MB, mot cirka 3,7 MB innan. I minnet behövs nu de delade bilderna och den största regionen, inte alla regioner. Nya regioner gör programmet större på disken men inte i minnet.
- **Partitionen** ber om 8 MB och nöjer sig med 7 MB (`platform/mac/msnt.r`). Den är kvar så tills spelet har prövats på en riktig Mac.
- Oprövat på riktig Mac. Om ett block inte går att läsa ritas regionens bilder inte, men spelet fortsätter.
- **Mätningen:** filen *MSNT timing*, som skrivs vid Kommando-Q, har två rader om minnet: partitionens storlek, hur mycket som var ledigt innan några bilder lästes, det minsta som var ledigt under spelet (med det största block som gick att få då och banan), hur mycket bilder som hölls som mest och hur många delar som inte gick att läsa. Ett prov på en riktig Mac eller i emulatorn visar alltså marginalen.

## 5. Ungefärlig storlek

Storleken räknas i arbetsomgångar av den sort som byggde steg 6–10, alltså några timmars gemensamt arbete var.

| Fas | Omgångar |
| --- | ---: |
| A. Spelets ram | 2–3 |
| B. Tjärnen färdig | 5–7 |
| C. Fem regioner | 3–4 per region |
| D. Finalen och extramaterialet | 4–6 |
| E. Nätverk | 4–6 |
| F. Polering och släpp | 3–5 |

Grafiken styr mest. Med beslut 1B (Bauer-stilen) beror tiden i stället på tecknaren.

## 6. Risker

- **Stilen:** byts stilen efter fas B måste en stor del av grafiken göras om. Beslut 1 bör därför tas nu.
- **Färdbanor och möten är nya sorters spel.** De första tar längst tid. Tjärnens färdbana och möte i fas B är provet.
- **Musik i takt med banan:** kräver att musiken följer kärnans steg och inte tvärtom. Annars glider korsspelet isär.
- **Prestanda på 601:** färdbanor rullar hela tiden, så låg detalj kan behöva vara standard där.
- **Nätverk på riktiga Macar** kan bara testas med riktig hårdvara eller med två Infinite Mac-fönster mot ett relä.

## Hjälp när man fastnar, att sitta, och sidan när nätspelet bryts (2026-12-12)

- **Talgoxen hjälper (core/helper.c):** om ledaren inte kommit 150 px längre på 40 sekunder, eller ingen har träffat i ett möte, flyger Mosslurvens talgoxe från hans huvud. Den sätter sig på det som stoppar dem, till exempel en lucka, en sten eller ovanför ledaren, och tipset står i textraden. Efter 80 sekunder flyger den till det som löser det, som hällen som öppnar luckan, springans fot eller stenen, och piper där. Så fort de kommer vidare flyger den tillbaka till honom. Den finns inte i färdbanor, jakter, bonusbanor, drömmen eller vid nära-fångsten. Kärnan simulerar den lika överallt, så nätspel och korsspel påverkas inte. Inställningen "Hjälp när vi fastnar: på/av" gör bara att den inte ritas, syns eller hörs på den egna datorn. Datorspelaren som går efter går till hällen som talgoxen visar.
- **De sitter:** den som stått still utan att trycka på något i 8 sekunder sätter sig, och vid en tänd lyktstolpe räcker 3 sekunder. I båten sitter båda djupt nere och ror, med två bilder, och den som duckar lutar sig fram. I gruvvagnen sitter de, och den som duckar sjunker ner. Majken sitter i skottkärran, på Bäckahästen och på pappas axlar. Mac-versionen har fått fyra nya bilder per figur: sitta, ro (två) och sitta och ducka.
- **Sidan när nätspelet bryts (PAGE_NET, "Dimman mellan dem"):** när den andra datorn är borta för gott visas en sagosida mitt i banan. När man vänder bladet fortsätter banan där den var, och datorn spelar den andra figuren. Ingenting sparas.

## Animationerna (2026-12-12)

Allt här är bara bild. Kärnan, nätspelet och korsspelet med Mac påverkas inte.

- **Webben, mjukare rörelser (`index.html`, före `pose`):**
  - En pose glider in i nästa på ungefär en tiondels sekund (`easePose`).
  - Majkens fläta, Mosslurvens svans och bjällror svänger efter kroppen på en fjäder (`swing`).
  - Ögonen tittar mot närmaste väsen, Mosslurven eller den andra figuren (`lookStep`, `lookEyes`).
  - När figurerna vänder sig ses de en stund från sidan.
  - Det blir dammoln vid landning, avstamp och språng, och stänk i vattnet (`puff`).
  - Irrbloss lämnar gnistor efter sig, grävlingen sprätter jord, trollet andas ånga och stampar upp damm, och hästens hovar dammar eller stänker.
  - Med "minska rörelse" i datorns inställningar blir allt det här stilla.
  - Bildinsamlingen (`pose(c, 0)`) tar poserna som de är, utan något av detta.
- **Lägen (`moodPose`):**
  - De jublar när de plockar en blomma, ett bär eller ett ljud.
  - De backar med händerna uppe när ett väsen kommer nära framför dem.
  - När de står still gäspar Lasse och tittar på nyckeln, medan Majken vinkar och plockar en blomma. Det händer efter 3,5 s, innan de sätter sig.
  - Mosslurven väntar, räcker ut tungan och skrattar.
- **Väsen (`creaturePose`):** samma funktion ritar webben varje bildruta och Mac-bilderna vid fasta ögonblick.
  - Vittran vaggar, och luvan och fötterna rör sig.
  - Grodan sjunker ihop före hoppet, sträcker ut sig i luften och kväker.
  - Irrblosset fladdrar.
  - Katten skuttar och svansen viftar.
  - Grävlingen lunkar och gungar när den gräver.
  - Vätten vaggar.
  - Kråkan, skatan och ugglan guppar.
- **Mötena:**
  - Bäckahästen lyfter huvudet från gräset ibland.
  - Tomten vinkar.
  - Talgoxen lägger huvudet på sned och putsar sig.
  - Lyktgubbarna fladdrar och gnistrar.
- **Mac och SDL (`scene.c`):** 22 nya bilder.
  - Lasse och Majken: jubel, rädsla och två bilder för att stå och vänta var.
  - Mosslurven: retas och skrattar.
  - Väsen: vittrans gång (3), grodan (3), irrblosset (2) samt katten, grävlingen och vätten (1 var).
  - Tomten som vinkar.
  - Vänta-bilderna väljs efter kärnans `idle`. Jublet följer ljudet för det man plockat.

## Förbättringarna för barn och familjer (2026-12-12)

- **Blommornas karta** (`platform/common/records.c`): pausmenyn visar vilka sorters blommor som ännu inte är plockade i banan och ungefär var de ligger (i början, i mitten, mot slutet). Sagosidan efter en bana säger vilka de gick förbi.
- **Kransen**: har man någon gång hittat alla sju sorterna och alla stulna ljud i en och samma bana, står en liten krans efter banans namn. Rekorden sparas för sig ("MSNR"): en egen pref-fil på Macen, `rekord.bin` med SDL och `msnt-records` i webbläsaren. De är bara rekord: reglerna läser dem aldrig.
- **Lätt läge** (inställningarna, sparas med dem): väsen rör sig i halv fart, en förlorad dalahäst kommer tillbaka efter 20 s utan knuffar, och talgoxen kommer redan efter 20 s. Aldrig över nätet (`campaign_set_easy`).
- **Medspelaren visar vägen** (`core/bot.c`): den springer inte före till en grind personen inte kommit till. Den stannar, pekar på plattan (en pil över huvudet och ett märke vid plattan) och väntar. Kommer personen inte förbi ett väsen på 4 s, går den före och tar det. Står personen på en platta som håller en grind öppen, går den igenom.
- **De gömda speldosorna** (`core/secret.c`): en i varje regions första bana, 200 px upp där inget går att klättra på. Bara Majken från Lasses axlar (eller kastad) når den. Den visar en sagosida om Mosslurven ensam med sin speldosa, sex sidor som tillsammans berättar varför han samlar ljuden.
- **Fotsteg** (`core/mood.c`): olika på gräs, sten (Berget), trä (plattformarna), mossa (Skogen, Myren) och i vatten. Inte på Macen, som bara spelar ett ljud i taget.
- **Musiken följer stämningen**: tre ljusa toner när en ny sorts blomma plockas, två låga darrande när ett väsen kommer nära framför någon.
- **Vädret under natten**: dimma tidigt som tunnas ut, klart i mitten, dagg som glittrar i gräset mot gryningen. Mjukt på webben, ett enklare mönster på Mac och SDL (inte i låg detalj).
- **Provspel med ett litet barn** (`BOT_SMALL_CHILD`): spelar som en människa men långsamt och ojämnt, stannar och tittar, hoppar ofta fel och anfaller aldrig. Det spelar med datorn och med en förälder, och rapporten listar banorna där barnet klarar sig under 60 %. Första körningen hittade två lås i medspelaren som nu är rättade (5-1 gick från 0 % till 83 %).

## Marans övergång (2026-12-12)

När Maran rider in dem i drömmen såg det ut som att banan började om. Nu blir allt mörkt. På webben galopperar hon förbi en stor måne, på Mac och SDL syns hon blek mot mörkret. Orden "Maran red in er i drömmen. Spring!" står mitt i bilden, och sedan tonar den spegelvända banan fram. När de vaknar blir det mörkt en kort stund med "Ni vaknade med ett ryck", och sedan lättar det. Mosslurven väntar nu 3,5 s i drömmen i stället för 2,5 s, så att ingen förlorar på att bilden är mörk.

## Tv med telefoner som handkontroller (2026-12-12)

Webbversionen kan visas på en stor skärm, och telefonerna blir handkontroller. Titelmenyn har "Spela på tv med telefoner", som visar en QR-kod och en kod. Telefonen får en sida med pilar, Hoppa, Anfall och Meny. Trycken går genom reläet och blir spelarens egna tangenter på skärmen, så ingenting i spelets kärna är ändrat. Med en telefon spelar datorn den andra figuren, och Tomten nämner telefonens knappar för den som spelar med telefon. Se docs/NATVERK.md, "Tv och telefoner".

Senare samma dag kom:

- en Paus/Fortsätt-knapp och snedpilarna ↙ ↘ på telefonen;
- en paus med QR-koden när en telefon försvinner, och koden i pausmenyn så att telefoner går att byta;
- ett skydd mot att Safari zoomar in sidan;
- provspelning med telefon (docs/PROVSPELNING.md, "Med telefonen som handkontroll");
- två filmer med speakerröst: om telefonerna, och om att spela vid en dator (README, "Filmerna").

Sist samma dag kom **julnatten**. Från 1 november till 6 januari, eller året om enligt inställningen Jul, är spelet Julnattens tjuv. Där finns snö, norrsken, julgranen, pepparkakshästar, lussekatter, julblommor, Jultomten med säck, Tomtenissan, lussegubbarna och ett julbord, och musiken spelas med celesta och slädbjällror. Kärnan räknar likadant, så korsspelet håller. Se docs/JUL.md.
