# Lillasyster Stina: förslag till en tredje figur

Inget av detta är byggt. Användaren valde 2026-12-12 vägen **välj två av tre**: innan en jakt väljer man två av Pappa Lasse, Majken och Stina. Spelet förblir för två, så nätspelet och korsspelet med Macen förblir också för två.

Lasses och Majkens siffror nedan kommer från `core/tuning.h` och reglerna i `core/`. Stinas siffror är förslag.

## Tre roller: närkamp, allround och distans

Användaren valde 2026-12-12 att figurerna ska vara tre arketyper (förslag B):

| | Pappa Lasse: närkamp | Majken: allround | Lillasyster Stina: distans |
| --- | --- | --- | --- |
| **Attack** | Stålnyckeln blir ett slag nära, i stället för en bumerang. Det bedövar längre än Majkens kottar. Magplasket är kvar. | Som i dag: slangbellan når medellångt och glidtacklingen slår nära | Sälgpipan skickar en ljudvåg långt fram som bedövar fåglar och väsen en kort stund. Det är hennes enda attack, och den skadar inte. |
| **Tålighet** | Knuffas inte bakåt när han träffas. Han står emot och skyddar de andra. | Som i dag | Knuffas längst bakåt när hon träffas, så hon ska hålla sig undan |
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
2. Lasses slag nära i stället för bumerangen. Ny kontrollsumma, datorspelaren lär om, och banorna provspelas om med Lasse + Majken.
3. Stina i kärnan, med provspelning av de tre paren och de saknade vägarna i banorna.
4. Webben: hennes bilder och menyvalet.
5. Nätspelet.
6. Mac och SDL: bilderna, menyn och panelen. Webben och Macen ges ut samtidigt, eftersom kontrollsumman har ändrats sedan steg 2.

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

