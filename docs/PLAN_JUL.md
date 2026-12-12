# Julnatten: julversionen av spelet

Från 1 november till 6 januari blir midsommarnatten en julnatt. Under Inställningar finns raden **Jul: november–december / alltid / aldrig**. Den sparas med de andra inställningarna, och november–december är förvalet.

## Det som inte ändras

Julen är bara bilder, ljud och ord. Spelets kärna (`core/`) räknar likadant: samma banor, väsen, regler och slumptal. Därför går korsspel och nätspel som vanligt, även om den ena datorn har jul och den andra inte. Självtesterna för webben och datorn är identiska (SELFTEST-LIKA).

## Det som ändras

| | Webben | Mac och SDL |
| --- | --- | --- |
| Texterna | Julnattens tjuv, Jultomten på rim, lussekatter, pepparkakshästar, julblommor, Tomtenissan, lussegubbarna, julbordet | samma |
| Musiken | Speldosan spelar som en celesta, och koskällan blir slädbjällror | samma |
| Bakgrunderna | Vinterversioner med snö, stjärnor och norrsken (`tools/bg_jul.py`, `assets/backgrounds/*_jul`) | Regionens egna färger i paletten blir vinterfärger (`scene_palette`). Figurerna behåller sina. |
| Marken och plattformarna | Snödrivor, snö och istappar | En snökant |
| Vädret | Snöfall i alla regioner | Snöfall med pixlar |
| Midsommarstången | En julgran med halmstjärna, kulor och ljus, även i bonusbanan och i slutfesten | Som förut |
| Dalahästarna | Pepparkakshästar | Som förut |
| Smultronen | Lussekatter | Som förut |
| De sju blommorna | Julros, hyacint, amaryllis, julstjärna, mistel, lingonris och granris | Som förut |
| Tomten | Röd rock och en säck på ryggen | Som förut |
| Skogsrået | Tomtenissan, i röd luva | Som förut |
| Lyktgubbarna | Lussegubbar med ljuskronor | Som förut |
| Sagosidorna | Bakgrunderna i vinter med snöflingor. Sista sidan har ett julbord. | Som förut |

Macens figurer och småsaker (hästarna, smultronen, blommorna, stången) är färdiga bilder ur `tools/capture_art.py`. De är alltså midsommarbilder även på julen, medan texterna talar om lussekatter och julblommor. Det går att rätta genom att fånga en uppsättning julbilder till Macen, men den uppsättningen gör Mac-programmet större.

## Hur det är byggt

- **Texterna:** `core/strings_sv_jul.c` har julversionen av ungefär 80 texter. `str_set_jul(1)` gör att `str_get` tar julversionen när det finns en, och annars den vanliga. `str_jul_on(inställning, månad, dag)` avgör om det är jul. `tests/test_strings.c` provar datumen, att julens alla tecken finns i Macens typsnitt och att varje jultext har en vanlig motsvarighet.
- **Musiken:** `music_set_jul` byter instrument på två kanaler. Tonerna och raderna är desamma, så näckrosbladen håller takten. `tests/test_music.c` har en egen kontrollsumma för julmusiken. `msnt_music_wav ut.wav jul` gör en ljudfil.
- **Menyn:** `MI_JUL` och `menu_t.jul`, sparad i byte 31 i inställningarna. Äldre inställningar har en nolla där, och den betyder november–december.
- **Webben:**
  - `JUL` bestäms när sidan laddas, av inställningen `msnt-jul` och datumet.
  - `?jul=1` och `?jul=0` väljer läge. `?capture` och `?trailer` ger alltid midsommar, så att bilderna till Macen och trailern inte blir vintriga.
  - Ändras inställningen laddas sidan om vid titeln.
  - `winterHex` byter färgerna i banans egna bilder.
  - `msnt_jul` sätter texterna och musiken i kärnan.
- **Mac och SDL:** `apply_jul` läser datorns klocka (`GetDateTime` på Macen, `localtime` i SDL) när inställningarna har lästs och när inställningen ändras. `scene.c` ritar snön (`draw_jul_ground`, `draw_jul_snow`) och byter regionens färger i paletten. `msnt_trailer <mapp> stills jul` ritar stillbilder med julen.
