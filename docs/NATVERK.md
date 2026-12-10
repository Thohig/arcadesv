# Nätspel

Två personer spelar på varsin dator: den ena är Lasse och den andra Majken. Båda datorerna räknar hela spelet själva och skickar bara knapptryckningar till varandra (låst takt, beslut 5 i [PLAN_SPELET.md](PLAN_SPELET.md)). Kärnan räknar bit för bit lika på alla datorer, så spelen blir exakt likadana.

## Så spelar man (webben, samma wifi)

1. Starta reläet på en av datorerna i nätverket. Det behöver bara Node och inga paket:

   ```bash
   node tools/relay/relay.mjs
   ```

   Reläet skriver ut adressen, till exempel `http://192.168.1.20:8660/`. Spelet måste vara byggt i `build-web/site`.
2. Öppna den adressen i webbläsaren på båda datorerna. En av dem kan vara samma dator som reläet.
3. Välj **Spela över nätet** i titelmenyn på båda. Den som kommer först väljer bana och figur. Om banväljaren står på 1-1 blir det en ny jakt från början, annars en jakt från den banan. Figuren ställs in med **Spelare**: väljer man Majken får den andra Lasse, annars tvärtom.

Båda tangentuppsättningarna styr ens egen figur. Esc öppnar menyn, men spelet går vidare under tiden. Ingenting sparas, så ens egen sparade jakt finns kvar.

Flera par kan spela samtidigt genom samma relä om de lägger till ett eget rum i adressen, till exempel `http://192.168.1.20:8660/?room=granne`.

## SDL-skalet

```bash
MSNT_NET=192.168.1.20:8661 ./build/platform/sdl/msnt
```

Med ett rum skriver man till exempel `MSNT_NET=192.168.1.20:8661/granne`. SDL-skalet startar alltid en ny jakt som Lasse när det kommer först. Detta är samma TCP-väg som Mac-versionen ska använda.

## Varför ett relä behövs

En webbläsare kan inte ta emot anslutningar, bara ringa upp. Två webbläsare kan alltså inte hitta varandra på egen hand. Det finns två vägar runt det:

- **Ett relä** som båda ringer upp. Det är det som är byggt. På ett hemnätverk kan det köras på vilken dator som helst, och det visar också själva spelet, så ingen https behövs.
- **WebRTC**, där två webbläsare pratar direkt med varandra. Då måste de ändå byta en kod en gång, till exempel genom att kopiera den eller visa en QR-kod. En gammal Mac kan inte använda WebRTC, så det blir bara webb mot webb.

Två Macar på samma nätverk behöver inget relä alls: de hittar varandra med AppleTalk (NBP) och pratar med ADSP. Det är inte byggt än.

## Hur det fungerar

- **Ramar:** varje meddelande är en byte för längden, en byte för typen och sedan innehållet, med tal i big-endian. Samma bytes kan gå över TCP, WebSocket eller AppleTalk.
  - `HELLO`: protokollversion och ett fingeravtryck av spelkärnan, ett kort självtest. Två olika versioner av spelet vägrar spela ihop.
  - `START`: från värden. Det innehåller fröet, om jakten är ny eller fortsatt (med de 32 bytena framsteg), och vilken figur värden spelar.
  - `KEYS`: stegets nummer och en byte knappar.
  - `HASH`: vart 50:e steg skickar båda `game_hash`. Om de skiljer sig har spelen gått isär. Det är ett fel i spelet, och båda stannar.
  - `BYE`: man har lämnat spelet.
- **Fördröjning:** ens egna knappar gäller tre steg (60 ms) fram i tiden. Då hinner de över nätet utan att man märker det. Om den andra datorn ligger efter väntar man på den.
- **Reläet** parar ihop de två första i ett rum och skickar en byte till var och en: 1 till den som kom först och blir värd, 2 till den andra. Sedan skickar det bara vidare. När den ena går därifrån kopplas den andra ner.

## Prövat

- I testerna (`tests/test_net.c`) spelar två sessioner en minut över en ojämn ledning. Med 20–40 ms fördröjning hinner de alla 3 000 steg och har samma hash. Med upp till 140 ms går spelet långsammare men är fortfarande samma spel. En ändrad bit upptäcks vid nästa kontroll.
- I webbläsaren har två webbsidor spelat mot varandra genom reläet, och SDL-skalet (inbyggd kod) har spelat mot en webbsida (WebAssembly) utan att spelen gick isär.

## Inte byggt än

- **Mac OS 7:** MacTCP eller Open Transport mot reläets TCP-port, och AppleTalk mellan två Macar.
- **En egen kamera per spelare.** Nu följer båda skärmarna samma kamera.
- **En sagoboksida** när förbindelsen bryts. Nu visas ett meddelande i menyn.
- **Relä i molnet** med https, för spel mellan olika nätverk.
