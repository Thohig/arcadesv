# Nätspel

Två personer spelar på varsin dator: den ena är Lasse och den andra Majken. På webben är alla tre med, och datorn spelar Stina, likadant på båda datorerna. Båda datorerna räknar hela spelet själva och skickar bara knapptryckningar till varandra (låst takt, beslut 5 i [PLAN_SPELET.md](planer/PLAN_SPELET.md)). Kärnan räknar bit för bit lika på alla datorer, så spelen blir exakt likadana.

**Webben och Macen.** Webben i roten ritar i 2,5D och spelar bara med andra på webben. Macen och SDL-versionen visas inte i dess listor, och ansluter de ändå får de veta att de ska använda den klassiska versionen. Den klassiska versionen, https://thohig.github.io/arcadesv/klassisk/, byggs från grenen `mac-1` med samma kärna som Macen och spelar med alla, också med webben i 2,5D ([UTGAVELINJE.md](planer/UTGAVELINJE.md)).

## Så spelar man

Välj **Spela** och svara i sagoboken att ni är *två, men vid varsin dator*. Raden om kompisen säger hur: den ena väljer att kompisen *fick en hemlig kod av dig* och får en kod med fyra siffror, och på webben också en länk. Den andra väljer att kompisen *hade redan gett dig en kod* och skriver koden, eller öppnar länken. Det finns också Snabbspel och listan över dem som väntar, på webben och på Macen. Den som bjuder in bestämmer i sagoboken vem den själv är (på Macen också vilka två som spelar), och jakten börjar från början. Macen spelar med den klassiska webben, inte med webben i 2,5D (se ovan).

Båda tangentuppsättningarna styr ens egen figur. Esc öppnar menyn, men spelet går vidare under tiden. Ingenting sparas, så ens egen sparade jakt finns kvar.

- **Spelare i närheten:** den som väntar med en kod på samma nät syns överst i menyn, till exempel "Spela med Lisa (webben)". Ett val går med, precis som att skriva koden. "Samma nät" betyder att reläet ser samma internetadress, alltså oftast samma router. Andra syns aldrig. På Macen står de i samma lista som Macarna som hittas över AppleTalk.
- **Med någon man inte känner:** menyn har också **Snabbspel** och **Bjud in – synas för alla**, på webben och på Macen. "Bjud in – bara med koden" fungerar som förut. Valen syns bara när reläet har listan; mot ett äldre relä ser menyn ut som förut.
  - **Bjud in – synas för alla** ger en kod som vanligt, men man syns också för alla under sitt påhittade namn: "Du syns för alla som Sömniga Myran."
  - **Väntar på en medspelare just nu** står längst ner i menyn och visar högst åtta som väntar öppet, från vilket nät som helst. Den som väntat längst står först, med namn, webben eller Mac, och hur länge personen har väntat ("väntat 3 min"). Ett val går med. Den som väntade blir värd och väljer par, som när man går med med en kod. Har någon annan hunnit före står det "Någon hann före. Välj en annan." Bara samma version av spelet syns, så två som ändå inte kan spela ihop hittar aldrig varandra.
  - **Snabbspel** parar ihop en direkt med den som har väntat längst, öppet eller i snabbspel, från ett annat nät. Väntar ingen blir man själv den som väntar och syns i listan: "Söker en medspelare … (0:42)". Efter tre minuter frågar menyn om man vill vänta vidare eller spela med datorn.
  - Man syns högst tio minuter. En flik som är dold i 30 sekunder lämnar listan, så att en glömd flik aldrig paras ihop med en främling. Privat väntan med bara koden räcker som förut i 30 minuter, också i en dold flik.
  - Det finns ingen chatt och ingen fritext. Det enda som går mellan två främlingar är knapptryck och de påhittade namnen. Planen och besluten står i [PLAN_MEDSPELARE.md](planer/PLAN_MEDSPELARE.md).
- **Namn:** ingen väljer sitt eget namn eller rummets. Reläet hittar på ett namn åt varje spelare, till exempel "Glada Ekorren", och ser till att de två i en jakt inte får samma. Ett namn som en äldre version skickar används inte. Rummet får ett påhittat namn som spelet räknar fram ur koden, till exempel 8700 → "Mossiga Stigen" (`str_room_name` i `core/strings_sv.c`). Webben, Macen och SDL ger samma namn för samma kod, och inget extra skickas över nätet. Koden visas med rummets namn, till exempel "Din kod: 8700 (Mossiga Stigen)", och när jakten börjar står det överst till exempel "Du spelar med Glada Ekorren (Mac) i Mossiga Stigen" i fem sekunder.
- **Avbrott:** bryts ens förbindelse, till exempel när wifi försvinner en stund, står det "Förbindelsen bröts. Ansluter igen …", och spelet ansluter igen av sig självt. Den andra ser "Medspelarens förbindelse bröts. Väntar …". Reläet håller spelet i en minut. Under tiden står jakten still, och sedan fortsätter den precis där den var.
- **Om spelen går isär**, vilket är ett fel i spelet, skickar spelet en kort rapport till reläet (se nedan) och visar ett meddelande om det.

Över internet går spelet genom ett relä vars adress byggs in i spelet (`MSNT_RELAY_IP`, se `CMakeLists.txt`). Adressen står inte i repot: den kommer från en hemlighet när GitHub bygger, eller från filen `relay_ip.local` som git hoppar över. Utan adress visar webben på GitHub Pages inte nätspelet alls.

## Hemma, utan internet (webben, samma wifi)

1. Starta reläet på en av datorerna i nätverket. Det behöver bara Node och inga paket:

   ```bash
   node tools/relay/relay.mjs
   ```

   Reläet skriver ut adressen, till exempel `http://192.168.1.20:8660/`. Spelet måste vara byggt i `build-web/site`.
2. Öppna den adressen i webbläsaren på båda datorerna. En av dem kan vara samma dator som reläet.
3. Bjud in och gå med som ovan. Sidan använder då reläet den kom ifrån.

## Tv och telefoner

Spelet kan visas på en stor skärm med telefoner som handkontroller. Skärmen är vilken dator som helst med webbversionen öppen, till exempel en dator som är kopplad till tv:n. Den kan också vara en tv eller spelkonsol med webbläsare.

1. Välj **Spela** och svara i sagoboken att ni är *framför tv:n, med varsin telefon*. Skärmen visar en QR-kod och en fyrsiffrig kod.
2. Rikta telefonens kamera mot QR-koden och öppna länken. Det går också att öppna `pad.html` och skriva koden.
3. Alla tre figurerna är med. Den första telefonen blir Pappa Lasse och den andra Majken. Stina spelas av datorn, eller av en handkontroll om en finns. Med bara en telefon spelar datorn också den andra figuren. Länken i koden säger vilka figurerna är (`f=lasse-majken-stina`), och telefonen visar namnet. En telefon som skriver in koden för hand vet inte vem den är och visar "Spelare 1" eller "Spelare 2".
4. Välj Spela, med Anfall-knappen på telefonen eller på skärmen.

Telefonsidan (`platform/web/pad.html`) har ← → ↓, snedpilarna ↙ och ↘, Hoppa, Anfall, Meny och Paus.

- **Snedpilarna** är ↓ och en pil på samma gång. De behövs för att krypa in under en grind, eftersom en tumme bara kan trycka en knapp i taget.
- **Paus** stoppar spelet med pausmenyn och heter sedan Fortsätt. Skärmen berättar för telefonerna när spelet står still. Därför visar knappen rätt ord även när spelet stoppades på annat sätt.
- **Sidan zoomar inte.** Safari på iPhone bryr sig inte om `user-scalable=no`, och två tummar på två knappar ser för Safari ut som en nypning. Sidan stoppar därför beröringarna och gesterna själv. Har den ändå blivit inzoomad sätts viewporten om, så att den får tillbaka sin storlek.

**Byta telefon, eller när en telefon försvinner:**

- Spelet pausar och visar QR-koden och koden, med en rad om vems telefon som försvann.
- Har den andra telefonen kvar sin figur spelar datorn den figuren när man väljer Fortsätt.
- En ny telefon som skannar koden tar den lediga platsen, och figuren blir dess igen.
- Pausmenyn visar alltid koden och vilka telefoner som är anslutna, så telefoner går att byta när som helst.
- En telefon som bara tappade kontakten ansluter själv igen med samma kod och får tillbaka sin egen plats, också när reläet inte har märkt att den gamla förbindelsen är död (till exempel när telefonen går från wifi till mobilnätet). Sidan skickar därför med ett slumpat id (`&id=`, 128 bitar) som bara telefonen och reläet känner till och som gäller så länge fliken finns. Knappar som var nere släpps, och spelet pausar inte. Öppnas samma flik en gång till tar den nya över, och den gamla säger att handkontrollen är öppen i en annan flik. En äldre `pad.html` utan id får första lediga plats, och ett äldre relä bryr sig inte om id:t.
- En telefon som det inte kommer något från på 50 sekunder räknas som borta, och skärmen får veta det. Reläet frågar varje telefon var tjugonde sekund (ett ping i WebSocket), och webbläsaren svarar själv. En sida i bakgrunden vars timers går långsamt får alltså vara kvar, men en telefon som har somnat helt får ansluta igen när den vaknar.
- Telefonen skickar bara vilken knapp som är nere, och reläet skickar det vidare till skärmen. Skärmen gör om trycken till den spelarens egna tangenter, så menyer, sagosidor och jakten fungerar som med ett tangentbord. Reläet gör det i rum av ett eget slag, `/net?pad=tv` och `/net?pad=1234`, som beskrivs i början av `tools/relay/relay.mjs`. De går genom samma väg som nätspelet, så servern behöver ingen ny inställning. Reläet på internet hämtar den nya versionen själv inom en timme.

Hemma utan internet startar man reläet som under "Hemma, utan internet". Öppna sedan spelet med datorns adress på nätverket, inte localhost, så att telefonerna hittar dit.

## SDL-skalet

```bash
MSNT_NET=192.168.1.20:8661 ./build/platform/sdl/msnt
```

Med en kod från webben skriver man till exempel `MSNT_NET=192.168.1.20:8661/4821`. SDL-skalet startar alltid en ny jakt som Lasse när det kommer först. Detta är samma TCP-väg som Mac-versionen ska använda.

## Mac OS 7.5 och senare

Välj **Spela**, svara *två, men vid varsin dator* och välj hur kompisen hittas (en kod given, en kod fått eller en Mac i närheten). Vänd blad öppnar nätskärmen, som har tre sorters rader:

- **Bjud in en medspelare** och **Gå med, kod:** som ovan, över internet. Koden skrivs med siffertangenterna. När reläet har listan står där i stället **Snabbspel**, **Bjud in – bara med koden** och **Bjud in – synas för alla**. I snabbspel räknar raden sekunderna ("Söker en medspelare … 0:42"), och en öppen inbjudan visar namnet som listan visar ("Du syns för alla som Sömniga Myran"). Macen har inte webbens fråga efter tre minuter; Tillbaka lämnar kön.
- **Vänta på en Mac i närheten:** Macen syns för de andra Macarna i samma AppleTalk-nät, under ett påhittat namn som "Glada Ekorren" som väljs varje gång programmet startar. Den som väntar blir värd, väljer par med **Välj två** och plats med **Spelare** och startar en ny jakt. Den andra får samma par.
- **Spela med …:** en rad för varje Mac som väntar, sedan de som väntar med en kod i närheten och sist de som väntar öppet för alla ("Kloka Grävlingen (webben), väntat 3 min"), högst sex rader. Listan uppdateras ungefär var tredje sekund. Hann någon före till en rad ur listan står det "Någon hann före. Välj en annan."

AppleTalk måste vara påslaget i Väljaren. Mot reläet behövs MacTCP eller Open Transport med TCP/IP; Open Transport har MacTCP:s gränssnitt inbyggt.

Under spelet öppnar Esc en kortare paus med Fortsätt, Ljud, Tangenter och Till titeln, och spelet går vidare medan menyn är öppen. Kommando-Q säger adjö till den andra innan programmet slutar.

### Hur Mac-delen är byggd

`platform/mac/macnet.c` anropar drivrutinerna direkt med `PBControl`:

- **NBP** (`.MPP`) registrerar namnet med typen `MSNT` och letar efter andra.
- **ADSP** (`.DSP`) skickar bytes mellan två Macar. Den som väntar öppnar passivt, och den andra öppnar mot adressen som NBP gav.
- **MacTCP** (`.IPP`) skickar till reläet. Varje sändning går från ett eget buffertminne och väntar inte.

Retro68 har parameterblocken för MacTCP men inte för AppleTalk. Därför har jag skrivit dem efter Inside Macintosh: Networking, och kompilatorn kontrollerar att fälten ligger på rätt avstånd.

När programmet slutar tas namnet bort ur NBP, och ADSP- och TCP-förbindelserna släpps. Annars skulle systemet skriva i minne som inte längre tillhör programmet.

**Inte prövat på en Mac.** Koden kompilerar med Retro68, och samma låsta takt är prövad mellan webben och SDL. Infinite Mac kan inte nå ett relä med TCP. Den har AppleTalk mellan fönster på samma underdomän, men det är inte bekräftat att det fungerar för PowerPC-emulatorn med System 7.5.3. Första provet bör alltså göras på riktiga Macar, eller mellan två Infinite Mac-fönster om det fungerar där.

## När medspelaren inte kommer tillbaka

Bryts förbindelsen väntar reläet en minut på att medspelaren ska ansluta igen. Kommer den inte
tillbaka, eller lämnar den jakten, fortsätter man ensam: datorn spelar den andra figuren och det
står till exempel "Medspelaren kom inte tillbaka. Datorn spelar Pappa Lasse." Bilden blir en
igen, och den jakten sparas inte, så datorns egen sparade jakt finns kvar. Går spelen isär
(olika versioner eller olika uträkning) blir det däremot menyn med ett meddelande, som förut.

Vid samma tangentbord gäller något liknande: har den ena inte tryckt på något på 20 sekunder
medan den andra spelar, tar datorn över den figuren tills dess spelare trycker på en tangent.

## Till en riktig gammal Mac

En gammal Macs webbläsare kan inte öppna https-sidor, alltså inte GitHub Pages. Reläet visar
därför en enkel sida på `http://<reläets adress>/mac` med spelet som BinHex-fil, som Netscape,
iCab eller Internet Explorer på Macen kan hämta. Den egna guiden på `…/arcadesv/mac/` visar den
adressen när bygget känner till reläet. Servern skickar vanlig http vidare till https för allt
utom `/mac`.

## Nya versioner till Macen

Mac-versionen frågar reläet efter en nyare version några sekunder efter start. Finns en, står
"Ny version finns – hämta den" i titelmenyn. Väljer man den hämtas programmet från reläet
och sparas bredvid det gamla som "Midsommarnattens tjuv (ny)". Sedan avslutar man spelet,
startar det nya och slänger det gamla. Sparade jakter och inställningar finns kvar. Heter
programmet man kör redan "(ny)", från förra gången, får det nya namnet "Midsommarnattens tjuv
(ny 2)": ett program som körs kan inte skrivas över.

- Varje bygge på GitHub får ett nummer, och sidan publicerar `mac/version.txt` med numret,
  storleken och en kontrollsumma (CRC-32) för `midsommarnattens-tjuv.bin`.
- Reläet hämtar filen därifrån var trettionde minut över https, kontrollerar den och håller
  den i minnet. Macen kan inte hämta https själv, men når reläet med vanlig TCP.
- Macen skriver programmets två delar ur MacBinary-filen och behåller det nya programmet bara
  om kontrollsumman stämmer. En avbruten hämtning tas bort.
- Reläet hämtar också filen när det startar. Ska en ny version ut på en gång startar man om
  reläet. Det kopplar bort alla som spelar just då, så man tittar först på `/health`, som
  visar hur många som är anslutna (`connections`) och vilket bygge reläet har (`mac_build`).
  Titta också på `held`: ett spel som reläet håller åt någon som tappat förbindelsen syns där
  och inte i `connections`, och det försvinner vid en omstart; reläet släpper det efter en minut.
  Att hämta ny kod till reläet (en gång i timmen, eller direkt med
  `msnt-relay-update.service`) startar det inte om när koden är densamma.
- Ett eget bygge (nummer 0) frågar aldrig.
- Reläet frågar Pages bara var trettionde minut. När ett nytt bygge ska ut på en gång, och `/health` visar `connections` 0 och `held` 0, startar man om `msnt-relay`; efter några sekunder visar `/health` det nya numret i `mac_build`. Så gjordes det med Stina (bygge 115, 2026-12-12).
- Kontrollsumman skyddar mot fel på vägen men inte mot någon som medvetet byter ut filen mellan
  reläet och Macen. Det skulle kräva en signatur.

## Varför ett relä behövs

En webbläsare kan inte ta emot anslutningar, bara ringa upp. Två webbläsare kan alltså inte hitta varandra på egen hand. Det finns två vägar runt det:

- **Ett relä** som båda ringer upp. Det är det som är byggt. På ett hemnätverk kan det köras på vilken dator som helst, och det visar också själva spelet, så ingen https behövs.
- **WebRTC**, där två webbläsare pratar direkt med varandra. Då måste de ändå byta en kod en gång, till exempel genom att kopiera den eller visa en QR-kod. En gammal Mac kan inte använda WebRTC, så det blir bara webb mot webb.

Två Macar på samma nätverk behöver inget relä alls: de hittar varandra med AppleTalk (NBP) och pratar med ADSP, se ovan.

## En bild var

Över nätet har var och en en egen bild som följer den egna figuren. Bilden dras en bit, högst 120 px, mot den andra figuren, så att man ser åt vilket håll den andra är.

Spelarna kan därför komma längre ifrån varandra än när de delar skärm. I stället för bubblan vid bildkanten finns ett mjukt gummiband (`core/actors.c`, `rubber_band`):
- Upp till 700 px ifrån varandra springer man som vanligt.
- Därifrån går det allt trögare att springa *bort* från den andra, och vid 1 200 px tar det stopp. Mot den andra är det alltid fritt.
- Ett hopp från Bäckahästen eller ett axelkast hålls inte tillbaka. Den som då hamnar mer än 1 500 px *efter* den andra flyter fram till den andra i en bubbla efter två sekunder.

Det här är spelregler, så båda datorerna måste räkna likadant. Värden sätter `campaign_set_split` vid starten, och flaggan följer med i varje bana. Bilden själv är bara något man ser och behöver inte vara lika på båda datorerna. I möten och på färdbanor delar man som förut en gemensam bild.

## Hur det fungerar

- **Ramar:** varje meddelande är en byte för längden, en byte för typen och sedan innehållet, med tal i big-endian. Samma bytes kan gå över TCP, WebSocket eller AppleTalk.
  - `HELLO`: protokollversion och ett fingeravtryck av spelkärnan, ett kort självtest. Två olika versioner av spelet vägrar spela ihop.
    Självtestet ser inte alla ändringar av kärnan. Räknar kärnan annorlunda utan att fingeravtrycket ändras höjer man därför `NET_RULES` i `platform/net/lockstep.h`. Annars hittar en gammal och en ny version varandra och stannar sedan mitt i jakten när hashen skiljer sig. Ett exempel är en händelse med ett annat `arg`, eftersom händelserna ingår i `game_hash`. `NET_RULES` 1 (2026-12-13): texterna som skickade spelarens nummer som `arg` och därför visade "(har redan)". `NET_RULES` 2 (2026-12-16): tillståndet fick en tredje plats för tre spelare ([planer/PLAN_TRE.md](planer/PLAN_TRE.md), fas 1). Fingeravtrycket ändras redan av det, men numret höjs ändå. `NET_RULES` 3 (samma dag): trion över nätet, där datorn spelar den tredje likadant på båda datorerna; en äldre version skulle ta trions start för Lasse + Majken. `NET_RULES` 4 (samma dag): datorspelarna börjar varje bana på nytt, Stinas smultron räknas och de andra rättelserna i kärnan efter den första buggjakten. `NET_RULES` 5 (2026-12-22): bubblan vid vatten, klockan hos Bergtrollet och de andra rättelserna i kärnan efter den andra buggjakten. `NET_RULES` 6 (samma dag): bubblan hämtar också den som blivit kvar vid djupt vatten när Lasse är över. `NET_RULES` 7 (samma dag): bubblan hämtar också Lasse när alla han kan bära redan är över. `NET_RULES` 8 (samma dag): skyddstiden när bubblan spricker, ingen coyote efter en knuff och de andra rättelserna i kärnan efter den tredje buggjakten. `NET_RULES` 9 (samma dag): skyddstiden när bubblan spricker skyddar bara mot träffar; man styr, lyfter stenar och plockar upp frön och lyktan som vanligt under den.
  - `START`: från värden. Det innehåller fröet, om jakten är ny eller fortsatt (med de 40 bytena framsteg; protokollversion 2), och vilken plats värden spelar. Sist kommer en byte med paret, som värden har valt under **Välj två** (`net_start.pair`, 2026-12-12). Webben skickar alltid 3, trion (`PAIR_ALL`). Saknas den, som från en äldre version, blir det Lasse + Majken. Protokollnumret är detsamma, men kärnans fingeravtryck i `HELLO` skiljer en version med Stina från en utan, så de spelar aldrig ihop.
  - `KEYS`: stegets nummer och en byte knappar.
  - `HASH`: vart 50:e steg skickar båda `game_hash`. Om de skiljer sig har spelen gått isär. Det är ett fel i spelet, och båda stannar.
  - `BYE`: man har lämnat spelet. De steg vars knappar hann komma före `BYE` spelas ändå (`net_ready` är sann så länge de räcker), och först därefter räknas den andra som borta. Annars kunde den som låg några steg efter missa slutet på sagans sista sida.
- **Fördröjning:** ens egna knappar gäller tre steg (60 ms) fram i tiden. Då hinner de över nätet utan att man märker det. Om den andra datorn ligger efter väntar man på den.
- **Reläet** parar ihop de två första i ett rum och skickar en byte till var och en: 1 till den som kom först och blir värd, 2 till den andra. Sedan skickar det bara vidare. När den ena går därifrån kopplas den andra ner. Rummet `*` ger en ny kod (byten 4 och fyra siffror), och den som går med får 0 om ingen väntar med koden. Webben får också veta om den andra spelar på en Mac, och visar då samma bild som Macen.
- **Version 3 av reläet** (protokollversion 3 i spelet, från 2026-12-12). Klienten säger `v=3` (webben) eller `v3` på första raden (Mac och SDL), och sin sort. Namnet hittar reläet på. Äldre klienter fungerar som förut. När båda har version 3:
  - Efter parningsbyten följer den andras sort (0 webben, 1 Mac, 2 SDL), namnets längd och namnet (UTF-8, högst 24 bytes).
  - `near` ger en lista över dem som väntar med en kod från samma internetadress: antal, och för var och en fyra siffror, sort, namnlängd och namn. Sedan stänger reläet.
  - Reläet läser spelets ramar och skickar bara vidare hela ramar. Direkt efter parningen får var och en en token i en egen ram (typ `0x43`). Bryts en förbindelse utan spelets `BYE` får den andra ramen `0x41`, och spelet hålls i 60 sekunder. Ett parti som båda har tappat hålls också, men högst 256 sådana partier åt gången; över det avslutas partiet när den andra förbindelsen bryts. Den som föll bort ansluter igen med sin token, får byten 3, och den andra får `0x42`. Båda ber sedan om de knapptryckningar som gick förlorade (`RESUME`, typ 6), och spelet fortsätter. Hälsningen och starten skickas också om, ifall de försvann. Webben och Macen ansluter också igen om inget har kommit på åtta sekunder och reläet inte har sagt att den andra är borta.
  - En ram av typ `0x50` (`net_report`) skickas inte vidare. Reläet skriver den till loggen och till filen som anges med `--reports`. Den innehåller tiden, steget, båda kontrollsummorna, spelets fingeravtryck, banan, om rapporten kom från värden och vilka sorter av datorer som spelade, men inga adresser och inga namn. Högst två rapporter från varje spelare i ett parti skrivs. Sammanlagt skrivs högst 60 rapporter i minuten från alla partier, och när filen har vuxit till 4 MiB skrivs rapporterna bara till loggen.
- **Öppen väntan, listan och snabbspel** (2026-12-12 på webben, 2026-12-13 på Macen; `v=3`, se början av `tools/relay/relay.mjs`). Ingen klient får något av detta utan att be om det. På TCP-raden kommer samma ord utan `=1`: `MSNT - list v3 build=…`, `MSNT * open v3 kind=mac build=…` och `MSNT - quick v3 kind=mac build=…`. Svaren är samma byte som på webben; snabbspel som nått gränsen i timmen får 0 i stället för 503.
  - `build=` är kärnans fingeravtryck i hex (`msnt_net_fingerprint`). Bara samma bygge listas för varandra och paras i snabbspel.
  - `room=*&open=1&build=…`: efter 4 och koden skickar reläet 5, längden och det påhittade namnet. Utan `build`, eller när adressen redan har två som väntar öppet, blir det en vanlig väntan utan 5.
  - `list=1&build=…` svarar 0xA1, antalet och sedan för var och en: koden, sorten, flaggor (1 betyder snabbspel), sekunder i två byte, namnets längd och namnet. Därefter stänger reläet. Ett äldre relä tar `list=1` för rummet `msnt` och svarar inget, så webben väntar 1,5 sekunder på 0xA1. Får den inget svar frågar den inte igen på fem minuter, och då visas inga nya val.
  - `quick=1&build=…` går med i rummet hos den som har väntat längst öppet, med samma bygge och från en annan adress. Finns ingen sådan blir det en öppen väntan med flaggan snabbspel. Svaret är 0 för en äldre version, när `build` saknas och när adressen redan har två som väntar öppet.
  - Gränser: högst 2 som väntar öppet per adress, högst 10 minuter öppen väntan, högst 8 i listan och högst 30 snabbspel i timmen per adress (annars 503). Listan och närheten får frågas högst 3 gånger i sekunden per adress, 6 på en gång (annars 503, och över TCP inget svar). Listan räknas om högst en gång i sekunden. Två som väntar öppet får aldrig samma namn. Namnen är 750, av 25 adjektiv och 30 djur från ängen, skogen och vattnet.
  - `/health` visar också `open` och `quick`.
- **Gränser mot missbruk** (2026-12-12). Högst 400 anslutningar och 12 per adress, där IPv6 räknas per /64 och telefonernas och skärmarnas anslutningar räknas med. Var och en får skicka 16 KB i sekunden; det gäller också ping och andra WebSocket-ramar, och telefonernas och skärmarnas anslutningar har samma takt. En kontrollram (ping, stängning) över 125 byte stänger anslutningen. Den som ännu inte har fått en medspelare får skicka högst 64 KB, som reläet håller tills parningen. Väntar mer än 256 KB på att gå ut till någon som inte läser stängs den anslutningen, och i ett parti hålls spelet som när förbindelsen bryts. Utan de två sista gick det att fylla reläets minne från ett fåtal adresser.
  Högst 10 felgissade koder i minuten per adress: en kod där ingen väntar, en telefon till en skärm som inte finns, eller väntan i ett fyrsiffrigt rum man inte fick av reläet. Sedan svarar reläet 503 (över TCP 0) på allt som gissar en kod, tills det har gått en stund. Att be om en egen kod räknas inte. Mac-filen får hämtas högst 6 gånger i timmen per adress, `/mac/midsommarnattens-tjuv.hqx` och `MSNT - update` tillsammans (annars 429, och över TCP tolv nollor).

## Prövat

- I testerna (`tests/test_net.c`) spelar två sessioner en minut över en ojämn ledning. Med 20–40 ms fördröjning hinner de alla 3 000 steg och har samma hash. Med upp till 140 ms går spelet långsammare men är fortfarande samma spel. En ändrad bit upptäcks vid nästa kontroll.
- I webbläsaren har två webbsidor spelat mot varandra genom reläet, och SDL-skalet (inbyggd kod) har spelat mot en webbsida (WebAssembly) utan att spelen gick isär.
- På GitHub Pages har två webbsidor spelat mot varandra med en kod genom reläet på internet, och en anslutning som Macens (vanlig TCP) har gått med i ett rum där.
- Version 3, lokalt (2026-12-12): ett prov av reläet över TCP (namn, listan i närheten, halva ramar, avbrott och återkomst, rapport, okänd token, gamla klienter) gick igenom. Två webbsidor i en fönsterlös Chromium och SDL-skalet mot en webbsida spelade vidare efter en stängd förbindelse, utan att spelen gick isär. I testerna tappar en session förbindelsen i två sekunder och spelar sedan vidare med samma hash.

- En flik som inte syns (2026-12-12): två webbsidor i en fönsterlös Chromium spelade över ett lokalt relä, och den ena låtsades vara dold i 15 sekunder. Spelet gick vidare, datorns Majken följde Lasse 2 000 px, och kontrollsummorna var lika när fliken kom tillbaka.
- Reläet har ett eget prov, `node tools/relay/relay_test.mjs` (70 delar, bara Node). Det startar reläet på lediga portar och provar alla vägar ovan över WebSocket och TCP, också gränserna och tidsgränserna. Tidsgränserna provas på ett andra relä där `MSNT_TIME_SCALE` gör alla tider 500 gånger kortare. Andra hem låtsas provet vara med `X-Forwarded-For` från 127.0.0.1, som reläet litar på eftersom det står bakom Caddy. Provet hittade två fel som är rättade: en webbläsare som försvann utan att säga adjö låg kvar som väntande i upp till 30 minuter, och en hårt bruten fråga om närheten fick hela reläet att krascha.
- Hitta en medspelare (2026-12-12): två flikar på olika adresser (`localhost` och 127.0.0.1) mot ett lokalt relä. Listan, Snabbspel som paras och startar jakten, "Någon hann före", den dolda fliken som lämnar listan och frågan efter tre minuter fungerade. Mot reläet från före ändringen visade webben menyn som förut.

## En flik som inte syns, och när den andra försvinner

- **En dold flik:** en webbläsare ger en dold flik inga bildrutor och saktar ner dess timers. I nätspel håller en liten Web Worker stegen igång, eftersom dess timer inte saktas ner. Medan fliken är dold spelar datorn den egna figuren (`msnt_net_bot`). Dess knapptryck skickas över nätet som vanliga tangenter, så båda datorerna spelar samma spel och medspelaren behöver inte vänta. När fliken syns igen tar spelaren över direkt, och raden överst säger "Datorn spelade din figur medan fönstret var dolt."
- **När den andra försvinner för gott:** sagosidan "Dimman mellan dem" visas mitt i banan. När man vänder bladet fortsätter man ensam med datorn som den andra figuren, och den jakten sparas inte.

## Inte byggt än

- **Provspel på riktiga Macar** av AppleTalk och MacTCP, och av version 3: listan i närheten, återanslutningen och raden överst är bara byggda för Macen.
- **Macens lista och snabbspel på en riktig Mac.** Byggt 2026-12-13 (steg 8 i [PLAN_MEDSPELARE.md](planer/PLAN_MEDSPELARE.md)) och provat mot reläet i `relay_test.mjs`, men Macens egen kod är bara byggd, inte körd.
