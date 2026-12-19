# Spelet på engelska

Utredning 2026-12-15. **Byggd 2026-12-15** (se "Så blev det" sist). Alla frågor besvarades 2026-12-15:

- **Bara webben.** Macen och `klassisk/` stannar på svenska.
- **Webbläsarens språk avgör första gången.** När inget är sparat ger en svensk webbläsare svenska och alla andra engelska, också norska, danska och en webbläsare som inte säger något (ändrat 2026-12-19; förut gav norska och danska svenska, och inget språk svenska). Sedan gäller valet i sagoboken (en rad), och `?lang=en` eller `?lang=sv`.
- **Titlarna:** *The Thief of Midsummer Night* och *The Thief of Christmas Night*.
- **Mosslurven** heter *Mosslurk*. **Pappa** heter *Dad*.
- **Väsnen får engelska namn, också Tomten och vittrorna:** *the Gnome* (julnatten: *the Christmas Gnome*) och *the hill folk* (en vittra: *a hill sprite*). De två namnen valdes här och kan bytas.
- **Ingen läser igenom** översättningen: den skrivs så väl det går och går ut som den är.
- **Trailrar och filmer** görs på engelska bara när användaren ber om det.

## Sammanfattning

- **Kärnan är redan förberedd.** `core/strings.h` har `LANG_SV` och `LANG_COUNT`, `str_set_language()`, och `strings.c` väljer tabell per språk. Kommentaren i `strings_sv.c` säger: *Add strings_en.c with the same ids for an English version.* Det som saknas är tabellerna och ett sätt att välja språk.
- **Texterna påverkar inte nätspelet.** Kärnan läser aldrig en text. Speltillståndet sparar bara textens nummer (`string_id`), och det är numren som hashas, inte orden. Engelskan ändrar alltså varken `net_fingerprint`, kontrollsummorna i `core_selftest` eller korsspelet, så länge **inga nummer flyttas** (se Kärnan nedan).
- **Det mesta är kärnans text.** Ungefär 730 strängar och 11 000 ord ligger i kärnan. Webbsidans egna texter är ungefär 120 strängar och 900 ord. Därtill kommer trailrarna och filmerna.
- **Förslag:** engelska bara på webben (`main`). Macen och den klassiska webben (`klassisk/`, från `mac-1`) förblir svenska. Nätspel mellan engelsk webb och svensk Mac fungerar ändå, eftersom var och en visar sina egna ord.

## Var texterna finns

Siffrorna är räknade med skript (strängar ur `[STR_…] = "…"` och textnoder och strängar med svenska ord i HTML och JS), och är ungefärliga. Orden är svenska ord. Engelska blir ungefär lika många.

### Kärnan (`core/`), delad av webben och Macen

| Fil | Vad | Strängar | Ord |
| --- | --- | --- | --- |
| `strings_sv.c` | Allt det vanliga: HUD, tipsen, mötena, menyerna, sagoboken, nätspelet, sagosidorna | 487 | 4 500 |
| `strings_sv_jul.c` | Julnattens texter, bara de som skiljer sig | 99 | 1 700 |
| `strings_sv_pair.c` | Texterna som följer paret (Lasse + Stina, Majken + Stina), också i julnatten | 140 | 4 950 |
| `str_room_name()` i `strings_sv.c` | Rummens namn ur koden, "Mossiga Gläntan": 12 adjektiv och 12 platser | 24 ord | 24 |
| **Summa** | | **≈ 730** | **≈ 11 200** |

Uppdelat efter sort (alla tre tabellerna):

| Sort | Strängar | Ord | Kommentar |
| --- | --- | --- | --- |
| Sagosidorna (`STR_STORY_*`) | 170 | 7 100 | Två tredjedelar av all text. Varje sida finns i upp till sex varianter: par × jul. Mycket upprepas, så det unika är kanske 4 000 ord. |
| Tomtens tips (`STR_TOMTE_*`) | 68 | 1 300 | Har tangentplatshållare som `{L0}` och `{M4}` |
| Sagoboken (`STR_BOOK_*`) | 75 | 490 | Meningar som byggs av bitar, se Risker |
| Menyerna (`STR_MENU_*`) | 59 | 340 | Korta |
| Nätspelet (`STR_NET_*`) | 36 | 165 | Bitar som sätts ihop: ", väntat " + 3 + " min" |
| Allt annat: HUD, mötena, hindren, bonusbanorna, blommorna, slutet | 318 | 2 200 | Korta rader |

**Sagoboken och sagosidorna** är alltså kärnans texter (`STR_BOOK_*`, `STR_STORY_*`), och både webben och Macen ritar dem. Det finns ingen sagotext någon annanstans. Sagobilderna har ingen text i sig.

**Julens texter** är `strings_sv_jul.c` och julpar-tabellerna i `strings_sv_pair.c`, plus `jul_caption()` i trailern (nedan). [JUL.md](../JUL.md) är dokumentation, inte text i spelet.

### Webben (`platform/web/`)

| Fil | Vad | Strängar | Ord |
| --- | --- | --- | --- |
| `index.html` | Det mesta tas från kärnan med `str(STR.…)`. Egna texter: guiden för gamla Macar, tv-läget med telefoner, `NET_3D_ONLY_WEB`, tangentnamnen (`keyName`, `PAD_NAMES`), blommornas namn en gång till, HUD-raden före start ("Natten: 0 %"), felmeddelanden, trailerkortet (`<h1>Midsommarnattens tjuv</h1><p>Spela i webbläsaren …`), `<title>` och `lang="sv"` | ≈ 60 | ≈ 450 |
| `mac.html` | Guiden "Spela på en gammal Mac", hela sidan | ≈ 45 | ≈ 310 |
| `pad.html` | Telefonen som handkontroll | ≈ 17 | ≈ 50 |
| `tredee/tredee.js` | Ingen text | 0 | 0 |
| `web_api.c` | Ingen egen text: `msnt_string()` ger kärnans | 0 | 0 |

### Reläet (`tools/relay/relay.mjs`)

Reläet hittar på allas namn, "Glada Ekorren", av 25 adjektiv och 30 djur och väsen (`ADJ`, `NOUN`), och skickar dem som bytes till spelen. Det är text som spelaren ser, men den kommer från servern. Se Namnen i nätspelet nedan.

### Macen och SDL (`platform/common/`, `platform/mac/`, `platform/sdl/`)

| Fil | Vad |
| --- | --- |
| `menu.c`, `scene.c` | Ingen egen text: allt går genom `str_get()`. Bara felsökningsraden "(låg detalj)" och liknande. |
| `platform/mac/main.c` | Tecknen för Macens teckentabell och rumsnamnet, ingen egen text |
| `platform/mac/las-mig-forst.txt` | "Läs mig först" på disken, 190 ord |
| `platform/sdl/main.c` | Ett tiotal `printf` om nätspelet i terminalen ("Nätspel: väntar på medspelaren …") |

### Trailrarna (`tools/trailer/`, `platform/common/trailer*_shots.c`)

| Var | Vad | Ord |
| --- | --- | --- |
| `trailer_shots.c` | 15 skyltar i den första trailern ("Näcken spelar falskt") | ≈ 60 |
| `trailer.c` | "Ett plattformsspel för två", raden med adressen, och `jul_caption()`: fyra par midsommar → jul | ≈ 30 |
| `trailer2_shots.c`, `klipp.txt` | "Välj två" och tre skyltar ("Han fuskar.") | ≈ 25 |
| `klipp3.txt` (Papperteatern, inte byggd än) | "Samma natt.", "Nu med djup.", "Spela gratis i webbläsaren" | ≈ 10 |

Skyltarna ritas med Macens typsnitt (`FONT_MAIN`) även i webbtrailrarna. Spelbilderna i trailrarna visar dessutom spelets egna texter (HUD, tips, titel), så en engelsk trailer måste filmas om med engelsk text, inte bara få nya skyltar.

### Filmerna (`tools/film/`)

`manus.txt` och `manus_dator.txt`: 17 repliker, 260 ord, som läses av macOS-rösten Alva (`make_rost.sh`, `say -v Alva`). En engelsk film behöver en engelsk röst (till exempel `say -v Daniel` eller `Samantha`), ett nytt manus och nya bilder, eftersom spelets texter syns i filmen.

### Utanför spelet

`README.md`, Pages-sidans titel och beskrivning, och länkar som delas. Dokumentationen i `docs/` är för oss som bygger spelet och förblir svensk.

## 1. Språkval

**Beslutat:** tre sätt, i den här ordningen. Det första som säger något gäller.

1. **`?lang=en` eller `?lang=sv`** i adressen. Bra att dela ("spela på engelska") och för trailrarna och filmerna, som redan styrs med `?trailer`, `?jul` och `?3d`. Ett `lang` i adressen sparas inte, precis som `?jul=1`.
2. **Ett val i sagoboken.** En rad som de andra, med Tomtens fråga, till exempel *"Tomten kliar sig i skägget: – Vilket språk pratar ni?"* / *"The Gnome scratches his beard: Which language do you speak?"*. Svaren skrivs på sitt eget språk (Svenska / English), så att den som inte förstår det valda språket ändå hittar tillbaka. Valet sparas i `localStorage` som `msnt-lang`, som de andra valen (`msnt-jul`, `msnt-easy`).
3. **Webbläsarens språk** (`navigator.languages`), bara första gången, när inget är sparat: börjar listan med `sv`, `nb`, `nn`, `no` eller `da` blir det svenska, annars engelska. Säger webbläsaren inget blir det svenska, som är standard.

Sidan sätter `<html lang>` och `<title>` efter valet, och kärnan får `msnt_set_language()` i `web_api.c`, som anropar `str_set_language()`. Ett språkbyte mitt i spelet behöver bara rita om: inget i kärnans tillstånd ändras.

Ett eget litet tecken i hörnet (en flagga eller "EN/SV") vore enklare att hitta än en rad i boken, men spelet har ingen sådan knapp i dag, och inställningarna flyttades medvetet in i sagoboken ([PLAN_MENY.md](PLAN_MENY.md)).

## 2. Kärnan och determinismen

**Kontrollerat:**

- `game_hash()` (`core/game.c`) hashar `game_state` ord för ord. Där finns bara textens *nummer* (`int32_t tip` i Tomten och hjälparen, `EV_TEXT` med ett `string_id`), aldrig själva orden.
- `str_get()` anropas inte någonstans i kärnans spellogik. Det enda kärnan gör med texterna är `str_set_pair()` i `campaign.c`, som ställer om textmodulen, inte spelet. Kommentaren i `strings_sv_jul.c` säger detsamma: *The core never reads a text.*
- Språket är en `static` i `strings.c`, utanför `game_state`, och hashas alltså inte.
- `net_fingerprint()` (`platform/net/lockstep.c`) är `game_selftest()` på första banan, XOR protokollets och reglernas nummer. Ingen text.
- `core_selftest` (`tests/selftest.c`) skriver ut hashar av spelade banor. Inte heller där finns text. Testerna för texterna (`tests/test_strings.c`) kontrollerar tecken och par, inga hashar.
- Kärnan på `main` och på `mac-1` skiljer sig i dag bara i tre kommentarer.

**Det enda som kan förstöra:** numren i `enum string_id`. Läggs en ny text till *mitt i* listan flyttas alla nummer efter, tipsen i `game_state` får andra värden, och då ändras hashen, fingeravtrycket och kontrollsummorna. Webben på `main` slutar då spela med `klassisk/` och Macen. Regeln blir:

- **Nya nummer läggs bara sist**, före `STR_COUNT`, som de senaste (`STR_BERRY_SPARE`, `STR_BERRY_FULL`) redan gör. Det behövs sällan: engelskan använder samma nummer som svenskan.
- Ett test som säger det rakt ut: `core_selftest` ger samma hashar med `str_set_language(LANG_EN)` som utan.

**Så här blir det:**

- `strings.h`: `typedef enum { LANG_SV = 0, LANG_EN, LANG_COUNT } language;`
- Nya filer `strings_en.c`, `strings_en_jul.c` och `strings_en_pair.c` med samma nummer, och tabellerna i `strings.c` får en rad till.
- `str_get()` faller tillbaka på svenskan för en text som saknas på engelska. Då kan översättningen göras i delar och läggas in efterhand, och en ny svensk text syns aldrig som tom på engelska. Ett test räknar hur många som saknas, och CI visar talet.
- `str_room_name()` får engelska ord, till exempel "Mossy Glade", "Quiet Tarn". Koden är det som delas, så var och en visar sitt språks namn för samma rum.
- Kärnan växer med ungefär 80 kB text i WebAssembly. Det märks inte bredvid bilderna.

## 3. Macens typsnitt

Macens bitmappstypsnitt (`tools/bilder/build_font.py`) har hela ASCII (32–126) och dessutom `åäöÅÄÖéÉüÜ×…–←→↑↓·`. Engelskan ryms alltså, med ett undantag: **typografiska citattecken och apostrofer** (’ “ ”) finns inte. Engelsk dialog och genitiv ("Mosslurk's sack", "don't") använder apostrofen hela tiden. Antingen skrivs de raka (`'` och `"`), som `test_strings.c` redan godkänner, eller så läggs ’ “ ” till i `EXTRA` och typsnitten byggs om.

`test_strings.c` ska kontrollera de engelska tabellerna mot typsnitten precis som de svenska, så att de kan föras över till en Mac senare utan överraskningar.

**Rymms den i rutorna?** Det mesta ritas med `wrapped_text()`, som bryter raderna efter bredden (sagoboken, sagosidorna, tangentkortet, pausmenyn), och engelskan är i regel lika lång eller kortare än svenskan, som har långa sammansatta ord. Det som har fast bredd och måste provas:

- HUD-raden och medaljongen ("Natten: 40 %", "Stulna ljud: 3").
- Titeln och texten under på titelbilden (`STR_SPLASH_SUB`), och slutbilden.
- Mötenas korta rader och tipsen som ritas över banan (`scene.c` delar i två rader om den är bredare än skärmen minus 24, rad 1745 och 2653).
- Knapparna och koden i nätspelets ruta (`scene.c` rad 2906).
- Trailerskyltarna, som ritas i dubbel storlek och inte bryts alls.

Om engelskan bara finns på webben ritar webben med sidans typsnitt (Georgia), inte med Macens, och då är det bara SVG- och 2,5D-bildens rutor som behöver provas. Ett skript som filmar varje skärm på båda språken (`tools/film/capture.mjs` kan nästan det redan) är det enklaste sättet att hitta det som spiller över.

## 4. Namnen och det svenska

Spelet är en svensk saga, och det svenska är en del av det. **Förslag:** namnen på barnen och pappan lämnas, väsen som har ett engelskt namn får det, och det som är typiskt svenskt behålls och förklaras en gång, i sagosidorna, inte i en ordlista.

| Svenska | Förslag | Varför |
| --- | --- | --- |
| Lasse, Majken, Stina | **Lämnas** | Namn översätts inte. Alla tre går att uttala. |
| Pappa (Lasse) | **Dad** (beslutat) | |
| Mosslurven | **Mosslurk** (beslutat) | Låter nästan som originalet, och *lurk* betyder att smyga och lura, som en tjuv gör. "Lurv" (raggig päls) går förlorad, men bilden visar den. Mosslurven är svårt att uttala för den som inte kan svenska. |
| Tomten | **the Gnome** (beslutat: engelska namn; först föreslogs *the Tomte*) | Det vanliga engelska ordet för en skandinavisk tomte, också julens. |
| Jultomten (julnatten) | **the Christmas Gnome** (beslutat) | Samma figur som Tomten, bara i jul. "Santa" blir en annan figur. |
| Näcken | **the Nix** | Det engelska namnet på samma väsen (germanska *nix*, *nixie*). Fiolen förklarar resten. |
| irrbloss | **will-o'-the-wisps** | Exakt motsvarighet. |
| lyktgubbar | **lantern men** | Finns i engelsk folktro (East Anglia) och betyder detsamma. |
| midsommar | **Midsummer**, majstången **the maypole** (*midsummer pole*) | Engelska ord för samma sak. |
| dalahäst | **Dala horse** | Det etablerade engelska namnet. "+1 Dala horse". |
| speldosa | **music box** | Vanligt ord, översätts. |
| Maran | **the Mare** | Ordet *nightmare* kommer från samma väsen. |
| bäckahäst | **the brook horse** | Översätts ordagrant, bilden visar resten. |
| skogsrå | **the wood-wife** (alternativ: *the huldra*) | *Wood-wife* finns i engelsk folktro om samma sorts väsen. |
| vittror, vättar | **the hill folk**, en vittra *a hill sprite* (beslutat: engelska namn) | Vittra lämnas (inget engelskt ord). *Wight* är det gamla engelska ordet för vätte. |
| bergtrollet | **the mountain troll** | |
| lussekatter, lussegubbar | **saffron buns** (*Lucia buns*) | Förklaras i julens sagosida. |
| sälgpipa, näverlur, koskälla | **willow whistle, birch-bark horn, cowbell** | Översätts. |
| blommorna | *oxeye daisy, red clover, harebell, tufted vetch, bird's-foot trefoil* … | Översätts med sina riktiga engelska namn. |
| regionerna | *the Garden, the Forest, the Tarn, the Bog, the Mountain, the Hill* | Översätts: de är beskrivningar, inte namn. |
| rummens namn | *Mossy Glade, Quiet Tarn* … | Översätts (se Kärnan). |
| relänamnen | *Happy Squirrel, Brave Hedgehog* … | Se nedan. |

Ljudord och skämt ("Fffuu …", "Knack!", "zzz") skrivs om, inte översätts: *Fffooo …*, *Knock!*. Svensk talstreck i dialog (`– Kom, sa Majken.`) blir engelska citattecken (`"Come on," said Majken.`).

### Namnen i nätspelet

Reläet hittar på namnen ("Glada Ekorren") och skickar dem som text. Det finns två vägar:

- **A. Reläet oförändrat (förslag).** Den engelska webben översätter de två orden med en egen tabell (25 + 30 ord). Ett namn som inte finns i tabellen visas som det är. Ingenting ändras för Macen, `klassisk/` eller reläets protokoll.
- **B. Reläet skickar numren** i stället för orden. Renare, men protokollet ändras, och `relay_test.mjs` måste prova båda formerna, eftersom Macen och `klassisk/` stannar på den gamla.

## 5. Titeln

"Midsommarnattens tjuv" betyder *midsommarnattens tjuv*: tjuven som hör till den natten. Förslag, med det första som rekommendation:

| Midsommar | Jul | Kommentar |
| --- | --- | --- |
| **The Thief of Midsummer Night** | **The Thief of Christmas Night** | Låter som en saga, och de två hänger ihop. 28 tecken, mot 21 på svenska: provas på titelbilden. |
| Midsummer Night's Thief | Christmas Night's Thief | Närmast originalet, men påminner om Shakespeares *A Midsummer Night's Dream*, på gott och ont. |
| The Midsummer Thief | The Yule Thief | Kort och lätt att minnas. Natten försvinner ur titeln, och natten är ju spelets klocka. |

Ett tredje sätt är att **behålla den svenska titeln** och ge den engelska som undertitel på titelbilden: *Midsommarnattens tjuv – The Thief of Midsummer Night*. Det gör spelet lätt att hitta under ett namn, men titeln blir svår att säga för den som inte kan svenska.

## 6. Macen och nätspelet

**Förslag: engelska bara på webben (`main`).** Macen är fryst på `mac-1` ([UTGAVELINJE.md](UTGAVELINJE.md)), och regeln där är att bara rättelser förs över. Ett nytt språk är en nyhet.

Vad det innebär:

- **Korsspelet fungerar.** Texterna hashas inte, så en engelsk webb (`?3d=0`) och en svensk Mac eller `klassisk/` har samma fingeravtryck och spelar ihop som i dag. Var och en ser sitt eget språk. Webben i 2,5D spelar ju redan bara med andra på webben.
- **`klassisk/` blir svensk**, eftersom den byggs från `mac-1`. Den som spelar på engelska och vill spela med en Mac kommer alltså till en svensk sida. Meddelandet `NET_3D_ONLY_WEB` och guiden `mac.html` bör säga det på engelska: *"The classic version is in Swedish."*
- **Rummens och spelarnas namn skiljer sig** mellan en engelsk webb och en svensk Mac (*Mossy Glade* mot *Mossiga Gläntan*). Rummet hittas med koden, som är densamma, så det gör inget, men guiden kan säga att koden är det som gäller.
- **Om Macen ska få engelska senare** finns allt förberett: tabellerna är kontrollerade mot Macens typsnitt (avsnitt 3), och `strings_en*.c` kan föras över till `mac-1` med `cherry-pick` utan att något annat ändras. Macen behöver då ett språkval: Macens systemspråk (`GetScriptManagerVariable(smRegionCode)`) eller en rad i sagoboken. Det blir en medveten utgåva, en `mac-2` eller ett undantag på `mac-1`.

## 7. Arbete, risker och ordning

### Arbetet

| Del | Uppskattning |
| --- | --- |
| Grunden: `LANG_EN`, reservspråket, `msnt_set_language`, `?lang`, `msnt-lang`, raden i sagoboken, testerna | Liten: en session |
| Kärnans korta texter: menyer, HUD, sagoboken, nätspelet, mötena, hindren (≈ 500 strängar, 4 000 ord) | Mellan: en session att översätta, en att prova skärm för skärm |
| Sagosidorna, tipsen och julens och parens varianter (≈ 230 strängar, 7 000 ord, mycket upprepat) | Mellan till stor: det är här tonen avgörs, och sex varianter av samma sida måste hållas lika |
| Webbens egna texter: `index.html` till en liten tabell per språk, `mac.html`, `pad.html` | Liten |
| Relänamnen och rummens namn | Liten |
| Titeln: titelbilden, `<title>`, README, Pages | Liten |
| Genomläsning av någon som har engelska som modersmål | Användarens: kan inte göras av Claude ensam |
| Trailrarna på engelska: skyltar, `jul_caption`, nya spelklipp med `?lang=en` | Mellan, och valfritt |
| Filmerna på engelska: manus, röst, filma om | Mellan, och valfritt |

### Riskerna

1. **Meningar av bitar.** Sagoboken bygger meningar av delar: `STR_BOOK_PAIR_PRE` ("Ut genom grinden smög") + paret, `STR_BOOK_ME_PRE` ("Själv var du") + namnet, `STR_NET_ALONE` + vem, `", väntat "` + minuter + `" min"`, `" (har redan)"` efter blommans namn. Svensk ordföljd går ibland att efterlikna (*"Out through the gate crept Papa and Majken"*), men inte alltid. Där det inte går behövs nya nummer sist i listan, eller platshållare i texten (`%s`). Det är den enda sortens ändring som rör kod i skalen (`scene.c`, `index.html`).
2. **Numren flyttas.** Se Kärnan: nya nummer bara sist. Ett test som provar `core_selftest` på båda språken fångar det.
3. **Två språk som glider isär.** Varje ny svensk text måste också få en engelsk. Reservspråket gör att inget blir tomt, men spelet kan bli halvsvenskt utan att någon märker det. CI bör visa hur många som saknas, och planerna framöver bör säga att en ny text skrivs på båda språken.
4. **Tonen.** Sagan är skriven för barn, med svensk folktro och ett eget språk. En ordagrann översättning blir platt. Den behöver skrivas om på engelska, och läsas av någon som har engelska som modersmål.
5. **Text som spiller över** på titelbilden, i HUD:en och på trailerskyltarna. Hittas med ett skript som filmar varje skärm.
6. **Text som sparas färdig.** Webben sparar nätspelets fel som nummer (`netFail('s:NET_TAKEN')`), utom `NET_3D_ONLY_WEB`, som sparas som färdig svensk text (`'t:' + …`). Ingenting jämför med svenska ord (kontrollerat), men texter som sparas färdiga i stället för som nummer blir kvar på det språk som gällde när de sparades.
7. **Tangentkort och tangentnamn.** `{L0}` och `{M4}` byts mot tangenterna, och tangenternas namn ("Mellanslag", "vänster") är också text. Platshållarna ska finnas i samma antal på båda språken: ett test.

### Ordningen

1. **Besluten** i den här planen: titeln, namnen, var engelskan ska finnas, hur språket väljs.
2. **Grunden.** `LANG_EN` med reservspråk, `?lang=en`, `msnt-lang`, webbläsarens språk första gången, raden i sagoboken. Testerna: samma hashar på båda språken, typsnitten, platshållarna, antal som saknas. Inget syns ännu: allt är svenska på engelska.
3. **Det korta först.** Menyer, sagoboken, HUD, nätspelet, mötena. Då går spelet att spela på engelska, med svenska sagosidor.
4. **Meningarna av bitar** (risk 1): de som inte går att översätta som de är får nya nummer sist eller platshållare.
5. **Webbens egna texter**, relänamnen, rummens namn, `mac.html`, `pad.html`.
6. **Sagosidorna och tipsen**, med par- och julvarianterna. Användaren läser.
7. **Skärm för skärm.** Filma varje skärm på engelska i SVG och 2,5D, och rätta det som spiller över.
8. **Titeln** på titelbilden, `<title>`, README och Pages.
9. **Senare, om det önskas:** trailrarna och filmerna på engelska, och Macen.

## Frågorna

Alla besvarade 2026-12-15, se början av planen.

## Så blev det

Byggd 2026-12-15, i ett svep i stället för i sju steg.

- **Kärnan.** `LANG_EN` i `core/strings.h`, med tabellerna `strings_en.c`, `strings_en_jul.c` och `strings_en_pair.c` (samma id:n och samma ordning som de svenska). `str_get` tar den engelska texten och faller tillbaka på den svenska där den saknas. `str_room_name` ger rummen engelska namn (Mossy Glade …) ur samma kod, så två spelare med olika språk hittar varandra. Fyra nya id:n sist: bokens språkrad (`STR_BOOK_LANG_*`, `STR_BOOK_ASK_LANG`).
- **Webben.** `msnt_language` i `web_api.c`. `index.html` väljer språket när sidan laddas: `?lang=en|sv`, annars `msnt-lang`, annars webbläsarens språk (sv/nb/nn/no/da → svenska, annat → engelska, inget → svenska). `?capture`, `?trailer` och `?film` är svenska om inte `?lang` säger annat. Sagobokens rad "Sagan berättas på svenska. / The story is told in English." sitter näst sist; när den ändras sparas valet och sidan laddas om med boken öppen. Sidans egna texter går genom `T('svenska', 'English')`. `mac.html` och `pad.html` väljer språk på samma sätt (`data-en`), och telefonen får tv:ns språk i QR-koden.
- **Namnen** som i tabellen ovan, och dessutom: tomtenissan *the Gnome Maiden*, lussegubbarna *the Lucia lads*, talgoxen *the great tit*, vätten *the hill sprite*, stålnyckeln *the steel key*. Tomtens rim är skrivna om som engelska rim.
- **Kvar på svenska med flit:** trailerkortet i trailerläget, `?fps`-mätaren, och Mac-programmets egna namn i guiden (Mac-versionen är svensk; guiden säger det på engelska).
- **Prov** (`test_strings.c`, "the English texts"): varje svensk text har en engelsk i samma tabell och ingen annan, med samma tangentmärken, `%` och radbrytningar och samma mellanslag i ändarna; tecknen finns i Mac-typsnitten; titlarna; och spelet ger samma hash på båda språken.
- **Prövat** i webbläsaren: titeln, menyn, sagoboken, sagosidorna (midsommar, jul och paret Lasse + Stina), Tomtens tips i Trädgården och språkbytet i boken.
