# Lillasyster Stina: förslag till en tredje figur

Steg 1–6 är byggda (se nedan). Användaren valde 2026-12-12 vägen **välj två av tre**: innan en jakt väljer man två av Pappa Lasse, Majken och Stina. Spelet förblir för två, så nätspelet och korsspelet med Macen förblir också för två.

Lasses och Majkens siffror nedan kommer från `core/tuning.h` och reglerna i `core/`. Stinas siffror är förslag.

## Tre roller: närkamp, allround och distans

Användaren valde 2026-12-12 att figurerna ska vara tre arketyper (förslag B):

| | Pappa Lasse: närkamp | Majken: allround | Lillasyster Stina: distans |
| --- | --- | --- | --- |
| **Attack** | Stålnyckeln blir ett slag nära, i stället för en bumerang. Det bedövar längre än Majkens kottar. Magplasket är kvar. | Som i dag: slangbellan når medellångt och glidtacklingen slår nära | Sälgpipan skickar en ljudvåg långt fram som bedövar fåglar och väsen en kort stund. Det är hennes enda attack, och den skadar inte. |
| **Tålighet** | Knuffas bara halvvägs bakåt när han träffas (50 %). Står han på marken och vänd mot ett väsen som går in i honom, välter det i stället. Han står emot och skyddar de andra. | Som i dag | Knuffas längst bakåt när hon träffas, så hon ska hålla sig undan |
| **Roll** | Går först, bär och lyfter | Snabbast, når högst och klarar det mesta | Står bakom, lyser i mörkret och slår ut det som kommer på håll |

Den stora pappan går först, och lillasystern håller sig bakom och hjälper på håll. Hon behöver aldrig gå nära väsendena. Majken behåller allt hon har.

Alla tre har kvar sina tre hästar. Skillnaden i tålighet ligger i hur långt man knuffas, inte i hur mycket man tål, så att ingen figur blir sämre att välja för ett barn.

**Vad det kostar:** Lasses nya slag ändrar spelet även för Lasse och Majken. Kontrollsumman i `core_selftest` blir en ny, och Mac och webben måste uppdateras samtidigt för att kunna spela med varandra. Den gamla Mac-versionen och den nya webben kan inte spela ihop, så Macen bör fråga efter den nya versionen innan nätspel (det gör den redan, via reläet). Datorspelarens grepp med nyckeln (`bot.c`) och alla banor måste provspelas om.

## Vem hon är

Majkens lillasyster, runt fem år, i en för stor stickad mössa. Hon har en lykta och en sälgpipa. Hon har smugit efter de andra och sitter och väntar på dem i Ugglans glänta, där en sagosida berättar om henne. Från region 2 kan man välja henne.

På julen blir lyktan en ljuskrona som Lucia bär, och sälgpipan blir en bjällra.

## Figurerna

| | Pappa Lasse | Majken | Lillasyster Stina (förslag) |
| --- | --- | --- | --- |
| **Storlek** | Stor och tung | Mellan | Liten och lätt |
| **Gå / springa** | 95 / 185 | 110 / 215 (snabbast) | 105 / 195 |
| **Hopp** | 330, ungefär 55 px | 370, ungefär 70 px (högst) | 300, ungefär 45 px (lägst). Når precis stockarna utan vittra, som ligger cirka 45 px upp. |
| **Attack** | I dag stålnyckeln som bumerang. Blir ett slag nära (närkamp, se ovan). | Slangbellan: tre kottar i luften, snabb men kort | Sälgpipans ljudvåg på långt håll (distans). Lyktan i handen får vittror och grävlingar att backa en bit. |
| **Ner** | Magplask i luften, som slår ut allt inom 150 px | Glidtackling i spring | Krypa: hon kryper under låga grenar och genom smala gångar, där de andra måste hoppa eller gå runt |
| **Special** | Fickuret: allt står still i 3 s men kostar 6 % av natten, och den som når honom tar ett ljud ur säcken | Maskrosblås: frön som söver väsen och irrbloss | Lång ton i sälgpipan (ner + attack): fåglar kommer. Skatan tappar en stulen blomma, kråkorna flyger iväg, och ugglan lyser upp stigen en stund. Ett sovande irrbloss vaknar och lyser. |
| **Axlarna** | Bär den lilla. Vadar genom djupt vatten och kastar upp henne högt. | Sitter på Lasses axlar och hoppar högt därifrån (ungefär 95 px) | Sitter på Lasses axlar som Majken, men hoppar lägre därifrån. Kan också sitta på Majkens rygg, se nedan. |
| **Stenarna (Berget)** | Lyfter, bär och kastar | Skjuter liggande stenar och åker med när de rör sig | Kan inte flytta en sten ensam, men kan sitta på en som någon annan bär eller skjuter |
| **Buskarna (jakterna)** | Tränger igenom i full fart | Kryper igenom långsamt, och klarar sig därför bättre över stockarna | Smiter igenom nästan utan att sakta ner, men buskarna gömmer henne så att Mosslurven tappar bort henne en stund |
| **Vatten** | Vadar djupt med någon på axlarna | Måste bäras | Måste bäras. Flyter på näckrosbladen utan att de sjunker. |
| **Dimman (Tjärnen) och mörkret (Myren, Berget)** | Ser bara nära | Ser bara nära. Maskrosen söver irrblossen så att de lyser. | Lyktan: plattformarna i dimman syns på dubbelt så långt håll runt henne, och i mörkret lyser hon upp en ring. |
| **Gungflyet (Myren)** | Sjunker om han står still | Sjunker om hon står still | Sjunker inte |
| **Tunn is, grenar (julen, Skogen)** | Bryter igenom | Bryter igenom | Håller |
| **Färdbanorna** | Duckar för balken i gruvan; drar skottkärran | Väljer spår i gruvan och skjuter ner det som faller | Vrider lyktan mot det som kommer och ser det tidigare. I gruvan ser hon spåren längre fram. |
| **Svaghet** | Långsam och hoppar lågt. Måste gå nära för att slå. Träffas av balken i gruvan. | Behöver bäras över vatten och klarar inte stenarna ensam | Bedövar bara en kort stund, hoppar lägst och knuffas längst. Nära en vittra kan hon bara backa och lysa. |
| **Bäst ihop med** | Vem som helst. Han är det som håller ihop paret. | Lasse | Lasse, för hon behöver bäras och han behöver se |

## Paren

Varje bana måste gå att klara med vilket par som helst. Det här är det som i dag kräver en viss figur, och hur det kan lösas med de nya paren.

| Det som banan kräver | Lasse + Majken (i dag) | Lasse + Stina | Majken + Stina |
| --- | --- | --- | --- |
| Någon bärs på axlarna (höga stockar, kastet uppåt) | Ja | Ja, Stina sitter på Lasse | **Saknas:** Majken får bära Stina på ryggen. Hon går långsammare då och kan bara hoppa lågt, men Stina kan hoppa upp därifrån. |
| Djupt vatten vadas | Lasse med Majken på axlarna | Lasse med Stina | **Saknas:** Stina står på näckrosbladen och sträcker lyktan över vattnet, så att Majken ser stenarna under ytan och kan hoppa på dem |
| Stenarna lyfts och kastas (Berget, Bergtrollet) | Lasse | Lasse | **Saknas:** Majken och Stina skjuter tillsammans en sten som Majken inte klarar ensam. Ingen kan kasta, så den vägen kräver att man skjuter stenen dit den ska. |
| Skottkärran dras (Skogen) | Lasse drar, Majken sitter i | Lasse drar, Stina sitter i | **Saknas:** Majken drar och Stina sitter i. Kärran går långsammare och natten räcker kortare. |
| Spåret väljs i gruvan | Majken | **Saknas:** Stina väljer spåret | Majken väljer, Stina lyser |
| Ett väsen måste bedövas | Båda | Lasse nära, Stina på håll | Båda, men Stinas bedövning är kort |
| Mörkret och dimman | Maskrosen söver irrblossen | Lyktan | Båda |

Tre regler gör det rättvist:
1. **Där ingen kan bära tar de närmaste i stället.** Den större av de två bär den mindre, eller också finns en annan väg genom banan för just det paret.
2. **Närkamp och distans kompletterar varandra.** Lasse + Stina har det ena av varje, Majken klarar båda delarna lite sämre. Där lyktan gör banan lättare för Lasse + Stina har Majken + Stina i stället slangbellan.
3. **Provspelningen avgör.** `msnt_playtest` provar varje bana med alla tre paren, och varje par ska klara varje bana för de vana datorspelarna.

## Det som måste byggas

- **Kärnan:**
  - `NUM_PLAYERS` förblir 2. Varje plats får i stället en figur (`CHAR_LASSE`, `CHAR_MAJKEN` eller `CHAR_STINA`).
  - De ungefär 66 ställen som i dag frågar efter `PLAYER_LASSE` eller `PLAYER_MAJKEN` (mest i `ride.c` och `actors.c`) frågar efter förmågor: kan bära, kan bäras, kan lyfta, har ljus.
  - Paret ingår i det sparade läget och i kontrollsumman.
- **Korsspelet:** `core_selftest` får ett nytt par per regionbana. Efter steg 1 ska Lasse + Majken ge samma kontrollsumma som i dag (`4b25a1f0`). Från steg 2, Lasses nya slag, blir den en ny, och då måste Mac och webben ges ut samtidigt.
- **Nätspelet:** den som bjuder in väljer båda figurerna, och valet skickas med i rummet. En äldre version som inte känner Stina får bara Lasse + Majken.
- **Datorspelaren:** `bot.c` lär sig Stinas grepp: lysa, vissla, krypa och sitta på ryggen.
- **Bilderna:** Stina ritas som SVG på webben och fångas till Mac som de andra, med en julbild också. Mac-filen växer uppskattningsvis 0,2–0,3 MB.
- **Menyn:** "Välj två" före en ny jakt, på webben, på Mac och i SDL, och en egen panel med hennes hästar och ansikte.
- **Ord och ljud:** Tomtens tips om henne, sagosidan i gläntan och pipans ljud i `sfx.c`.

## Ordning

1. Kärnan med förmågor i stället för fasta figurer, utan Stina. Kontrollsumman `4b25a1f0` ska stå kvar, så att man vet att inget annat ändrades. **Gjort 2026-12-12.**
2. Lasses slag nära i stället för bumerangen. Ny kontrollsumma, datorspelaren lär om, och banorna provspelas om med Lasse + Majken. **Gjort.**
3. Stina i kärnan, med provspelning av de tre paren och de saknade vägarna i banorna. **Gjort.**
4. Webben: hennes bilder och menyvalet. **Gjort.**
5. Nätspelet. **Gjort.**
6. Mac och SDL: bilderna, menyn och panelen. Webben och Macen ges ut samtidigt, eftersom kontrollsumman har ändrats sedan steg 2. **Gjort.**

## Steg 1: förmågorna i kärnan (gjort)

Kärnan och datorspelaren frågar nu efter vad en figur kan, inte efter Lasse eller Majken (`core/figure.h`, `core/figure.c`):

| Förmåga | Betyder | I dag |
| --- | --- | --- |
| `CAN_CARRY` | Bär den andra på axlarna, vadar djupt med henne, kastar upp henne, glider under hennes frö | Lasse |
| `CAN_RIDE` | Sitter på axlarna hos den som kan bära | Majken |
| `CAN_LIFT` | Lyfter, bär och kastar stenar och trollets klocka | Lasse |
| `CAN_PUSH` | En liggande sten stoppar henne, hon skjuter den och åker med den | Majken |
| `CAN_CRAWL` | Kryper under högar och glider under gärdesgårdar | Majken |
| `CAN_BREAK` | Tränger igenom buskar i full fart | Lasse |
| `KIT_KEY` | Nyckeln, fickuret och magplasket | Lasse |
| `KIT_SLING` | Slangbellan, maskrosen och glidtacklingen | Majken |

- Varje plats har en figur. Den är kroppens typ (`body_t.type`) och sätts när banan börjar, ur paret i `carry_t.pair` och `campaign_t.pair`. Det enda paret än så länge är `PAIR_LASSE_MAJKEN`.
- Inget nytt fält ligger i `game_state`, så kontrollsumman är densamma: `core_selftest` ger `4b25a1f0` som förut, och webben ger samma.
- I färdbanorna har den större figuren den stora platsen (`big_one`): styr skottkärran, ror till vänster och duckar för balken i gruvan. Den mindre lägger om växlarna och duckar för linorna.
- Texterna som nämner en figur vid namn väljs efter figuren, inte efter platsen.
- Provspelningen med 60 frön ger en rapport som är exakt lika med den före ändringen, och ett nytt test (`test_figures`) provar förmågorna.
- Webben, Macen och SDL är inte ändrade. De ritar fortfarande figur efter plats, och det räcker så länge paret är Lasse och Majken.

## Steg 2: Lasses slag nära (gjort)

- **Slaget:** nyckeln kastas inte längre. Den svingas från ovanför huvudet ned framför honom på 260 ms och följer med när han går. Den träffar efter 40 ms, så att Mosslurven inte hinner hoppa undan, och når 82 px framåt, 12 px bakåt och 120 px uppåt (`KEY_REACH` m.fl. i `core/tuning.h`). Den bedövar och skrämmer som förut: väsen, fåglar, Mosslurven, Skogsrået, ringen och trollets klocka.
- **Tåligheten:** Lasse knuffas hälften så långt som de andra (`figure_push`, 50 %). Planen sa först 0 %, men då blev han träffad om och om igen av samma väsen, och datorspelarna plockade bara 35 smultron i stället för 55.
- **Han står emot (`CAN_BLOCK`):** står Lasse på marken och vänd mot ett väsen som går in i honom, välter det och han tar ingen skada. Bakifrån träffar det som förut. Lyktgubbar och andra lätta väsen går igenom.
- **Näcken:** näckrosbladet ligger nu tätt mot holmen, så att man kliver på utan att hoppa. I tystnaden väntar det på en åkare innan det glider ut till Näcken, och det sjunker inte förrän det har kommit hem igen. Lasse slår honom från bladet.
- **Datorspelaren** går nära innan den slår, slår Skogsrået, ringens ljus och klockan på nära håll, och låter väsen komma in i slaget i stället för att möta dem på håll. Den giriga spelaren hoppar inte längre upp och slår mot väsen på stockar, för slaget når inte dit.
- **Kontrollsumman** är ny: `core_selftest` ger `1df2e287`, och webben ger samma.
- **Provspelningen** med 60 frön: 11 941 av 12 000 körningar klarar banan, mot 11 780 förut. Bara två kombinationer klarar sig sämre än förut, med tre körningar var (bana 10 med lugn människa som Lasse och litet barn som Majken, och bana 16 med medspelare som Lasse och barn som Majken). Lasse tappar fler dalahästar på de första banorna, eftersom han måste gå nära. Datorspelaren hämtar färre stulna ljud, eftersom Lasse inte når Mosslurven på håll.
- **Webben och Macen** ritar slaget som en nyckel som svänger framför honom. Macen använder de åtta bilder av nyckeln som redan finns.

## Steg 3: Stina i kärnan (gjort)

- **Figuren:** `CHAR_STINA` (värdet 3, efter Mosslurven, så att de andra behåller sina nummer). Hon går 105 och springer 195 px/s. Hon hoppar 320, ungefär 49 px, i stället för planens 300 (43 px). Med 43 px nådde hon inte upp på klippan i Berget 5-1 från stenen.
- **Paren:** `PAIR_LASSE_STINA` och `PAIR_MAJKEN_STINA`. Den första i paret står på plats 0 och den andra på plats 1.
- **Vem som gör vad (`player_can`):** saknar paret någon som bär, tar den större över att bära och lyfta. Då lämnar den att bäras och att skjuta stenar till den mindre. Saknar paret bara någon som skjuter stenar, gör den mindre det.
  - Lasse + Stina: Lasse bär, lyfter och har nyckeln. Stina bärs, skjuter stenar och har pipan.
  - Majken + Stina: Majken bär Stina på ryggen (58 px upp i stället för 76), lyfter stenar och klockan, och har slangbellan. Stina bärs, skjuter stenar och har pipan.
  - Planens samarbetslösningar (Stina som lyser över vattnet, två som skjuter en sten, Majken som drar kärran) ersattes av den här enkla regeln. Den gör att varje bana går att klara med samma pussel.
- **Sälgpipan (`KIT_WHISTLE`):**
  - Anfall: en ljudvåg rakt fram, ungefär 330 px (`PROJ_WAVE`). Den fäller det första väsen den möter i 0,9 s, hälften så länge som kottarna, och skrämmer fåglar. Den skrämmer Mosslurven, ringer klockan och ringen, slår Skogsrået och tar ned Näckens toner. Den går rakt igenom irrbloss.
  - Ner + anfall, den långa tonen: fåglar inom 300 px flyger iväg, och irrbloss somnar och lyser.
- **Lätt (`CAN_FLOAT`):** gungflyet sjunker inte under henne. Hon knuffas 150 % så långt som Majken när hon träffas.
- **Kryper (`CAN_CRAWL`):** som Majken under högarna. Hon är så liten att hon också kryper under en gärdesgård, där Majken måste glidtackla.
- **När paret saknar nyckeln (Majken + Stina):**
  - Näcken träffas av kottar och ljudvågor, en träff i taget.
  - Majkens glidtackling slår loss en fastkilad sten, som Lasses magplask gör.
  - Den som bär någon kan alltid kasta upp henne (anfall), inte bara Lasse.
- **Lyftet:** den som står på en sten som den andra håller upp hoppar minst 360 (ungefär 62 px). Annars når inte Stina upp från stenen som Lasse bär i Berget 5-1.
- **Buggar hittade på vägen:** en buren sten bar bara den som själv kunde skjuta stenar, inte den som tog över rollen. Hos Majken + Stina räknades Majken både som den som bär och den som bärs.
- **Datorspelaren:**
  - Den kryper under gärdesgården som Stina.
  - Den tar sats och glidtacklar en fastkilad sten, och räknar med sin reaktionstid.
  - Den hoppar senare över trollets stenblock med Stinas korta hopp.
  - Utan nyckeln åker Majken ut på Näckens blad och skjuter, och Stina skjuter från holmen.
  - Vid trollet ringer den som når klockan på håll, och Lasse håller sig bakom.
- **Ord:** "Stina hämtar andan …", hennes nära-fångst, Skogsråets lockelse och "Piiiip!" för den långa tonen.
- **Kontrollsumman:** `core_selftest` spelar nu varje bana med alla tre paren, ett par per frö. Den sista raden är `3a1a6811`, och webben ger samma.
- **Provspelningen** (`PLAYTEST_PAIR=1` eller `2`, 20 frön): de vana datorspelarna klarar varje bana med varje par minst 90 % av gångerna.

  | Par | Körningar som klarar banan |
  | --- | --- |
  | Lasse + Majken | 99,5 % |
  | Lasse + Stina | 98,1 % |
  | Majken + Stina | 93,9 % |

  Majken + Stina är svårast för barnen, som aldrig anfaller, på banorna 4, 7, 11, 14 och 15. Det är två små barn utan Lasse.
- **Lyktan lyser bara i bilden** (steg 4 och 6), med flit: dimman ingår inte i kontrollsumman, så nätspelet håller ihop. Tomtens tips och sagosidorna följer paret sedan 2026-12-12 (`core/strings_sv_pair.c`). Stina är med från början när man väljer två av tre, så en egen sagosida i gläntan behövs inte.

## Steg 4: webben (gjort)

- **Stina ritas** i `platform/web/index.html` med röd stickad mössa med tofs och grön klänning. Hon har lyktan i främre handen och pipan i den bakre. I julläget har hon blont hår, Luciakrona och ett ljus i stället för lyktan, och en bjällra i stället för pipan.
- **Figurerna ritas efter typ, inte plats.** `core._msnt_player_figure(i)` säger vem som står på plats 0 och 1. Fotspåren, andedräkten, ögonhöjden, pekpilen, handen för presenter och lyktan går efter figurens storlek.
- **Ljudvågen** (`PROJ_WAVE`) ritas som tre gräddvita bågar som växer och bleknar.
- **Hennes lykta:** dimman viker undan dubbelt så långt runt henne. I mörka banor lyser hon upp en ring på 105 px. Det gäller bara bilden: dimman i kärnan (`fog_hides`) är ingen del av kontrollsumman.
- **Menyn:** "Välj två: Lasse och Majken" ligger under "Spela" och bläddrar genom paren. Valet sparas i `localStorage` (`msnt-pair`). "Spelare: en, som …" visar vem man själv spelar.
- **Ord:** nyckeln *slås* nu i Tomtens tips och i hur-man-spelar, inte *kastas*.

## Steg 5: nätspelet (gjort)

- Den som bjuder in skickar med paret i startramen (`net_start.pair`) som en sista byte. En äldre version som saknar den byten får Lasse + Majken. Protokollnumret är detsamma, men kärnans fingeravtryck ändras ändå, så två olika versioner möts inte.
- Webben, Macen och SDL läser paret ur startramen (`campaign_set_pair`).

## Steg 6: Mac och SDL (gjort)

- **Bilderna** fångades från webbens SVG: Stinas alla ställningar, krypandet, ljudvågen i tre storlekar och ansiktena i panelen. 51 nya bilder, i jul- och vanliga läget. De 661 bilder som bara skilde i kantutjämning lämnades orörda.
- **Panelen** ritar rätt ansikte på varje plats (Lasse/Majken på plats 0, Majken/Stina på plats 1).
- **`scene_t.phase` hade plats för tre figurer.** Det var en verklig bugg: Stina skrev utanför. Den har nu plats för alla fyra.
- **Menyn** i `platform/common/menu.c` har valet "Välj två" och sparar det i inställningsfilen. Den är nu 33 byte, och de gamla på 32 byte läses fortfarande.

## Provspelning och buggar efter steg 6

- **Ljudvågen gick över väsen** när den blåstes i ett hopp. Nu växer träffytan med vågen, 26 px när den startar och 46 px vid slutet, som den ritas (`WAVE_HIT_GROW`).
- **Datorspelaren såg inte pipan som ett vapen på håll.** Flera val gällde bara slangbellan: vem som jagar vittran från trollets klocka, vem som skjuter mot grodkören vid Näcken och vem som skjuter mot hindren i färdbanorna. Nu gäller de båda (`RANGED`). Vid trollet stod Lasse + Stina tidigare kvar och tappade hästar när vittran tog klockan.
- **Stenblocken vid trollet:** Lasse och Stina hoppar kortare än Majken och var i luften för kort tid över de långsamma blocken. En snabb datorspelare tar nu sats mot blocket och hoppar på vägen. En långsam eller mänsklig spelare hoppar stående, i tid efter sin reaktionstid.
- **Näckens toner:** Stinas ljudvåg går rakt fram och missar en ton som kommer högt. Hon hoppar nu över en ton som är nära i stället för att vissla.
- **Kvar som en egenhet hos datorspelaren:** ett litet barn som Lasse står länge vid stenen i bana 14 och försöker lyfta. Det händer lika för båda paren med Lasse, och Lasse + Stina hinner då oftare inte fram före gryningen.
- **Provspelningen** med 60 frön efter rättelserna:

  | Par | Före | Efter |
  | --- | --- | --- |
  | Lasse + Majken | 99,4 % | 99,5 % |
  | Lasse + Stina | 98,0 % | 99,2 % |
  | Majken + Stina | 94,3 % | 95,6 % |

  De vana datorspelarna klarar varje bana med Lasse + Stina. Med Majken + Stina missar de två gånger på 60 i bana 14 och en gång i bana 16. Svagast är två barn utan Lasse (Majken + Stina, 33–75 % på banorna 1, 4, 7, 10, 11, 14, 15 och 18).
- **Kontrollsumman** är ny igen efter rättelserna: den sista raden i `core_selftest` är `75cc2797`, och webben ger samma.

## Texterna och sagobilderna efter paret (gjort)

- **Texterna:** Tomtens tips, sagosidorna, "Så spelar man", tangentsidan och tipsen i banorna har egna texter för Lasse + Stina och Majken + Stina (`core/strings_sv_pair.c`), också i julläget. `str_set_pair` väljer dem, så som `str_set_jul` väljer julens. Det sätts av `campaign_set_pair` när ett spel börjar och av menyn när man väljer par, så att "Så spelar man" visar det valda paret.
  - Med Lasse + Stina sover Majken i hängmattan, och Stina har sälgpipan och lyktan.
  - Med Majken + Stina är pappa kvar vid dansen. Majken bär Stina på ryggen och lyfter stenarna. Tipsen nämner inte nyckeln, fickuret eller magplasket: en fastkilad sten slås loss med glidtacklingen, och Näcken träffas med kottar och toner.
  - Ett test (`test_strings_pair`) ser till att ingen text nämner en figur som inte är med, och att julen har en egen text där både julen och paret har en.
- **Sagobilderna** ritar paret som spelar (`pageArt(n, pair)` på webben). Macen har 60 nya fångade sidbilder per par, med julbilderna, och väljer efter paret. Mac-filen växte från 12,7 till 15,9 MB.
- **Namnen efter figur:** webbens tangentsida, raden när datorn tar över en spelare och bonusbanans namn sa "Pappa Lasse" och "Majken" efter plats. Nu säger de figurens namn. Detsamma gäller Mac och SDL när datorn tar över i nätspel.
- **Webbens meny:** höger och vänster pil bytte inte paret, bara Enter. Nu gör de det, som på Macen.
- Texterna ändrar inte spelet, så kontrollsumman är densamma, `75cc2797`.

