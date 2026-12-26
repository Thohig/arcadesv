# Julnatten

Från 1 november till 6 januari blir midsommarnatten en julnatt. Under den tiden börjar sagobokssidan med raden *"Det var* **julnatt** / **midsommarnatt** *"*, som sparas med de andra inställningarna. Julnatt är förvalet. En äldre sparad inställning *alltid* följer datumet.

## Det som inte ändras

Julen är bara bilder, ljud och ord. Spelets kärna (`core/`) räknar likadant: samma banor, väsen, regler och slumptal. Därför går korsspel och nätspel som vanligt, även om den ena datorn har jul och den andra inte. Självtesterna för webben och datorn är identiska (SELFTEST-LIKA).

## Det som ändras

| | Webben | Mac och SDL |
| --- | --- | --- |
| Texterna | Julnattens tjuv, Jultomten på rim, lussekatter, pepparkakshästar, julblommor, Tomtenissan, lussegubbarna, julbordet | samma |
| Musiken | Speldosan spelar som en celesta, och koskällan blir slädbjällror | samma |
| Bakgrunderna | Vinterversioner med snö, stjärnor och norrsken (`tools/bilder/bg_jul.py`, `assets/backgrounds/*_jul`). Majstängerna i titelbilden och på Kullen blir julgranar, och Kullens lövträd blir granar. | Regionens egna färger i paletten blir vinterfärger (`scene_palette`). Figurerna behåller sina. |
| Marken och plattformarna | Snödrivor, snö och istappar. Ängsblommorna ligger under snön. | En snökant |
| Gårdarna | Snö på taken, varmt sken från fönstren och rök ur skorstenarna | Som förut |
| Figurerna i snön | Fotspår som bleknar, och andedräkt i kylan. Tomtens lykta lyser upp snön. | Som förut |
| Texten över bilden | Ljus under alla julhimlar, som är mörka | Som förut |
| Vädret | Snöfall i alla regioner | Snöfall med pixlar |
| Midsommarstången | En julgran med halmstjärna, kulor och ljus, även i bonusbanan och i slutfesten | samma |
| Dalahästarna | Pepparkakshästar | samma |
| Smultronen | Lussekatter | samma |
| De sju blommorna | Julros, hyacint, amaryllis, julstjärna, mistel, lingonris och granris | samma |
| Tomten | Röd rock och en säck på ryggen | samma |
| Skogsrået | Tomtenissan, i röd luva | samma |
| Lyktgubbarna | Lussegubbar med ljuskronor | samma |
| Sagosidornas himmel | Natthimmel med stjärnor och norrsken, och vid slutet en rosa vintergryning | samma |
| Sagosidorna | Bakgrunderna i vinter med snöflingor. Sista sidan har ett julbord. | samma |

Macens bilder är färdiga bilder ur `tools/bilder/capture_art.py`. Julbilderna fångas för sig med `capture.html?jul` (78 bilder) och heter `<namn>_jul` i `assets/art/`. Det är kransen, smultronet, de sju blommorna, pepparkakshästen i finalen, julgranen, Tomten, Skogsrået, lyktgubbarna, alla sagosidor och de två övre panelernas hästar och blommor. Där finns också trädgårdens mark utan stång. Macen ritar i stället granen som en egen bild där stången stod (`ART_JULGRAN` och `ART_JULGRAN_BONUS`).

`tools/bilder/build_assets.py` lägger julbilderna efter de andra och skriver tabellen `ART_JUL_OF`, som säger vilken julbild varje bild har (−1 om ingen). I julen ritar `scene.c` julbilden (`art_id`).

Julbilderna är med när paletterna väljs, men de påverkar dem inte, så midsommarens bilder ser ut som förut. Sagosidorna visas bara i vinterpaletten, så de kodas mot regionens vinterfärger (`winter_colour`, samma som i `scene.c`). Julbilderna gör Mac-programmet ungefär 1 MB större: `MSNT.bin` växer från 11,5 till 12,6 MB. Den största regionen växer från 2,83 till 2,95 MB, och det ryms gott i 8 MB.

**Stina i julen:** hon har blont hår och Luciakrona, ett ljus i stället för lyktan och en bjällra i stället för pipan. Hennes julbilder och julens sagobilder för de två nya paren (`page<n>_p1_jul`, `page<n>_p2_jul`) fångas med `capture.html?jul` som de andra. Med alla sagobilderna per par är `MSNT.bin` 15,9 MB. Macen läser bara julens del och det spelande parets julsidor, så den håller som mest 2,8 MB (Skogen), se "Minne på Mac" i [planer/PLAN_SPELET.md](planer/PLAN_SPELET.md).

## Hur det är byggt

- **Texterna:** `core/strings_sv_jul.c` har julversionen av ungefär 100 texter, och `core/strings_en_jul.c` samma texter på engelska. `str_set_jul(1)` gör att `str_get` tar julversionen när det finns en, och annars den vanliga. Paren med Stina har egna jultexter (`STRINGS_SV_JUL_LASSE_STINA` och `STRINGS_SV_JUL_MAJKEN_STINA` i `core/strings_sv_pair.c`, och de engelska i `core/strings_en_pair.c`). `str_get` tar först parets jultext, sedan parets text, sedan julens och sist den vanliga; testet ser till att ett par har en egen jultext där både julen och paret har en. `str_jul_on(inställning, månad, dag)` avgör om det är jul. `tests/test_strings.c` provar datumen, att julens alla tecken finns i Macens typsnitt och att varje jultext har en vanlig motsvarighet.
- **Musiken:** `music_set_jul` byter instrument på två kanaler. Tonerna och raderna är desamma, så näckrosbladen håller takten. `tests/test_music.c` har en egen kontrollsumma för julmusiken. `msnt_music_wav ut.wav jul` gör en ljudfil.
- **Menyn:** `MI_JUL` och `menu_t.jul`, sparad i byte 31 i inställningarna. Äldre inställningar har en nolla där, och den betyder november–december.
- **Webben:**
  - `JUL` bestäms när sidan laddas, av inställningen `msnt-jul` och datumet.
  - `?jul=1` och `?jul=0` väljer läge. `?capture` och `?trailer` ger midsommar om inte `?jul=1` också står där. Det gör det när `capture.html?jul` fångar Macens julbilder.
  - Ändras inställningen laddas sidan om vid titeln.
  - `winterHex` byter färgerna i banans egna bilder. `WINTER_KEEP` är färgerna som ska vara kvar: tuschen, mosspåret, julgranens gröna och norrskenet.
  - `msnt_jul` sätter texterna och musiken i kärnan.
  - Den ljusa texten över bilden väljs i `setBg`: alla julhimlar är mörka.
  - `cottage` ger stugorna snö på taket, fönstersken och rök. Röken stiger med CSS-animationen `.smoke`.
  - `snowStep` lägger fotspår i gruppen `#prints` och andedräkt i `#fx`, varje bildruta medan en bana spelas. Spåren bleknar av sig själva (`.print`), och högst 90 ligger kvar. Inget av detta går genom kärnan, så korsspelet påverkas inte.
  - `noSnowFlower` tar bort ängsblommorna men förbrukar slumptalen som förut, så att resten av dekoren hamnar på samma ställen.
  - `pageBack` har en egen julhimmel för varje region, med stjärnor och norrsken.
  - Det som bara webben har (snö på taken, fönstersken och rök) ritas inte med `?capture`. Lyktans sken och ljuset på snön är så genomskinliga att Macens bildfångst hoppar över dem.
- **Bakgrunderna:** `tools/bilder/bg_jul.py` färgar om lagren och byter tre saker: majstången vid titelns stuga blir en tänd julgran (`julgran`), stången och ringarna på Kullens kulle blir en släckt gran, och Kullens lövträd blir granar (`spruce_for_tree`). Det görs med sökmönster på de SVG-filer som `tools/bilder/bg_vector.py` skriver. Ändras de ritningarna måste mönstren i `christmas` följa med.
- **Trailern:** `msnt_trailer <mapp> jul` byter texterna "En midsommarnatt …" och titeln mot julens (`jul_caption` i `tools/trailer/trailer.c`).
- **Mac och SDL:** `apply_jul` läser datorns klocka (`GetDateTime` på Macen, `localtime` i SDL) när inställningarna har lästs och när inställningen ändras. `scene.c` ritar snön (`draw_jul_ground`, `draw_jul_snow`) och byter regionens färger i paletten. `msnt_trailer <mapp> stills jul` ritar stillbilder med julen.
