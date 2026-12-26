# Figurerna och paren

Alla tre är alltid med: **Pappa Lasse**, storasyster **Majken** och lillasyster **Stina** (beslut 2026-12-16). Webben spelar alltid trion (`PAIR_ALL`), och datorn styr de figurer som ingen person styr, alltså en eller två. Paren nedan finns kvar i kärnan, i testerna och i provspelningen, men går inte längre att välja i sagoboken. Förut valde man två av tre. Hur valet kom till, matrisen med förslagen och provspelningen steg för steg står i [planer/PLAN_STINA.md](planer/PLAN_STINA.md).

## De tre

| | Pappa Lasse | Majken | Stina |
| --- | --- | --- | --- |
| **Roll** | närkamp | allround | distans |
| **Storlek** | stor och tung | mellan | liten och lätt |
| **Gå / springa** (px/s) | 95 / 185 | 110 / 215, snabbast | 105 / 195 |
| **Hopp** | 330, ungefär 55 px | 370, ungefär 70 px, högst | 320, ungefär 49 px, lägst |
| **Attack** | Stålnyckeln svingas nära framför honom (82 px fram, 120 px upp) och bedövar längre än fröna och ljudvågen | Maskrosen: ett moln av frön som söver väsen. Det främsta fröet flyger ungefär 200 px rakt fram och träffar Mosslurven, Skogsrået, ljusen i ringen, trollets klocka, snubbeltrådar, Näckens toner och Näcken själv när Lasse inte är med. Fröna driver till irrbloss och söver dem | Sälgpipan: en ljudvåg rakt fram, ungefär 330 px. Den bedövar i 1,8 s, söver irrbloss och ljus och får fåglar den träffar att flyga iväg |
| **Ner** | Magplask i luften: fyller grävlingshål, lossar en fastkilad sten (inte under grottans tak) och öppnar en hoprullad vätte. Det skrämmer inga väsen; den som landar på ett väsen trampar på det som vanligt | Glidtackling i spring: glider under en gärdesgård, och utan Lasse lossar den en fastkilad sten. Den träffar inga väsen | Krypa, också under en gärdesgård |
| **Special** | – | – | – |
| **När han eller hon träffas** | Knuffas halvvägs (50 %). Står han på marken vänd mot ett väsen som går in i honom, välter det i stället | Knuffas som vanligt | Knuffas längst (150 %) |
| **Annat** | Bär den lilla på axlarna, vadar djupt med henne och kastar upp henne. Lyfter, bär och kastar stenar. Tränger igenom buskar i full fart | Skjuter liggande stenar och åker med | Gungflyet sjunker inte under henne. Lyktan får dimman att vika undan dubbelt så långt och lyser upp en ring på 105 px i mörka banor (bara i bilden) |

Siffrorna står i `core/tuning.h` (`LASSE_WALK`, `KEY_REACH`, `WAVE_*` med flera). Alla tre har tre dalahästar. Skillnaden i tålighet ligger i hur långt man knuffas, så att ingen figur blir sämre att välja för ett barn.

I julen har Stina blont hår och Luciakrona, ett ljus i stället för lyktan och en bjällra i stället för pipan ([JUL.md](JUL.md)).

## Förmågor i stället för namn

Kärnan frågar aldrig efter Lasse eller Majken, bara efter vad figuren kan (`core/figure.h`, `figure_can`). `player_can` lägger till de roller som ingen i paret har, se [Paren](#paren).

| Förmåga | Betyder | Vem |
| --- | --- | --- |
| `CAN_CARRY` | bär den andra på axlarna eller ryggen, vadar djupt, kastar upp henne | Lasse, annars den större i paret |
| `CAN_RIDE` | sitter på den som bär | Majken, Stina, annars den mindre i paret |
| `CAN_LIFT` | lyfter, bär och kastar stenar och trollets klocka | Lasse, annars den större i paret |
| `CAN_PUSH` | en liggande sten stoppar henne, hon skjuter den och åker med | Majken, annars den mindre i paret |
| `CAN_CRAWL` | kryper under högar (Stina också under gärdesgårdar) | Majken, Stina |
| `CAN_BREAK` | tränger igenom buskar i full fart | Lasse |
| `CAN_BLOCK` | välter ett väsen som går in i honom framifrån | Lasse |
| `CAN_FLOAT` | gungflyet sjunker inte | Stina |
| `KIT_KEY` | nyckeln och magplasket | Lasse |
| `KIT_SLING` | maskrosen och glidtacklingen | Majken |
| `KIT_WHISTLE` | sälgpipan | Stina |

Figuren är kroppens typ (`body_t.type`) och sätts när banan börjar ur paret (`carry_t.pair`, `campaign_t.pair`). I färdbanorna tar den större den stora platsen: styr skottkärran, ror till vänster och duckar för balken i gruvan.

## Paren

| Par | Plats 0 (vänstra tangenterna) | Plats 1 (högra) | Konstant |
| --- | --- | --- | --- |
| Lasse + Majken | Lasse | Majken | `PAIR_LASSE_MAJKEN` |
| Lasse + Stina | Lasse | Stina | `PAIR_LASSE_STINA` |
| Majken + Stina | Majken | Stina | `PAIR_MAJKEN_STINA` |

**Saknar paret någon som bär, tar den större över** att bära och lyfta, och den mindre bärs och skjuter stenar. Med Majken + Stina bär alltså Majken Stina på ryggen (58 px upp i stället för 76) och lyfter stenarna och klockan. Varje bana går därför att klara med samma pussel, vilket par det än är.

Utan nyckeln (Majken + Stina):
- Näcken träffas av maskrosfrön och ljudvågor, en träff i taget.
- Majkens glidtackling slår loss en fastkilad sten, som magplasket annars gör.

Med Lasse med slår glidtacklingen också loss en fastkilad sten, men först när någon har varit vid stenen i 20 sekunder utan att den har lossnat (2026-12-16). Då kan datorn som spelar Majken hjälpa ett litet barn som spelar Lasse och inte får till magplasket.
- Den som bär kan alltid kasta upp den andra.

Den som står på en sten som den andra håller upp hoppar minst 360 (ungefär 62 px), så att Stina når upp i Berget 5-1.

## Texter och bilder efter paret

På webben är det alltid trion, med trions texter och bilder. Parens texter och bilder används av kärnan, testerna och Macen.

Tomtens tips, sagosidorna, tangentkortet och tipsen i banorna har egna texter för Lasse + Stina och Majken + Stina, också i julen (`core/strings_sv_pair.c`, `str_set_pair`). Med Lasse + Stina sover Majken i hängmattan; med Majken + Stina är pappa kvar vid dansen. Testet `test_strings_pair` ser till att ingen text nämner en figur som inte är med.

Sagobilderna ritar paret som spelar: `pageArt(n, pair)` på webben, och på Macen fångade sidbilder per par (`page<n>_p1`, `page<n>_p2`), som Macen bara läser för det par som spelar.

## Datorspelaren och provspelningen

`core/bot.c` kan alla tre: krypa under gärdesgården som Stina, glidtackla en fastkilad sten och vissla. Både maskrosen och pipan räknas som vapen på håll (`RANGED`). `msnt_playtest` provar paren med `PLAYTEST_PAIR=1` (Lasse + Stina) och `2` (Majken + Stina) och trion med `3`, och `core_selftest` spelar varje bana med de tre paren och trion i tur och ordning. Se [PROVSPELNING.md](PROVSPELNING.md).

I nätspel skickas paret i startramen (`net_start.pair`). På webben är det alltid trion, och datorn spelar Stina på båda datorerna. På Macen (`mac-1`) väljer den som bjuder in paret.
