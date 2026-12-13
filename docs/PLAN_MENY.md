# Spela: en sagobokssida i stället för titelmenyn

Användaren godkände 2026-12-13 hela förslaget nedan. Alla åtta steg byggdes samma dag, på webben, på Mac och i SDL-skalet.

**Avvikelser från förslaget:**
- Tipsen om fickuret, dalahästarna och blommorna visas i Trädgården (region 1), inte en gång per sparad jakt. En ny jakt börjar alltid där, och då behövs inget nytt i sparfilen eller i nätspelets startpaket.
- Lätt läge fanns kvar under Inställningar också, så att det gick att ändra mitt i en jakt (ändrat, se nedan).
- Webbens guide *Spela på en gammal Mac* låg bara under Inställningar (nu i titeln).
- Tangentkortet är tangentsidan som fanns förut, nu direkt i pausmenyn.

**Ändrat 2026-12-13, samma dag:** skärmen Inställningar är borta. Användaren godkände förslaget att flytta varje val:
- **Hjälp** är en rad i sagoboken (*"Om de körde fast* **viskade talgoxen ett gott råd** *"*) och finns i pausmenyn.
- **Lätt läge** finns bara i sagoboken (modet). Mitt i en jakt går det alltså inte att ändra.
- **Jul** är sagans första ord i jultiden: *"Det var* **julnatt** / **midsommarnatt** *"*. *Alltid* finns inte längre.
- **Detaljnivå** väljs av sig själv (Macen och SDL mäter de första tre sekunderna), F2 för hand.
- **Helskärm** är tangenten F (webben och SDL; SDL minns det).
- **Tangenter** nås från **Tangentkort** bredvid Vänd blad i sagoboken och från pausmenyn.
- **Ljud** och **Musik** ligger direkt i titeln och pausmenyn, M slår av och på ljudet. Webbens guide *Spela på en gammal Mac* ligger i titeln.
- Längst ner på sagobokssidan står *F helskärm · M ljud av eller på* (bara det skalet har).

**Kvar att pröva:** sagoboken på en riktig Mac (640×480, minnet) och nätspel mellan webb och Mac från sagoboken.

## Varför

Titeln har i dag upp till tio rader: Spela, Ny jakt, Välj två, Spelare, Bonusbana, Spela över nätet, Så spelar man, Inställningar, Uppdatera och Avsluta (`menu_open` i `platform/common/menu.c`). Par och antal spelare väljs med ← → innan man trycker Spela, och det är lätt att missa.

## Titeln efteråt

Bara **Spela**, **Inställningar** och **Avsluta** (det sista bara på Macen och i SDL-skalet). **Uppdatera** finns kvar när det finns en ny Mac-version.

Borta från titeln: Ny jakt, Välj två, Spelare, Bonusbana, Spela över nätet och Så spelar man. **Spelare** tas också bort ur Inställningar.

## Sagobokssidan "Innan natten börjar"

**Spela** slår upp en egen sida i sagoboken. Tomten frågar, och svaren skrivs in i sagan, som en ifyllningssaga. Raden som Tomten frågar om visas tom tills man har svarat:

> *Det var midsommarnatt, och Mosslurven hade stulit ljuden ur trädgården.*
> *Ut genom grinden smög* **Pappa Lasse och lilla Stina** ◂ ▸
> *De var* **två vid samma tangentbord** ◂ ▸
> *och kände sig* **modiga som bergtroll** ◂ ▸

- ← → byter ordet, ↑ ↓ går mellan raderna. Sagan läses om direkt.
- Längst ner **Vänd blad**: sedan den vanliga första sagosidan och spelet.
- Esc går tillbaka till titeln.
- Spelet minns förra gångens svar (sparas med inställningarna, `menu_settings_pack`), så den som spelar ofta trycker bara Vänd blad.
- Tonen ska vara lite gullig och rolig.

### Rader som syns när de gäller

| Rad | Val |
| --- | --- |
| **Sparad jakt** (bara om en finns) | *"Förra gången somnade de i* **Skogen** *"* · *"…men nu börjar de om vid* **grinden** *"* (Tomten i marginalen: *"Säkert? Då glömmer jag var ni var."*) · *"…men först plockade de smultron* **kring midsommarstången** *"* och de andra öppnade bonusbanorna. Efter bonusbanan kommer man tillbaka till boken, och jakten är sparad som förut. |
| **Paret** | Lasse och Majken · Lasse och Stina · Majken och Stina |
| **Hur många** | två vid samma tangentbord · bara jag (datorn styr den andra) · kompisen sitter vid en annan dator |
| **Vem är du** (bara med en spelare) | *"Den ena var* **du** *, och den andra fick datorn styra"*, en av paret |
| **Kompisen** (bara nätspel) | *"…och* **fick en kod av dig** *"* · *"…och* **hade en kod** *"* · *"…och* **hittades med Snabbspel** *"* (webben) · en Mac i närheten (Macen). Koden visas på sidan som en lapp fastnålad i boken. |
| **Modet** (inte i nätspel, som Lätt läge i dag) | *"lite pirriga"* (lätt läge) · *"modiga som bergtroll"* |

### Bilden

Under texten följer bilden svaren: de valda figurerna står vid grinden. Med en spelare står den som datorn styr lite blekare. Med nätspel står kompisen i ett litet runt fönster högre upp på sidan. Bilden byggs av figurbilder som redan finns, så att Macen inte behöver hålla en ny målad bild.

### Julen

I julnatten får sidan julord, till exempel *"Det var julnatt, och snön låg …"* (`strings_sv_jul.c`).

## Så spelar man tas bort och ges i spelet

| Sida i dag | I stället |
| --- | --- |
| Jakten | Sagan berättas redan på sagosidorna. Fickuret förklaras första gången natten har gått en bit: *"Skynda er, annars kallnar spåret!"* |
| Dalahästar, blommor och ljud | En sak i taget, första gången den händer: första hästen som tas, första blomman, fem sorter |
| Pappa Lasse, Majken | Bana 1-1 blir en övningsbana. Tomtens stopp visar tangenterna för paret som spelar, med de tangenter man har valt (som `menu_expand_keys`). Specialdragen förklaras där de behövs första gången. |
| En eller två, och nätspel | Behövs inte, sagobokssidan frågar |

- Tipsen visas medan man går, utan att spelet stannar, så att 1-1 inte blir seg för den som kan spelet.
- Tipsen visas en gång per jakt och sparas med jakten. En ny jakt får dem igen.
- De kommer från kärnan, så i nätspel syns de på båda datorerna i låst takt.
- **Hjälp när vi fastnar** i Inställningar stänger av eller sätter på dem.
- **Tangentkort i Esc-menyn:** en sida med en spalt per figur i paret, bara knapparna och vad de gör. Där kan man också byta tangenter.

## Steg

1. **Sagobokssidan med paret, antal och vem man är.** Ny skärm i `menu.c`, texter i `strings_sv.c` och `strings_sv_pair.c`, svaren i inställningarna. Ritas i `scene.c` (SDL och Mac) och i `platform/web/index.html`. Titeln krymper.
2. **Raden om den sparade jakten och bonusbanorna**, med Tomtens fråga i marginalen.
3. **Nätspelsraderna** med koden som lapp, Snabbspel på webben och Macar i närheten.
4. **Modet** (lätt läge) och **julorden**.
5. **Bilden** som följer svaren.
6. **Tipsen i spelet**: fickuret, dalahästarna, blommorna och tangenterna vid Tomtens stopp i 1-1.
7. **Tangentkortet** i Esc-menyn, och *Så spelar man* tas bort.
8. **Provspelning och dokumentation**: att raderna får plats i 640×480 på Macen, att nätspelet fungerar mellan webb och Mac, README och `PROVSPELNING.md`.
