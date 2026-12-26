# Bakgrunderna

Hur bakgrunderna och färdbanorna är gjorda, och varför webben och Macen visar olika bilder av samma landskap.

## Två led: SVG först, Blender på webben

1. **SVG är originalet.** `tools/bilder/bg_vector.py` ritar varje bakgrund som en himmel och fem lager, `sky.svg` och `l0.svg`–`l4.svg` (1800×460 enheter), i `assets/backgrounds/<namn>/`. `tools/bilder/bg_jul.py` gör julnattens versioner i `<namn>_jul/`. Lagren rör sig med 8, 16, 28, 42 och 60 % av kameran och går runt utan söm var 1800:e enhet.
2. **Macen** får sina bilder genom att `tools/bilder/capture_art.py` fångar SVG-filerna i webbsidan, som förut. Blender ändrar ingenting där: inte färgerna, inte minnet och inte kontrollsummorna.
3. **Webben** visar i stället lager som är renderade i Blender (`l0.webp`–`l4.webp` bredvid SVG-filerna, 3600×920, genomskinliga). Formerna är desamma, men de har fått volym, månljus från höger i tre tonsteg och bläckkontur.

Beslutet togs 2026-12-13: Blender används bara för webben, och bara för kulisser. Figurer och väsen är SVG. Inga spriteark och ingen 3D-motor i spelet.

Det ändrades 2026-12-15, när webben började rita i 2,5D som standard ([PLAN_25D.md](planer/PLAN_25D.md)): three.js (`platform/web/tredee/tredee.js`) ställer samma Blender-lager som skivor i djup, och figurerna visas som pappersdockor gjorda av sin SVG-ritning. Alla regioner, färdbanorna, bonusbanorna, titeln och slutet finns i 2,5D, midsommar och jul. Med `?3d=0` i adressen, och i den klassiska versionen under `klassisk/`, ritas lagren platt med SVG som förut. Det mesta i det här dokumentet gäller båda sätten; det som bara gäller 2,5D står under [Lagren i skivor](#lagren-i-skivor-25d).

### Så väljer sidan

- `BLENDER_BG` i `platform/web/index.html` säger vilka lager som har en WebP-fil, och `bgFile` väljer den.
- När sidan fångas för Macen (`?capture`, eller `freeze()` från `capture_art.py`) är `forMac` satt. Då används SVG-filerna och färdbanornas gamla ritning.
- **Himlen** är SVG överallt. Den är redan mjuka toningar, och volym tillför lite.
- `padColours`, som fyller ut ovanför och under bilden på höga skärmar, läser färgerna ur SVG-filerna också när WebP-filen visas.

## Vad som kommer från Blender

| Bakgrund | Lager | Skript |
| --- | --- | --- |
| Berget | l0–l2 | `tools/bilder/bg_blender/berget.py` (byggd för hand efter konturerna) |
| Berget | l3–l4 | `tools/bilder/bg_blender/regioner.py` |
| Trädgården, Skogen, Tjärnen, Myren, Kullen | l0–l4 | `regioner.py` |
| De sex bonusbanorna (`<region>_bonus`) | l0–l4 | `regioner.py` |
| Titeln och slutet (`titel`, `slut`) | l0–l4 | `regioner.py` |
| Gruvgången, 5-4 (`gruvan`) | gången, rälsen, stolpen | `tools/bilder/bg_blender/gruvan.py` |
| Bäcken 3-2, Båten 3-3, Skottkärran 1-2 (`fard_backen`, `fard_tjarnen`, `fard_karran`) | marken och sakerna som glider förbi | `tools/bilder/bg_blender/farder.py` |

Allt finns i midsommar och jul. Sammanlagt är det 338 bilder och 11,5 MB: 176 hela lager och bilder, och 162 skivor för 2,5D. En bana hämtar bara sina egna, ungefär 300–400 kB hela lager eller, i 2,5D, skivorna i stället (Trädgårdens är 450 kB).

## regioner.py: SVG till relief

Skriptet läser lagrets SVG-fil och gör varje form till en platt kropp med rundade kanter, i ritordning, så att det som ritas sist ligger närmast kameran. Kameran är ortografisk, så bilden täcker exakt samma 1800×460 enheter som SVG-filen.

- **Former:** `path` (M L H V Q C Z), `rect`, `ellipse`, `circle` och `g` med `translate` och `scale`. Fyllning och linje ärvs från grupper. Varje delväg blir en egen kropp, eftersom SVG fyller överlappande delvägar (nonzero) där en kurva skulle göra hål.
- **Rundningen** följer formens tjocklek, så att stammar och strån blir nästan platta. Den största rundningen och bläckets bredd växer från l0 till l4 (`LAGERFORM`). Det bortersta lagret har inget bläck.
- **Streck** blir rör. Genomskinliga former och sken (`radialGradient`) förblir platta.
- **Inget bläck** på små former (`LITEN`, mindre än en prick med radien 5) och tunna streck (`TUNN`, smalare än 4 enheter). Annars blir prickar till ringar och strån svarta.
- **Ljuset** är ett månljus från höger, framifrån och ovanifrån, i tre tonsteg mot ett kallt ljus. Mörka färger ljusas mindre, så att svarta siluetter inte blir blågrå.

Körs med:

```bash
/Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P tools/bilder/bg_blender/regioner.py -- alla båda --lager l0,l1,l2,l3,l4
```

Första argumentet är bakgrunder eller grupper (`regioner`, `bonus`, `titel`, `alla`, eller namn som `skogen,kullen_bonus`). Det andra är `midsommar`, `jul` eller `båda`. Allt tar ungefär en halv minut. Bergets l0–l2 hoppas över, för dem gör `berget.py`.

Byts en SVG-fil, eller körs `bg_jul.py` om, ska `regioner.py` köras för samma bakgrund. Annars visar webben den gamla formen.

## Lagren i skivor (2,5D)

I 2,5D står varje lager på sitt eget djup. För att ett lager inte ska se ut som en enda platt skiva görs regionernas lager också i tre skivor var:

```bash
/Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P tools/bilder/bg_blender/regioner.py -- skogen båda --lager l0,l1,l2,l3,l4 --skivor 3
```

- `--skivor 3` delar formerna i ett lager i ritordning i tre lika stora delar och renderar varje del för sig med sitt eget bläck: `l0_s0.webp` … `l4_s2.webp`. Antalet per lager skrivs i mappens `skivor.json`. Det hela lagret (`l0.webp`) rörs inte; det är det som `?3d=0` visar.
- De sex regionerna har skivor, midsommar och jul. I Berget gäller det bara l3–l4, eftersom l0–l2 är handbyggda i `berget.py` och står som hela lager. Bonusbanorna, titeln, slutet och färdbanorna har inga skivor.
- Bygget samlar mapparnas `skivor.json` i en fil, `bg/skivor.json` (`platform/web/skivor.cmake`), som `tredee.js` läser en gång. Då behöver sidan inte fråga varje mapp och få 404 från dem som saknar skivor.
- Ritaren ställer skivorna i ett lager på djup runt lagrets eget: den mittersta på lagrets avstånd, den bakersta en bit mot lagret bakom och den främsta en bit mot lagret framför ([PLAN_25D.md](planer/PLAN_25D.md)).

Byts en SVG-fil ska alltså både det hela lagret och skivorna renderas om.

## Färdbanorna bakifrån

De fyra färdbanorna som ses bakifrån ritades i webben med enkla former i kod. Nu är de bilder från Blender, renderade med en kamera som stämmer med spelets perspektiv (`RIDE` och `rideProj` i `index.html`: brännvidden motsvarar 408 enheter, kamerahöjden 143,5 enheter, 1 enhet = 1 cm). Därför hamnar Blenders räls och vatten exakt där spelets hinder går.

- Det som ser likadant ut längs hela vägen (väggar, mark, vatten, räls) är en stillbild.
- Det som glider förbi (stolpar, vass, stenar, alar, näckrosor, höstackar, björkar) är små bilder som koden placerar och skalar rad för rad, som den gamla ritningen gjorde.
- I koden: `cartTunnelBlender` för gruvan och `rideBlender(bana, z)` för de andra. Syllarna i gruvan, krusningarna på vattnet och gropen i rälsen ritas fortfarande i kod.

Färdbanorna från sidan (2-2, 4-2, 6-2) har inget eget. De använder regionens lager.

## Sagobilderna: tusch och lavering

På webben ser sagosidornas bilder målade ut (2026-12-14). `pageSvg(n)` i `platform/web/index.html` lägger SVG-filtret `PAGE_WASH` över `pageArt(n)`:
- kanterna darrar lite som en penselkant (`feDisplacementMap`, 2,6 enheter)
- färgen samlas vid kanterna
- färgen ligger ojämnt i stora, mjuka fläckar
- ett fint papperskorn
- färgerna är något dämpade och varmare.

Filtret gäller också slutskärmen och julnattens sidor. Macen och SDL fångar `pageArt` utan filtret, eftersom 256 färger skulle göra kornet och fläckarna grova.

## Figurerna i månljuset

På webben har figurerna samma månljus som Blender-bakgrunderna (2026-12-14): ljuset kommer från höger, framifrån och uppifrån, i tre tonsteg. Filtret `figlit` i `platform/web/index.html` gör figurens kontur till en låg kant:
- den sida som vänder bort från ljuset blir ett kallt steg mörkare
- den sida som vänder mot ljuset blir ett steg ljusare
- mitten behåller sin egen färg.

Filtret sitter utanför vändningen, så ljuset ligger kvar till höger när en figur vänder sig om. Det gäller Lasse, Majken, Stina och Mosslurven, i banorna och på sagosidorna.

Filtret ritas om i varje bildruta när figurerna rör sig. Om spelet går långsamt en längre stund (under ungefär 22 bilder i sekunden) tar `figLitWatch` bort det för resten av besöket. Macen och SDL fångar figurerna utan filtret (`?capture`): där delar figurerna 96 färger, och fler tonsteg ryms inte.

## Att se över

- Bläcket blir ibland streckat längs ovankanter.
- I julnatten syns volymen svagt mot den nästan vita snön.
- Omvandlade lager kan se lite uppblåsta ut, särskilt lövkronorna i Trädgården. Ett handbyggt lager som Bergets blir bättre.
- Bonusbanornas bilder är bara granskade som stillbilder, inte i spelet.
- Ett lager som inte blev bättre går tillbaka till SVG om det stryks ur `BLENDER_BG`.

Jämförelsefilmerna, före och efter i samma ögonblick, gjordes med `tools/film/` och ligger i `filmer/jamforelser/` (`Berget_…`, `Gruvvagnen_…`, `Fardbanorna_…`, `Regionerna_…`, `Nara_lagren_…`). De checkas inte in.

Trailern "Välj två" har egna Blender-scener, som inte hör hit: se [FILMER.md](FILMER.md).
