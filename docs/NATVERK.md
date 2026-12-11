# Nätspel

Två personer spelar på varsin dator: den ena är Lasse och den andra Majken. Båda datorerna räknar hela spelet själva och skickar bara knapptryckningar till varandra (låst takt, beslut 5 i [PLAN_SPELET.md](PLAN_SPELET.md)). Kärnan räknar bit för bit lika på alla datorer, så spelen blir exakt likadana.

## Så spelar man

Välj **Spela över nätet** i titelmenyn. Den ena väljer **Bjud in en medspelare** och får en kod med fyra siffror, och på webben också en länk. Den andra väljer **Gå med** och skriver koden, eller öppnar länken. Den som bjuder in väljer figur, och jakten börjar från början. Figuren ställs in med **Spelare** under **Inställningar**: väljer man Majken får den andra Lasse, annars tvärtom. Webben och Macen kan spela med varandra.

Båda tangentuppsättningarna styr ens egen figur. Esc öppnar menyn, men spelet går vidare under tiden. Ingenting sparas, så ens egen sparade jakt finns kvar.

Över internet går spelet genom ett relä vars adress byggs in i spelet (`MSNT_RELAY_IP`, se `CMakeLists.txt`). Adressen står inte i repot: den kommer från en hemlighet när GitHub bygger, eller från filen `relay_ip.local` som git hoppar över. Utan adress visar webben på GitHub Pages inte nätspelet alls.

## Hemma, utan internet (webben, samma wifi)

1. Starta reläet på en av datorerna i nätverket. Det behöver bara Node och inga paket:

   ```bash
   node tools/relay/relay.mjs
   ```

   Reläet skriver ut adressen, till exempel `http://192.168.1.20:8660/`. Spelet måste vara byggt i `build-web/site`.
2. Öppna den adressen i webbläsaren på båda datorerna. En av dem kan vara samma dator som reläet.
3. Bjud in och gå med som ovan. Sidan använder då reläet den kom ifrån.

## SDL-skalet

```bash
MSNT_NET=192.168.1.20:8661 ./build/platform/sdl/msnt
```

Med en kod från webben skriver man till exempel `MSNT_NET=192.168.1.20:8661/4821`. SDL-skalet startar alltid en ny jakt som Lasse när det kommer först. Detta är samma TCP-väg som Mac-versionen ska använda.

## Mac OS 7.5 och senare

Välj **Spela över nätet** i titelmenyn. Skärmen har tre sorters rader:

- **Bjud in en medspelare** och **Gå med, kod:** som ovan, över internet. Koden skrivs med siffertangenterna.
- **Vänta på en Mac i närheten:** Macen syns för de andra Macarna i samma AppleTalk-nät, under ägarnamnet från Delning. Den som väntar blir värd, väljer figur med **Spelare** och startar en ny jakt.
- **Spela med …:** en rad för varje Mac som väntar, högst fyra. Listan uppdateras ungefär varannan sekund.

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
  - `START`: från värden. Det innehåller fröet, om jakten är ny eller fortsatt (med de 40 bytena framsteg; protokollversion 2), och vilken figur värden spelar.
  - `KEYS`: stegets nummer och en byte knappar.
  - `HASH`: vart 50:e steg skickar båda `game_hash`. Om de skiljer sig har spelen gått isär. Det är ett fel i spelet, och båda stannar.
  - `BYE`: man har lämnat spelet.
- **Fördröjning:** ens egna knappar gäller tre steg (60 ms) fram i tiden. Då hinner de över nätet utan att man märker det. Om den andra datorn ligger efter väntar man på den.
- **Reläet** parar ihop de två första i ett rum och skickar en byte till var och en: 1 till den som kom först och blir värd, 2 till den andra. Sedan skickar det bara vidare. När den ena går därifrån kopplas den andra ner. Rummet `*` ger en ny kod (byten 4 och fyra siffror), och den som går med får 0 om ingen väntar med koden. Webben får också veta om den andra spelar på en Mac, och visar då samma bild som Macen.

## Prövat

- I testerna (`tests/test_net.c`) spelar två sessioner en minut över en ojämn ledning. Med 20–40 ms fördröjning hinner de alla 3 000 steg och har samma hash. Med upp till 140 ms går spelet långsammare men är fortfarande samma spel. En ändrad bit upptäcks vid nästa kontroll.
- I webbläsaren har två webbsidor spelat mot varandra genom reläet, och SDL-skalet (inbyggd kod) har spelat mot en webbsida (WebAssembly) utan att spelen gick isär.
- På GitHub Pages har två webbsidor spelat mot varandra med en kod genom reläet på internet, och en anslutning som Macens (vanlig TCP) har gått med i ett rum där.

## Inte byggt än

- **Provspel på riktiga Macar** av AppleTalk och MacTCP.
- **En sagoboksida** när förbindelsen bryts. Nu visas ett meddelande i menyn.
