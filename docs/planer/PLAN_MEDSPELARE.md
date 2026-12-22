# Hitta en medspelare

Status: **beslutat; steg 1–8 byggda.** Steg 8 (Macen) är byggt men inte provat på en riktig Mac. Skrivet 2026-12-12. Samma dag valde ägaren alla förslag under [Beslut](#beslut).

Idag kan man bara spela över nätet med någon man kan ge en kod, eller med någon på samma nät ("Spelare i närheten"). Målet är att två som inte känner varandra ska kunna hitta varandra och spela, från webben, var de än sitter. Förslaget följer Killes öppna bord (`docs/oppna-bord.md` i repot kille) där spelen liknar varandra:

- privat eller öppen väntan
- en lista
- snabbspel
- slumpade namn
- gränser per IP-adress

Det skiljer sig där Midsommarnattens tjuv är annorlunda. En jakt har alltid två spelare och inga botar vid bordet. Den spelas i låst takt mellan två datorer, och reläet räknar ingenting.

## Det som finns och det som saknas

| Finns redan (reläet, version 3) | Saknas |
|---|---|
| Rum med fyra siffror, `room=*` ger en kod, `join=1` går bara med | Ett sätt att säga att väntan är öppen |
| Den som kom först blir värd (byten 1) och väljer par | En lista över väntande från alla nät |
| Slumpade namn ("Glada Ekorren"), sorten (webben, Mac, SDL) | Hur länge någon har väntat, i listan |
| "Spelare i närheten": `?near=1`, samma IP-adress, högst `NEAR_MAX` = 8 | Snabbspel: en kö som parar ihop av sig själv |
| `MAX_CONNS` 400, `MAX_PER_IP` 12, `WAIT_MAX` 30 min, `IDLE_MAX` 2 min | Gränser för öppen väntan och snabbspel |
| Kärnans fingeravtryck i `HELLO`: olika byggen vägrar spela ihop | Att reläet bara parar ihop främlingar med samma bygge |

## Något att känna till först: Caddy släpper bara igenom `/net`, `/health` och `/mac*`

Servern hämtar en ny `relay.mjs` varje timme, men inte en ny `Caddyfile`. Den skrevs en gång av `tools/relay/hetzner/cloud-init.yaml`, och där skickar Caddy bara `/net`, `/health` och `/mac*` vidare till reläet. (Sedan 2026-12-14 ligger Caddyfile i serverns eget repo, `thohig-server-hetzner`; se [gemensam-server.md](../gemensam-server.md). Reläets vägar är desamma.) Allt annat får svaret "Reläet för Midsommarnattens tjuv".

En ny HTTP-adress som `/lista`, som i Kille, kräver alltså att någon loggar in på servern och ändrar Caddy. **Förslaget lägger därför allt nytt bakom `/net`**, som "Spelare i närheten" redan gör (`/net?near=1`). Då behöver servern ingen ny inställning, och det nya kommer ut av sig självt inom en timme.

## Översikt

```
Menyn "Spela över nätet"
  ├─ Spela med Glada Ekorren (webben)          ← Spelare i närheten, som idag (?near=1)
  ├─ Snabbspel                                  → /net?quick=1&v=3&build=…
  ├─ Bjud in en medspelare: privat / öppen      → /net?room=*&v=3[&open=1&build=…]
  ├─ Gå med, kod                                → som idag
  └─ Väntar just nu (från alla nät)             ← /net?list=1&v=3, var 3:e sekund
       Tysta Ugglan (webben) · 2 min            → /net?room=8700&join=1&v=3
```

Själva jakten ändras inte. En öppen väntan är en vanlig väntan med en flagga. Snabbspel är en vanlig väntan eller en vanlig parning, och reläet väljer rummet. Efter parningen går allt som idag: byten 1 eller 2, namnet, token, ramarna och återanslutningen.

## Öppen eller privat väntan

- **Bjud in en medspelare** får ett val före koden:
  - **Bara med koden** är som idag och förvalt.
  - **Synas för alla** gör väntan öppen.
- I den öppna väntan står till exempel "Du syns för alla som Glada Ekorren. Din kod: 8700 (Mossiga Stigen)". Det betyder att reläet berättar namnet för den som väntar, se [protokollet](#protokollet).
- **Reläet** får `open=1` i adressen och markerar väntan som öppen (`p.open`). Utan `open=1` blir det precis som idag. Äldre webbklienter och Macen skickar aldrig flaggan, så deras väntan är alltid privat.
- Den som väntar öppet syns också i "Spelare i närheten" för dem på samma nät, som idag. På den egna datorn visas den inte två gånger: en rad i den publika listan med samma kod som en rad i närheten hoppas över.

## Listan "Väntar just nu"

- Den står under "Spelare i närheten" i menyn **Spela över nätet**, med en rubrikrad, och bara när reläet svarar på `list=1`.
- Varje rad visar det slumpade namnet, webben eller Mac och hur länge personen har väntat, till exempel "Tysta Ugglan (webben), väntat 2 min". Mindre än en minut blir "nyss". Rummets namn ("i Mossiga Stigen") står inte där, för raden blir för lång.
- Ett val går med i rummet, precis som "Spela med …" i närheten (`netConnect(kod, true)`). Har någon annan hunnit före svarar reläet 0, och menyn visar "Någon hann före. Välj en annan." i stället för "Ingen väntar med den koden".
- **Inga adresser, inga koder i klartext på skärmen.** Reläet skickar koden för att gå med, men menyn visar bara namnet. Bara de som väntar öppet eller i snabbspelskön finns med.
- **Högst `LIST_MAX` rader**, förslagsvis 8. De som har väntat längst står först.
- **Bara samma bygge:** reläet tar bara med dem vars `build=` är detsamma som hos den som frågar. En äldre flik som ligger kvar i en webbläsare paras alltså aldrig ihop med en nyare och slutar med "Den andra har en annan version". Saknas `build=` i frågan visar reläet ingen lista.
- **Omräknad högst en gång per sekund:** reläet bygger svaret per bygge och återanvänder det i en sekund. Sidan frågar var tredje sekund, som `netNearPoll`, och bara när menyn är öppen och fliken syns.

## Snabbspel

1. Spelaren väljer **Snabbspel**. Sidan ansluter till `/net?quick=1&v=3&build=…`.
2. Reläet letar bland dem som väntar *öppet eller i snabbspelskön*, med samma bygge och från en annan IP-adress, och tar den som har väntat längst (se fråga 3).
   - **Finns någon:** parning direkt, precis som när man går med med en kod. Den som väntade är värd (byten 1) och väljer par, som idag.
   - **Finns ingen:** reläet ger en kod som vid `room=*` (byten 4 och fyra siffror) och ställer spelaren sist i snabbspelskön. Hen syns också i listan "Väntar just nu".
3. Skärmen visar "Söker en medspelare … (0:42)", namnet man syns som och koden, så att man ändå kan ge den till någon. Esc eller **Avbryt** lämnar kön.
4. **Efter en stund utan träff**, förslagsvis 3 minuter, frågar menyn "Ingen kom. Vänta vidare, eller spela med datorn?". Reläet släpper den som står i kön efter `QUICK_MAX`, förslagsvis 10 minuter.

Snabbspel ändrar inte paret, figuren eller något i själva jakten. Den som väntar längst väljer, som idag.

## Namn

- Reläet hittar redan på ett namn åt varje spelare (`madeUp`, 144 kombinationer) och ser till att de två i en jakt inte får samma.
- Nytt: namnet bestäms **när väntan börjar** för den som väntar öppet eller i kön. Det står i listan, och den som väntar får veta det.
- Ingen kan skriva något till någon annan, varken namn eller text. Det enda som går mellan två främlingar är knapptryck.
- Förslag: utöka orden så att det blir några hundra kombinationer, som i Kille (25 adjektiv och 30 djur ger 750). Då ser två i listan sällan likadana ut. Orden ska passa spelets värld: Gläntan, Tjärnen, Myren, Humlan …

## Protokollet

Allt nytt syns bara för en klient som ber om det. En klient som inte känner till det märker ingen skillnad.

**Nya ord i adressen till `/net`** (webben):

| Ord | Betyder |
|---|---|
| `open=1` | Tillsammans med `room=*`: väntan syns i listan. |
| `quick=1` | Snabbspel. Ignorerar `room` och `join`. |
| `build=12ab34cd` | Kärnans fingeravtryck i hex (`net_fingerprint()`). Krävs för `open`, `quick` och `list`. |
| `list=1` | Svarar med listan och stänger, som `near=1`. |

`build` behövs eftersom reläet inte läser spelets `HELLO`: reläet skickar `HELLO` vidare först efter parningen. Webben får en ny funktion `msnt_net_fingerprint()` i `web_api.c`, som anropar `net_fingerprint()`. Kärnan ändras inte.

**Före parningen**, för den som väntar öppet eller i kön och har sagt `v=3` och `open=1` eller `quick=1`: efter byten 4 och koden skickar reläet byten 5, längden och det egna namnet. Gamla klienter skickar aldrig `open` eller `quick`, så de får aldrig byten 5. Webbens tolkning av huvudet (`netOpen`) får ett nytt fall för 5.

**Listan** (`list=1`) skickas i samma binära stil som `near`, så att Macen kan få samma svar över TCP senare:

```
1 byte   0xA1 (kännetecken; ett äldre relä svarar inte så, se nedan)
1 byte   antal rader
för varje rad:
  4 byte  koden (ASCII)
  1 byte  sort (0 webben, 1 Mac, 2 SDL)
  1 byte  flaggor (1 = snabbspel)
  2 byte  sekunder sedan väntan började (big-endian, högst 65535)
  1 byte  namnets längd, och namnet (UTF-8, högst 24 byte)
```

Kännetecknet behövs eftersom ett **äldre relä** inte känner till `list=1`. Det tolkar frågan som en vanlig anslutning till rummet `msnt` och väntar där. Det får aldrig hända, se [Bakåtkompatibilitet](#bakåtkompatibilitet).

**`/health`** får `open` och `quick`, alltså hur många som väntar öppet och i snabbspelskön.

## Ändringar i koden

| Var | Ändring |
|---|---|
| `tools/relay/relay.mjs` | `p.open`, `p.quick`, `p.build`. `arrive()` får `open` och `quick`. Ny `quickPlay(p)`, ny `listing(build)` med en sekunds cache, svaret på `list=1` och nya gränser (nedan). Dokumentationen överst i filen. |
| `tools/relay/relay_test.mjs` (ny) | Ett prov med Node och inga paket. Det startar reläet på lediga portar och provar det gamla och det nya över WebSocket och TCP, se [Prova](#prova-lokalt). |
| `platform/web/web_api.c` | `msnt_net_fingerprint()`. |
| `platform/web/index.html` | Menyn: valet privat/öppen, Snabbspel, listan, väntvyn med tid och namn, byten 5, "Någon hann före". `netListPoll()` bredvid `netNearPoll()`. |
| `core/strings.h`, `core/strings_sv.c` | Nya texter, **sist** bland nätspelets texter, så att ordningen i `NET_STR` i `index.html` håller. Testet `tests/test_strings.c` täcker dem. Mac och SDL använder dem inte än. |
| `docs/NATVERK.md`, README | Så spelar man, protokollet, gränserna. |

Macen (`platform/mac/macnet.c`) och SDL-skalet ändras inte.

## Gränser och missbruk

Dagens gränser står kvar: `MAX_CONNS` 400 och `MAX_PER_IP` 12 anslutningar, och `WAIT_MAX` 30 minuter för privat väntan.

| Gräns | Förslag | Varför |
|---|---|---|
| Öppen väntan eller kö per IP-adress | 2 samtidigt (`OPEN_PER_IP`) | Som Killes öppna bord. En familj kan ha två flikar öppna, men ingen kan fylla listan. |
| Snabbspel per IP-adress | 30 i timmen (`QUICK_PER_HOUR`) | Som Kille. Varje försök räknas. |
| Rader i listan | 8 (`LIST_MAX`) | Som `NEAR_MAX`. Menyn har inte plats för fler. |
| Öppen väntan och kö | 10 minuter (`OPEN_WAIT_MAX`) | Kortare än privat väntan, så att listan inte fylls av glömda flikar. |
| `list=1` och `near=1` per IP-adress | 3 i sekunden, högst 6 på en gång, annars 503 | Idag räknas `near` inte alls, eftersom den inte går genom `player()`. Svaret är billigt, men anslutningarna kostar. |
| Dold flik | Sidan lämnar listan och kön när fliken har varit dold i 30 sekunder | En glömd flik ska inte paras ihop med en främling, som då spelar mot datorn i den dolda fliken. Se fråga 5. |

Det finns ingen chatt och ingen fritext. En främling kan bara trycka på knappar i samma jakt. Lämnar hen, eller kommer inte tillbaka, spelar datorn den andra figuren som idag.

## Bakåtkompatibilitet

Det finns fyra kombinationer, och alla måste fungera i timmen innan servern har hämtat det nya reläet. Ett relä hemma som någon startat från en äldre utcheckning räknas också.

| Klient | Relä | Vad som händer |
|---|---|---|
| Mac (TCP, version 3), SDL | nytt | Oförändrat. TCP-raden får inga nya ord, och Macen syns aldrig i listan. Den väntar alltid privat. |
| Äldre webbsida (`v=3`, `v=2`, ingen `v`) | nytt | Oförändrat. Utan `open` eller `quick` går anslutningen samma väg genom `arrive()` som idag. En äldre sida kan gå med i ett öppet rum med koden. Då paras den som vanligt, och fingeravtrycket i `HELLO` stoppar jakten om byggena skiljer sig. |
| Ny webbsida | gammalt | Sidan frågar `list=1` först. Ett gammalt relä svarar inte med 0xA1 utan väntar i rummet `msnt`. Sidan stänger efter en sekund utan svar, eller direkt vid ett annat svar, och döljer listan och Snabbspel och visar bara "Bjud in" (då utan valet öppen) och "Gå med". `open=1` skickas bara när reläet har svarat med 0xA1. |
| Ny webbsida | nytt | Allt nytt. |

**Viktigt för den tredje raden:** `quick=1` till ett gammalt relä blir rummet `msnt`. Där kan reläet para ihop sidan med vem som helst som har hamnat där, och kanske är det ett gammalt `list=1`-försök. Därför skickar sidan aldrig `quick=1` innan `list=1` har gett 0xA1 från samma relä i samma session.

Provet i `relay_test.mjs` kör de gamla anslutningarna (Mac-raden `MSNT 1234 join v3 kind=mac`, `v=2`, ingen `v`, `near`, token) mot det nya reläet och kontrollerar att varje byte blir densamma som förut.

## Prova lokalt

**Reläet ensamt** (inga webbläsare):

```bash
node tools/relay/relay_test.mjs
```

Provet startar `relay.mjs` på lediga portar och kör:

- de gamla vägarna (se ovan)
- öppen väntan, listan och samma bygge
- snabbspel: två som trycker paras, en tredje hamnar i kön
- gränserna (en tredje öppen väntan från samma adress, `list=1` för ofta)
- tidsgränserna, med kortare tider genom en miljövariabel som bara provet använder

**Olika nät på en dator.** Reläet litar på `X-Forwarded-For` när anslutningen kommer från 127.0.0.1 (`clientIp`, för Caddy). Provet utnyttjar det för att låtsas vara två olika hem, så att listan och "närheten" går att skilja åt.

**Två webbsidor:**

1. Bygg webben (`build-web/site`) och starta reläet:

   ```bash
   node tools/relay/relay.mjs
   ```

2. Öppna `http://localhost:8660/` i två fönster, gärna ett vanligt och ett privat, så att de inte delar `localStorage`.
3. Fönster 1: **Bjud in, synas för alla**. Fönster 2: raden står både under "Spelare i närheten" och under "Väntar just nu", eftersom båda fönstren har samma adress. Välj den i listan. Jakten börjar, och fönster 1 är värd.
4. Båda: **Snabbspel**. Det första får "Söker …", det andra paras direkt.
5. Ett fönster med sidan från förra bygget, till exempel från en kopia av `build-web/site` med `node tools/relay/relay.mjs /sökväg/till/kopian --port 8670`, ska aldrig synas i det nyas lista. Ett relä från förra versionen ska få det nya att dölja listan.

Samma sak kan köras i en fönsterlös Chromium, som provet med den dolda fliken gjordes (NATVERK.md, Prövat).

## Beslut

Tagna av ägaren 2026-12-12; alla enligt förslaget.

| # | Fråga | Beslut |
|---|---|---|
| 1 | Vad är förvalt när man bjuder in: privat eller öppen? | **Privat**, som idag. Spelet är för familjer och barn, och den som syns för alla ska ha valt det. |
| 2 | Var står valet privat/öppen: i menyn varje gång, eller som en inställning? | **I menyn**, som två rader under Bjud in: "Bjud in (bara med koden)" och "Bjud in (synas för alla)". Det kräver ingen ny skärm. |
| 3 | Ska snabbspel också para ihop med dem som väntar öppet, eller bara med andra i snabbspelskön? | **Med båda.** Med få spelare blir två köer två tomma köer. Den som väntar öppet har redan sagt ja till en främling. |
| 4 | Får två från samma IP-adress paras ihop i snabbspel? | **Nej**, inte genom snabbspel. De ser varandra redan i "Spelare i närheten", och annars paras två flikar i samma webbläsare ihop med varandra. |
| 5 | Vad händer med en öppen väntan i en dold flik? | **Den lämnar listan och kön efter 30 sekunder**, och menyn säger det när fliken syns igen. Privat väntan påverkas inte, som idag. |
| 6 | Hur länge får man vänta öppet eller i kön? | **10 minuter** i reläet. Efter 3 minuter i snabbspel frågar menyn om man vill spela med datorn i stället. |
| 7 | Ska Macen kunna synas i listan och använda snabbspel? | **Senare**, som ett eget steg. Det är bara nya ord på TCP-raden (`open`, `quick`, `build=`, `list`), så protokollet är förberett. Men Mac-delen är inte provad på en riktig Mac än. |
| 8 | Fler slumpade namn? | **Ja**, till några hundra kombinationer med ord ur spelets värld. Gäller alla, också nätspel med kod. |
| 9 | Ska listan visa en Mac-spelare som väntar privat, men utan kod? | **Nej.** Privat betyder bara koden. |

## Steg i den ordning de byggs

Varje steg går att prova för sig. Inget steg ändrar något för Macen eller för de webbsidor som redan finns ute.

1. **Provet för det som finns.** `tools/relay/relay_test.mjs`, som kör dagens vägar mot reläet: koder, `join`, `v=2`, version 3 med namn, `near`, token och återkomst, TCP-raden och rapporten. Det måste gå igenom före och efter varje steg nedan. Inget nytt i reläet än.
   *Byggt 2026-12-12.* 24 prov med `node:test`, utan paket, över WebSocket och TCP. Provet startar ett eget relä på lediga portar, med `--no-site` och `--mac-url none`. Det täcker också den gamla versionen 1 utan `v`, telefonerna (`?pad=`), gränsen på 12 anslutningar per adress, `MSNT - version` och `/health`. Andra adresser fås med `X-Forwarded-For` från 127.0.0.1. *Rättat i reläet:* Nodes HTTP-server lämnade en WebSocket halvöppen när webbläsaren försvann utan en stängningsram, till exempel när en flik kraschade eller Caddy släppte förbindelsen. Den som väntade med en kod låg då kvar i upp till 30 minuter och syntes i "Spelare i närheten". Nu stänger reläet anslutningen direkt (`sock.on('end', …)`, också för telefonerna), och ett eget prov visar det. Tidsgränserna (`WAIT_MAX`, `HOLD_MAX`, `IDLE_MAX`) provas inte än. De får en miljövariabel för provet i steg 2.
2. **Reläet: `build`, öppen väntan och listan.** `open=1`, `build=`, byten 5 med det egna namnet, `list=1` med 0xA1, cachen, `OPEN_PER_IP`, `OPEN_WAIT_MAX` och gränsen för `list`/`near`. `/health` får `open`. Utökade prov.
   *Byggt 2026-12-12.* 35 prov (11 nya), också för tidsgränserna. De provas på ett andra relä där `MSNT_TIME_SCALE=0.002` gör alla tider 500 gånger kortare. Avvikelser och detaljer:
   - Gränsen för `list` och `near` blev 3 i sekunden, högst 6 på en gång, i stället för 2 i sekunden. En familj med två webbflikar och en Mac frågar annars för ofta: varje flik frågar efter både närheten och listan var tredje sekund, och Macen efter närheten var tredje sekund. Över TCP stänger reläet utan svar när gränsen nås.
   - En tredje öppen väntan från samma adress, eller en öppen väntan utan `build`, blir en vanlig väntan med bara koden. Den får ingen byte 5, så sidan vet att den inte syns.
   - `build` jämförs som ett tal i hex, så `00AB12` och `ab12` är samma bygge.
   - `/health` har `open`.
   - *Rättat i reläet:* en anslutning som reläet svarar på direkt (`near`, `list` eller 403) hade ingen felhanterare. Bröts den hårt mitt i svaret kraschade hela reläet. Systemd startar om det efter 2 sekunder, men alla jakter som pågick tog slut. Felet fanns redan i det som var ute. Nu hanteras fel först i `upgrade`, och ett prov skickar 20 sådana avbrott.
3. **Reläet: snabbspel.** `quick=1`, kön, `QUICK_PER_HOUR`, parning med den som väntat längst (öppen eller kö, enligt fråga 3 och 4). `/health` får `quick`. Prov där två paras, en tredje väntar och samma IP-adress inte paras.
   *Byggt 2026-12-12.* 41 prov (6 nya). Detaljer:
   - Den som paras med snabbspel går in i rummet som med `join=1`. Den som väntade blir värd och får byten 1, precis som när någon går med med en kod.
   - Den som inte paras väntar öppet med flaggan 1 i listan och får koden och sitt namn (4 och 5) som vid en öppen inbjudan. Den räknas mot de 2 öppna per adress och släpps efter 10 minuter.
   - Reläet svarar 0 för en äldre version, när `build` saknas och när adressen redan har 2 öppna. Efter 30 försök i timmen svarar det 503 före anslutningen. Varje försök räknas, också de som får 0.
   - Bara webben kan använda snabbspel. Macens TCP-rad har inget `quick`.
4. **Fler namn** (fråga 8). Liten ändring i reläet, med ett prov på att två i samma jakt aldrig heter likadant.
   *Byggt 2026-12-12.* 25 adjektiv och 30 väsen från ängen, skogen och vattnet: 750 namn i stället för 144, som i Kille. Alla namn är högst 20 tecken och 24 byte, och de använder bara bokstäver som spelets typsnitt har (`tools/bilder/build_font.py`), så Macen och SDL kan visa dem. Inga av spelets egna figurer eller väsen är med (Näcken, Tomten, kråkorna, talgoxen …). Den som väntar öppet eller i snabbspelskön får dessutom aldrig samma namn som någon annan som väntar öppet. 43 prov (2 nya). Det ena läser orden ur `relay.mjs` och kontrollerar alla 750 namn. Det andra låter 40 vänta öppet och kräver 40 olika namn. Utan spärren misslyckades det två gånger av tre.
5. **Webben: fingeravtrycket och listan.** `msnt_net_fingerprint()`, `netListPoll()` och raderna "Väntar just nu" med väntetid. Att gå med från listan, och "Någon hann före". Funktionskontrollen mot ett gammalt relä. Inga nya val än, så det går att prova mot en öppen väntan som skapas av provskriptet.
   *Byggt 2026-12-12.* Detaljer:
   - `msnt_net_fingerprint()` i `web_api.c` ger bygget, som sidan skickar i hex.
   - `netListPoll()` frågar var tredje sekund, men bara när menyn Spela över nätet är öppen och fliken syns. Den frågar också direkt när menyn öppnas.
   - Raderna står efter Gå med, under rubriken "Väntar på en medspelare just nu:", som "Kloka Grävlingen (webben), väntat nyss" eller "…, väntat 3 min". En rad som också står under Spelare i närheten (samma kod) visas bara där.
   - Ett val går med med koden. Svarar reläet 0 visar menyn "Någon hann före. Välj en annan."
   - Svarar reläet något annat än 0xA1, eller inget på 1,5 sekunder, är det ett äldre relä. Då frågar sidan inte efter listan igen på fem minuter, och menyn är som förut.
   - De nya texterna ligger sist i `core/strings.h` (`STR_NET_LIST` …), så att inga andra texters nummer flyttas. Självtestet är oförändrat (75cc2797).
   - `.claude/launch.json` har fått reläet (`relay`, port 8660), för provet i webbläsaren.
   - Provat i webbläsaren mot ett lokalt relä, med väntande från andra adresser som ett skript skapade med `X-Forwarded-For`:
     - Listan visade dem.
     - Ett val gick med, och den som väntade blev värd.
     - En rad som någon annan just hade tagit gav "Någon hann före", och raden försvann vid nästa fråga.
     - En väntan från samma adress stod bara under Spelare i närheten.
     - Mot reläet från före steg 2 låg frågan i rummet "msnt" i högst 1,5 sekunder, och sidan frågade inte igen.
     - Inga fel i konsolen.
   - *Att veta när man provar:* `localhost` blir ofta `::1` i webbläsaren men 127.0.0.1 i ett skript, och då ser reläet två olika adresser. Öppna `http://127.0.0.1:8660/` när närheten ska provas.
6. **Webben: öppen väntan och snabbspel.** Valen i menyn, väntvyn med namnet och tiden, byten 5, den dolda fliken (fråga 5) och frågan efter 3 minuter (fråga 6). Nya texter i `strings_sv.c`. Provas med två webbsidor enligt [Prova lokalt](#prova-lokalt), också mot ett relä och en sida från förra bygget.
   *Byggt 2026-12-12.* Detaljer:
   - Menyn Spela över nätet har Snabbspel, "Bjud in – bara med koden" och "Bjud in – synas för alla", men bara när reläet har svarat på listan med 0xA1. Med ett äldre relä står där "Bjud in en medspelare" som förut.
   - Väntvyn visar "Du syns för alla som Sömniga Myran." (byten 5) tillsammans med koden och länken. I snabbspel står också "Söker en medspelare … (0:42)", och tiden räknas varje sekund.
   - Efter 3 minuter i snabbspel frågar menyn "Ingen har kommit än. Vänta vidare, eller spela med datorn?". Spela med datorn lämnar kön och börjar en vanlig jakt, som Spela i titelmenyn. Vänta vidare frågar inte igen.
   - En flik som är dold i 30 sekunder medan den väntar öppet eller i kön lämnar reläet. När den syns igen står det "Du är inte längre med i listan, eftersom fönstret var dolt." Privat väntan berörs inte.
   - Svarar reläet 0 på snabbspel, eller 503 efter 30 försök i timmen, står det "Snabbspel går inte just nu. Försök igen om en stund."
   - Tio nya texter sist i `core/strings.h`. Självtestet är oförändrat (75cc2797).
   - Provat i webbläsaren med två flikar mot ett lokalt relä. Den ena fliken öppnades på `localhost` (`::1`) och den andra på 127.0.0.1, så reläet såg två adresser.
     - Den första fick "Söker …" och sitt namn, och den andra såg den i listan.
     - Den andra tryckte Snabbspel och parades direkt. Jakten började, med "Du spelar med Blyga Bävern (webben)".
     - En öppen inbjudan i en dold flik försvann ur reläet efter 30 sekunder och visade meddelandet. Panelens bakgrundsflikar räknas som synliga, så det dolda läget sattes med `document.hidden` och `visibilitychange`.
     - Frågan kom efter 3:06, och Spela med datorn började jakten och tömde kön.
     - Inga fel i konsolen.
7. **Dokumentation och utläggning.** NATVERK.md (Så spelar man, Hur det fungerar, gränserna), README, och överst i `relay.mjs`. Ordningen vid utläggning:
   1. Reläet först: pusha steg 2–4 och vänta tills `/health` visar `open` och `quick`, eller starta om `msnt-relay` när `connections` och `held` är 0.
   2. Sedan webben (steg 5–6).

   Kommer webben ut först fungerar den ändå, eftersom den känner av ett gammalt relä. Men listan syns inte förrän reläet har bytts.
   *Byggt 2026-12-12.* Detaljer:
   - NATVERK.md har nu "Med någon man inte känner" under Så spelar man, med protokollet och gränserna under Hur det fungerar. Där står också vad som är provat och att Macen inte är byggd än.
   - README nämner Snabbspel och listan.
   - Sidan "En eller två, och nätspel" under Så spelar man, i spelet, sa att webben behövde ett relä hemma och att Macen skulle få en adress inskriven. Båda delarna var gamla. Sidan säger nu: bjud in och ge koden, Gå med, och Snabbspel på webben.
   - Utlagt i den här ordningen: reläet i steg 1–4 och webben i steg 5–6, varje steg pushat för sig. Om servern har bytt till det nya reläet är inte kontrollerat. Syns inga nya val på webben har servern ännu inte hämtat det.
8. **Macen** (fråga 7). De nya orden på TCP-raden, listan i Mac-menyn och provspel på en riktig Mac tillsammans med det som redan väntar (NATVERK.md, Inte byggt än).
   *Byggt 2026-12-13, inte provat på en riktig Mac.* Detaljer:
   - Reläet: TCP-raden tar `list`, `open`, `quick` och `build=`, med samma svar som webben. Snabbspel över gränsen i timmen får 0 och stängs (webben får 503). 52 prov (2 nya): Macen läser listan, väntar öppet som Mac och syns i webbens lista med sorten 1, webben går med från listan, och Macens snabbspel paras med en som väntar öppet eller väntar själv.
   - Macen (`platform/mac/main.c`, `macnet.c`): på nätskärmen frågar Macen i tur och ordning efter närheten och listan, var tredje sekund. Svarar reläet inte med 0xA1 direkt, eller inte alls på 1,5 sekunder, är det ett äldre relä, och Macen frågar inte efter listan igen på fem minuter. `open` och `quick` skickas bara när reläet har svarat med listan.
   - Menyn (`platform/common/menu.c`), som SDL-skalet också använder: `net_list_ok` ger Snabbspel och de två sätten att bjuda in, `net_seen` namnet och `net_seeking` sekunderna. Upp till sex rader Spela med … (`MENU_NET_PEERS`). SDL-skalet sätter aldrig `net_list_ok` och är oförändrat.
   - Inte med på Macen: frågan efter tre minuter i snabbspel och regeln för dolda fönster. Tillbaka lämnar kön.
   - Mac-versionen byggs utan varningar med Retro68. Menytestet täcker de nya raderna.
