# Plan: bilderna från Commons i Midsommarnattens tjuv

Planen säger hur bilderna i `docs/inspiration/` ska användas. Den hör ihop med
[PLAN_VARIATION.md](PLAN_VARIATION.md): det mesta i faserna 2–5 behöver nya figurer, och fas 6
behöver nya bakgrunder. Planen har tre delar, som godkändes i förväg:

1. **Rita egna figurer efter bilderna.** Fotona visar form och rörelse. Figurerna ritas om i
   spelets stil.
2. **Gamla målningar sätter stämningen** för varje område och varje möte, och styr fas 6.
3. **Stämningstavlor per område:** en sida per område med bilderna synliga, så att man kan
   titta på dem innan någon ritar.

Bildreferenser hämtas bara ur de tre filerna:
[fiender.md](../inspiration/fiender.md),
[hinder_och_platser.md](../inspiration/hinder_och_platser.md) och
[vader_ljus_och_mekaniker.md](../inspiration/vader_ljus_och_mekaniker.md).

## Regler för allt bildarbete

- **Ingen har sett bilderna.** Filerna är skrivna efter titlar och beskrivningar. Varje bild
  måste ses innan den används, även som förlaga. Därför kommer stämningstavlorna (del 3) först.
- **Rita, kopiera inte.** Ingen bild spåras av, klistras in eller målas över. Vi tar form,
  pose, rörelse och ljus, och ritar en egen figur med svart konturlinje och platta färger.
- **Spelets stil går före förlagan.** Dalmålning och sagobok: svart tusch, platta färger, få
  detaljer. Ett foto av en grävling blir en grävling i Bauers och Beskows värld, inte ett foto.
- **Ritas två gånger,** som i PLAN_VARIATION.md:
  - **Plattformsfigurer:** SVG i `platform/web/index.html`. `tools/bilder/capture_art.py` gör
    bilderna till `assets/art/`, och `tools/bilder/build_assets.py` gör Mac- och SDL-datan i
    `platform/common/art_data.*`.
    - `capture.html` fångar midsommarens bilder och `capture.html?jul` bara julens
      (`<namn>_jul`, se PLAN_JUL.md). Var och en lägger till sina bilder i `manifest.json`
      och behåller de andra.
    - Verktyget tömmer inte längre `assets/art/` när det startar. Det tar bara bort bilder
      som inte längre fångas, när fångsten är klar.
    - Fångsten skriver om alla bilder, och många skiljer sig då bara i kantutjämningen. När
      bara några bilder är nya behålls de nya filerna, de andra återställs med git, och
      `manifest.json` får bara de nya posterna. Så gjordes Stinas bilder och sagobilderna per
      par (2026-12-12).
    - **Stina** fångas som Lasse och Majken: alla ställningar, krypandet (`stina_crawl0–3`),
      ljudvågen i tre storlekar (`wave0–2`) och panelens ansikten (`face0_*`, `face1_*`).
    - **Sagobilderna** fångas en gång per par: `page<n>` för Lasse + Majken, `page<n>_p1` för
      Lasse + Stina och `page<n>_p2` för Majken + Stina, och julens med `_jul` efter.
      Webbens `pageArt(n, pair)` ritar paret, och `scene.c` väljer bilden efter `str_pair()`.
    - Det som bara ska synas på webben ritas inte med `?capture`, eller ritas så
      genomskinligt (under halv täckning) att `build_assets.py` hoppar över det.
  - **Färdbanornas saker** (skottkärran, bäcken, gruvvagnen) ritas för hand på båda ställena:
    `RIDE_SVG` och tunnelns SVG i `index.html`, och funktioner som `drop_draw` i
    `platform/common/scene.c`.
- **Bakgrunderna** ligger i `assets/backgrounds/<namn>/` (`sky.png` och `l0.png`–`l4.png`).
  I dag finns sex: skymning, midnattsljus, gryning, manskensnatt, bauerdimma och bjorkhage.
  Myren och Berget delar bauerdimma, och bjorkhage används inte av någon bana.

## Del 1: egna figurer efter förlagor

En rad per sak i faserna 2–5 som behöver ny bild. Saker som redan har en bild och bara behöver
en ny pose står med om posen är ny. Saker som inte behöver någon ny bild står sist.

Förkortningar i "Ritas":
- **Web + sprite:** SVG i `index.html`, sedan `capture_art.py` till Mac och SDL.
- **Web + scene.c:** SVG i `index.html` och handritat i `scene.c`.

### Fas 2: färdbanor och möten

#### 2.2 Trollsländan över bäcken (Tjärnen 3-2)

Finns i dag som provisorisk bild (`RIDE_DROP`, ej incheckad). Ska ritas om efter förlagorna.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Dragonfly caught mid-flight over a pond at Parco Nazionale del Pollino.jpg](<https://commons.wikimedia.org/wiki/File:Dragonfly_caught_mid-flight_over_a_pond_at_Parco_Nazionale_del_Pollino.jpg>) | CC BY-SA 4.0 | kroppen i flykt över vatten, höjden över ytan |
| [Migrant hawker dragonfly (Aeshna mixta) male in flight.jpg](<https://commons.wikimedia.org/wiki/File:Migrant_hawker_dragonfly_(Aeshna_mixta)_male_in_flight.jpg>) | CC BY-SA 4.0 | de fyra vingarnas form och ådror, förenklade till två streck |
| [Dragonflies on pond.webm](<https://commons.wikimedia.org/wiki/File:Dragonflies_on_pond.webm>) | CC BY-SA 4.0 | tempot: står still i luften, kastar sig åt sidan |

- **Poser:** svävar (2 vingslag), kastar sig åt sidan, träffad (snurrar ner i vattnet).
- **Ritas:** web + scene.c (sedd framifrån i färdens perspektiv).

#### 2.2 Fladdermusen i gruvan (Berget 5-3)

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [An abandoned mica mine in Haywood County, North Carolina- A pair of eastern small-footed bats (49469791682).jpg](<https://commons.wikimedia.org/wiki/File:An_abandoned_mica_mine_in_Haywood_County,_North_Carolina-_A_pair_of_eastern_small-footed_bats_(49469791682).jpg>) | Public domain | fladdermöss på gruvans vägg, storleken mot stenen |
| [Little brown bat hanging in cave - DPLA - 443e6bf724ebeafa47244eacf310b369.jpg](<https://commons.wikimedia.org/wiki/File:Little_brown_bat_hanging_in_cave_-_DPLA_-_443e6bf724ebeafa47244eacf310b369.jpg>) | CC BY-SA 4.0 | hur den hänger, vingarna hopvikta |
| [XN Myotis daubentonii 157.jpg](<https://commons.wikimedia.org/wiki/File:XN_Myotis_daubentonii_157.jpg>) | CC BY-SA 3.0 / GFDL | öronen och vingens fingrar |

- **Poser:** hänger i taket, släpper och flyger (2 vingslag), träffad.
- **Ritas:** web + scene.c.

#### 2.2 Det som kommer uppifrån över skottkärran (Trädgården 1-2)

PLAN_VARIATION.md säger grenar. Den provisoriska bilden i `scene.c` är en skata. Välj en
(se frågorna sist). Blir det skatan, ritas hon efter samma förlagor som skatorna i fas 3.

- **Gren:** ingen ny förlaga behövs. `RIDE_BRANCH` finns redan och kan hänga från ovan.
- **Skata:** se fas 3. Poser: flyger lågt (2 vingslag), dyker, träffad.
- **Ritas:** web + scene.c.

#### 2.3 Räven bredvid skottkärran (Trädgården 1-2)

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [En Räv på jakt.jpg](<https://commons.wikimedia.org/wiki/File:En_Räv_på_jakt.jpg>) | CC BY-SA 4.0 | den smygande, låga posen |
| [Red Fox 2012.jpg](<https://commons.wikimedia.org/wiki/File:Red_Fox_2012.jpg>) | CC BY 2.0 | helkroppen i svensk sommar, pälsens färger |
| [Common foxes in the snow.jpg](<https://commons.wikimedia.org/wiki/File:Common_foxes_in_the_snow.jpg>) | Public domain | hur en målare förenklar räven, svansen och nosen |

- **Poser:** springer (3–4 bilder), närmare (samma bild större), hugger efter ljudet, faller
  efter. I färden syns han snett bakifrån vid sidan av vägen.
- **Ritas:** web + scene.c.

#### 2.3 Näcken under ytan (Tjärnen 3-2)

Näcken finns redan (`nack_*`). Det nya är att han syns under vattnet och kommer ikapp.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Theodor Kittelsen - Nøkken, 1887-92 (The Water Sprite).jpg](<https://commons.wikimedia.org/wiki/File:Theodor_Kittelsen_-_Nøkken,_1887-92_(The_Water_Sprite).jpg>) | Public domain | bara ögon och en mörk form i vattnet |
| [Ernst Josephsson - The Water Sprite - Google Art Project.jpg](<https://commons.wikimedia.org/wiki/File:Ernst_Josephsson_-_The_Water_Sprite_-_Google_Art_Project.jpg>) | Public domain | huvudet och fiolen när han stiger upp |

- **Poser:** skugga med två ögon under ytan (2 bilder, vågor), stiger upp, griper efter ljudet,
  sjunker tillbaka.
- **Ritas:** web + scene.c.

#### 2.3 Vittran på eget spår i gruvan (Berget 5-3)

Vittran finns redan. Det nya är en egen liten vagn och en åkpose.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [20260210 Grubenhunt und Holzschienen aus Siebenbürgen (1700) Deutsches Technikmuseum Berlin anagoria.jpg](<https://commons.wikimedia.org/wiki/File:20260210_Grubenhunt_und_Holzschienen_aus_Siebenbürgen_(1700)_Deutsches_Technikmuseum_Berlin_anagoria.jpg>) | CC BY 3.0 / GFDL | en liten gruvvagn av trä på träräls |
| [Praetorius(1668)-p0000-02Bergmännerlein Wichtelin Unter-Irrdische.jpg](<https://commons.wikimedia.org/wiki/File:Praetorius(1668)-p0000-02Bergmännerlein_Wichtelin_Unter-Irrdische.jpg>) | Public domain | hur gamla bilder visar små bergsväsen i arbete |

- **Poser:** åker (2 bilder, gungar), lutar sig ut och griper, faller av.
- **Ritas:** web + scene.c.

#### 2.4 Det falska skogsrået (Skogen 2-3)

Skogsrået finns redan (`rade_*`). Det nya är en kopia som avslöjas.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Skogsrået Bauer.png](<https://commons.wikimedia.org/wiki/File:Skogsrået_Bauer.png>) | Public domain | gestalten och håret, som vår nuvarande bild |
| [Huldra-Theodor Kittelsen.jpg](<https://commons.wikimedia.org/wiki/File:Huldra-Theodor_Kittelsen.jpg>) | Public domain | hur hon smälter in i skogen: det falska rået kan vara mer träd än kvinna |

- **Poser:** delar sig i två (övergång, 2–3 bilder), den falska med samma poser som den äkta
  men en avvikande detalj, avslöjad (blir bark och mossa), försvinner.
- **Ritas:** web + sprite.

#### 2.5 Näcken drar ner näckrosbladen (Tjärnen 3-3)

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Ernst Josephsson - The Water Sprite - Google Art Project.jpg](<https://commons.wikimedia.org/wiki/File:Ernst_Josephsson_-_The_Water_Sprite_-_Google_Art_Project.jpg>) | Public domain | stråkarmen och kroppen i takt med fiolen |
| [Nøkken (The Water Sprite)](https://commons.wikimedia.org/wiki/File:Theodor_Kittelsen_-_The_Water_Sprite_-_NG.M.00863_-_National_Museum_of_Art,_Architecture_and_Design.jpg) | Public domain, PDM, CC BY 4.0 | händer som når upp ur mörkt vatten mellan näckrosor |

- **Poser:** spelar (finns), sträcker en hand under ett blad, drar ner (2 bilder).
- **Ritas:** web + sprite.

#### 2.5 Grodkören hos Näcken (Tjärnen 3-3)

Grodan finns redan (`groda`). Kören behöver en sjungande pose.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Teichfrosch, Pelophylax esculentus, mit Schallblasen 1.JPG](<https://commons.wikimedia.org/wiki/File:Teichfrosch,_Pelophylax_esculentus,_mit_Schallblasen_1.JPG>) | CC BY-SA 2.5 | ljudblåsorna på sidan av huvudet |
| [RanaArvalisBlueMaleGroup.jpg](<https://commons.wikimedia.org/wiki/File:RanaArvalisBlueMaleGroup.jpg>) | CC BY-SA 3.0 | en grupp grodor i vass, hur de står i förhållande till varandra |
| [Froggy Frenzy - geograph.org.uk - 711124.jpg](<https://commons.wikimedia.org/wiki/File:Froggy_Frenzy_-_geograph.org.uk_-_711124.jpg>) | CC BY-SA 2.0 | myllret, för hur många som ryms på ett blad |

- **Poser:** sjunger (blåsan upp och ner, 2 bilder), skräms bort (hopp), tyst.
- **Ritas:** web + sprite.

#### 2.5 Vittran som hjälper trollet (Berget 5-2)

Vittran finns redan. Ny pose: skjuter en sten, och flyr.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Humpe 1 by John Bauer 1912.jpg](<https://commons.wikimedia.org/wiki/File:Humpe_1_by_John_Bauer_1912.jpg>) | Public domain | den knubbiga, lite tafatta kroppen |
| [Broder Martin by John Bauer 1913.jpg](<https://commons.wikimedia.org/wiki/File:Broder_Martin_by_John_Bauer_1913.jpg>) | Public domain | den dämpade jordpaletten |

- **Poser:** skjuter (2 bilder), jagas bort, gömmer sig.
- **Ritas:** web + sprite.

#### 2.5 Trollet med två stenblock (Berget 5-2)

Trollet och stenblocket finns redan (`troll_*`, `boulder*`). Bara en ny pose.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [John Bauer - The Princess and the Trolls - Google Art Project.jpg](<https://commons.wikimedia.org/wiki/File:John_Bauer_-_The_Princess_and_the_Trolls_-_Google_Art_Project.jpg>) | Public domain | proportionerna, de långa armarna |
| [Theodor Kittelsen - Skogtroll, 1906 (Forest Troll).jpg](<https://commons.wikimedia.org/wiki/File:Theodor_Kittelsen_-_Skogtroll,_1906_(Forest_Troll).jpg>) | Public domain | tyngden i kroppen när han lutar sig framåt |

- **Poser:** rullar med båda händerna (2 bilder).
- **Ritas:** web + sprite.

### Fas 3: nya fiender och hinder

#### Grävlingen (Trädgården)

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [European badger (Meles meles taxus) Drenthe.jpg](<https://commons.wikimedia.org/wiki/File:European_badger_(Meles_meles_taxus)_Drenthe.jpg>) | CC BY-SA 4.0 | helkroppen, huvudets svartvita rand, klorna |
| [European badger (Meles meles) digging for food.webm](<https://commons.wikimedia.org/wiki/File:European_badger_(Meles_meles)_digging_for_food.webm>) | CC BY 3.0 | hur han gräver: framtassarna, jorden som flyger |
| [Badger business - geograph.org.uk - 1058521.jpg](<https://commons.wikimedia.org/wiki/File:Badger_business_-_geograph.org.uk_-_1058521.jpg>) | CC BY-SA 2.0 | hålen och jordhögarna han lämnar |

- **Poser:** går (4 bilder), gräver (2), skrämd och flyr. Dessutom hålet i marken: öppet,
  igenfyllt efter magplask.
- **Ritas:** web + sprite. Hålet blir en ny kartbit.

#### Ugglan (Skogen)

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Tawny Owl in Flight.jpg](<https://commons.wikimedia.org/wiki/File:Tawny_Owl_in_Flight.jpg>) | CC BY-SA 4.0 | silhuetten med utbredda vingar, för dyket |
| [Ural owl (Strix uralensis) in Kõrvemaa, Estonia (March 2022).jpg](<https://commons.wikimedia.org/wiki/File:Ural_owl_(Strix_uralensis)_in_Kõrvemaa,_Estonia_(March_2022).jpg>) | CC BY-SA 4.0 | den runda, ljusa ansiktsskivan och barrskogen omkring |
| [Tawny owl at night (42511916510).jpg](<https://commons.wikimedia.org/wiki/File:Tawny_owl_at_night_(42511916510).jpg>) | CC BY-SA 2.0 | ögonen som lyser i mörkret, innan hon syns |

- **Poser:** sitter på en gren (ögon som blinkar), dyker (2), vänder upp igen, träffad.
- **Ritas:** web + sprite.

#### Dimman (Tjärnen)

Ingen figur, utan ett lager som döljer plattformar utanför ljuset.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Dimma över sjö](https://commons.wikimedia.org/wiki/File:Dimma_%C3%B6ver_sj%C3%B6.jpg) | CC BY-SA 4.0 | hur dimman ligger i lager över vattnet |
| [Ferdinand von Wright – Landscape in Morning Fog](https://commons.wikimedia.org/wiki/File:Ferdinand_von_Wright_-_Landscape_in_Morning_Fog_-_A_I_60_-_Finnish_National_Gallery.jpg) | Public domain, PDM, CC0 | hur dimma målas med två eller tre tonade lager |

- **Delar:** dimbank (2–3 lager som glider), plattform halvsynlig och synlig, kanten där
  lyktans ljus slutar.
- **Ritas:** web (SVG med genomskinlighet) + scene.c (få pixlar, som vädret i fas 6).

#### Gungflyn (Myren, och ritten 4-2 i fas 4)

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Gungfly-09638.jpg](<https://commons.wikimedia.org/wiki/File:Gungfly-09638.jpg>) | CC BY-SA 4.0 | vitmossans färg och kanten mot vattnet |
| [Mossaträsk-Stormyran-07388.jpg](<https://commons.wikimedia.org/wiki/File:Mossaträsk-Stormyran-07388.jpg>) | CC BY-SA 4.0 | mönstret av flarkar och strängar, för hur plattformarna ligger |

- **Poser:** torr, sjunker (3 steg), under vatten, ringar på ytan.
- **Ritas:** web + sprite.

#### Vättarna (Berget)

Stenväsen som rullar ihop sig. Vättar och vittror är lika; de nya ska skilja sig tydligt från
vittran som redan finns.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Praetorius(1668)-p0000-02Bergmännerlein Wichtelin Unter-Irrdische.jpg](<https://commons.wikimedia.org/wiki/File:Praetorius(1668)-p0000-02Bergmännerlein_Wichtelin_Unter-Irrdische.jpg>) | Public domain | små bergsgubbar, den folkliga formen |
| [John Bauer - Troll på lur (Troll hiding behind cliffs).jpg](<https://commons.wikimedia.org/wiki/File:John_Bauer_-_Troll_på_lur_(Troll_hiding_behind_cliffs).jpg>) | Public domain | hur en figur ser ut som sten tills den rör sig |
| [Blockfält.jpg](<https://commons.wikimedia.org/wiki/File:Blockfält.jpg>) | CC BY-SA 4.0 | stenens kanter och färg när vätten är ihoprullad |

- **Poser:** går (3), rullar ihop sig (2), rullar (2), öppnad efter magplask, flyr.
- **Ritas:** web + sprite.

#### Skatorna (Kullen, och jakterna i fas 4)

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Pica pica NBII.jpg](<https://commons.wikimedia.org/wiki/File:Pica_pica_NBII.jpg>) | Public domain | skata med något i näbben: posen när hon bär blomman |
| [Pica pica in flight.jpg](<https://commons.wikimedia.org/wiki/File:Pica_pica_in_flight.jpg>) | CC0 | den svartvita vingen i flykt |
| [Compans - Pica pica in flight.jpg](<https://commons.wikimedia.org/wiki/File:Compans_-_Pica_pica_in_flight.jpg>) | CC BY-SA 3.0 | sidoprofilen och den långa stjärten |

- **Poser:** flyger (2), dyker och snor, flyger med blomma (2), träffad och tappar blomman,
  sitter i boet.
- **Ritas:** web + sprite. I skottkärran (fas 2) också i scene.c.

#### Mosslurvens mossbollar som blir mattor (alla plattformsbanor)

Mossbollen finns redan (`mossball`). Det nya är att den plattas ut och gungar.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Kronskogen, mossiga stenar.JPG](<https://commons.wikimedia.org/wiki/File:Kronskogen,_mossiga_stenar.JPG>) | CC BY-SA 4.0 | runda mossklot, färgen på mossan |
| [Magnus von Wright - Landscape Study, Mossy Rocks at Roadside - A I 35-4 - Finnish National Gallery.jpg](<https://commons.wikimedia.org/wiki/File:Magnus_von_Wright_-_Landscape_Study,_Mossy_Rocks_at_Roadside_-_A_I_35-4_-_Finnish_National_Gallery.jpg>) | Public domain | hur mossa målas förenklat med få fläckar |

- **Poser:** boll i luften, landar, plattas ut (2), matta som gungar (2).
- **Ritas:** web + sprite.

#### Snubbeltrådarna (alla plattformsbanor)

Ingen bra förlaga. Filen säger det själv. Se "Saknar förlaga" nedan.

- **Poser:** spänd, skjuten av (slaknar), utlöst (Mosslurven får signal).
- **Ritas:** web + sprite.

### Fas 4: jakter, glidflykt och ritt

#### Busken som Lasse trycker undan (jakterna 1-3 och 6-2)

Ingen förlaga. Se "Saknar förlaga".

- **Poser:** stilla, böjd åt sidan, slår tillbaka.
- **Ritas:** web + sprite.

#### Fallvindarna (glidflykten 2-2)

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Oaks and Scots Pine, bending in the wind](https://commons.wikimedia.org/wiki/File:Oaks_and_Scots_Pine,_bending_in_the_wind_-_geograph.org.uk_-_6483467.jpg) | CC BY-SA 2.0 | hur kronorna lägger sig åt ett håll |
| [Wind-shaped spruce beside the Skyline Trail in fog](https://commons.wikimedia.org/wiki/File:Wind-shaped_spruce_beside_the_Skyline_Trail_in_fog,_looking_along_the_path,_Cape_Breton_Highlands_National_Park,_Nova_Scotia.jpg) | CC0 | den lutande grantoppen som siluett |
| [Elm seeds blowing in the wind](https://commons.wikimedia.org/wiki/File:Elm_seeds_blowing_in_the_wind.jpg) | CC0 | frön och barr som visar vindens riktning |

- **Delar:** vindstreck som går nedåt (2–3 bilder), grantoppar som böjs, barr i luften.
- **Ritas:** web + scene.c.

#### Fåglarna att landa på (glidflykten 2-2)

Ingen bra förlaga för en stor fågel som glider med ryggen platt. Råkorna nedan visar bara
vingpositioner. Se "Saknar förlaga".

#### Kråkflocken i formation (glidflykten 2-2)

Kråkan finns redan (`kraka`). Det nya är flocken och hur den splittras.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Kaja (Coloeus monedula) Råka (Corvus frugilegus) - Ystad 2022.jpg](<https://commons.wikimedia.org/wiki/File:Kaja_(Coloeus_monedula)_Råka_(Corvus_frugilegus)_-_Ystad_2022.jpg>) | CC BY 3.0 | formationerna |
| [Rooks in flight.jpg](<https://commons.wikimedia.org/wiki/File:Rooks_in_flight.jpg>) | CC BY-SA 4.0 | enskilda vingpositioner |
| [Råka (Corvus frugilegus) - Ystad-2016.jpg](<https://commons.wikimedia.org/wiki/File:Råka_(Corvus_frugilegus)_-_Ystad-2016.jpg>) | CC BY 3.0 | flocken som en tät silhuett i skymning |

- **Poser:** flyger (3 vingpositioner, ny), skrämd och splittrad. Formationen är kod, inte bild.
- **Ritas:** web + sprite.

#### Bäckahästen skenar (ritten 4-2)

Hästen finns redan (`horse*`, med `horse_run` och `horse_rear`). Det nya är skenet och tyglarna.

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Theodor Kittelsen - Nøkken som hvit hest.jpg](<https://commons.wikimedia.org/wiki/File:Theodor_Kittelsen_-_Nøkken_som_hvit_hest.jpg>) | Public domain | den vita hästen i mörker, det vilda i blicken och manen |

- **Poser:** skenar (3, huvudet högt och vitögat), lugnas (huvudet sänks), tyglar som spänns.
- **Ritas:** web + sprite.

### Fas 5: bonusbanorna

Det mesta här använder bilder som finns. Två saker behöver något nytt.

| Bonusbana | Vad som ritas | Förlaga |
|---|---|---|
| Kring midsommarstången | ett märke på kransarna som visar ordningen | [Midsommarkransar.jpg](<https://commons.wikimedia.org/wiki/File:Midsommarkransar.jpg>) (CC BY 2.0): blommornas färger, en färg per krans |
| Bland de stulna sakerna | Tomtens katt med ett smultron i munnen, en springpose | ingen i filerna; katten finns (`katt`) |

### Gemensamt: samarbetsställen

#### Gungbrädan

| Förlaga | Licens | Vad vi tar |
|---|---|---|
| [Kiwarrak Mountain Bike Park seesaw.jpg](<https://commons.wikimedia.org/wiki/File:Kiwarrak_Mountain_Bike_Park_seesaw.jpg>) | CC0 | en enkel vippa av plankor |
| [Holzwippe am Spielplatz.jpg](<https://commons.wikimedia.org/wiki/File:Holzwippe_am_Spielplatz.jpg>) | CC BY-SA 4.0 | mittstödet och proportionerna |

- **Poser:** vänster nere, mitten, höger nere. Görs råare och äldre än förlagorna.
- **Ritas:** web + sprite.

### Behöver ingen ny bild

- **2.1 Färdbanorna kostar:** ljudet som ligger i en annan fil finns (`sound`).
- **2.5 Lyktgubbarna byter riktning:** bara kod.
- **4.1 Övre och nedre väg i jakterna:** vanliga plattformar.
- **5 Grantopparna, näckrosdansen, irrblossens smultron, stentrappan:** smultron, blad,
  irrbloss och stenar finns. Takten visas med ljus eller blinkning i koden.

### Saknar förlaga

| Sak | Fas | Vad som saknas | Förslag |
|---|---|---|---|
| Snubbeltrådarna | 3 | rötter eller ris över en stig | söka på Commons efter "roots across path" eller rita fritt efter [Hypholoma on moss 01.jpg](<https://commons.wikimedia.org/wiki/File:Hypholoma_on_moss_01.jpg>) |
| Busken i jakterna | 4.1 | en tät buske, gärna en en eller ett nyponsnår | ny sökning |
| Fåglarna att landa på | 4.3 | en stor fågel som glider, sedd från sidan | ny sökning (trana, gråhäger, örn), eller låta det bli kråkor |
| Vättarnas rullning | 3 | ett djur som rullar ihop sig | ny sökning (gråsugga, igelkott) |
| Tomtens katt | 5 | katt som springer med något i munnen | ny sökning, eller rita från den katt som finns |
| Räven i färden | 2.3 | räv som springer, sedd snett bakifrån | förlagorna visar bara stående och smygande räv; ny sökning efter rörelse |

## Del 2: målningar som stämningsnyckel

Varje område och varje möte får en eller två gamla målningar som nyckel för färg och ljus.
Bara verk som filerna anger som public domain är med. Ingen målning används i spelet; vi tar
palett, ljus och komposition.

Färgerna nedan bygger på vad målningarna är kända för. De ska kontrolleras när bilderna har
setts (del 3), och då skrivs de om till färgkoder.

### Områdena

| Område | Nyckel | Vad vi tar |
|---|---|---|
| Trädgården | [Anders Zorn - Morastuga med kulla och hässja 1877.jpg](<https://commons.wikimedia.org/wiki/File:Anders_Zorn_-_Morastuga_med_kulla_och_hässja_1877.jpg>) | **Palett:** falurött, gräsgrönt, ljust trä. **Komposition:** stugan och hässjan som två höga former mot låg mark. |
| | [Bruno Liljefors - Autumn landscape with roundpole fence 1923.jpg](<https://commons.wikimedia.org/wiki/File:Bruno_Liljefors_-_Autumn_landscape_with_roundpole_fence_1923.jpg>) | **Komposition:** gärdesgården som en linje genom landskapet, bra för ett lager som löper längs hela banan. |
| | [Richard Bergh – Nordisk sommarkväll](https://commons.wikimedia.org/wiki/File:Bergh_Richard_Nordic_Summer_Evening.jpg) | **Ljus:** det bleka blå kvällsljuset, för skymningen. |
| Skogen | [Tomtebobarnen, färgplansch](https://commons.wikimedia.org/wiki/File:Elsa_Beskow_-_Tomtebobarnen,_f%C3%A4rgplansch_till_3-e_uppslaget_-_Google_Art_Project.jpg) | **Palett och skala:** mossa, svamp och blåbär sedda nerifrån. Förgrundslagret. |
| | [Broder Martin by John Bauer 1913.jpg](<https://commons.wikimedia.org/wiki/File:Broder_Martin_by_John_Bauer_1913.jpg>) | **Ljus:** skogsmörker med dämpad jordpalett och lite gyllene ljus mellan stammarna. |
| | [Magnus von Wright - Landscape Study, Mossy Rocks at Roadside - A I 35-4 - Finnish National Gallery.jpg](<https://commons.wikimedia.org/wiki/File:Magnus_von_Wright_-_Landscape_Study,_Mossy_Rocks_at_Roadside_-_A_I_35-4_-_Finnish_National_Gallery.jpg>) | **Form:** stenblock och mossa målade med få fläckar, för gammelskogens mark. |
| Tjärnen | [Prinsessan Tuvstarr skådar ned i tjärnens mörka vatten](https://commons.wikimedia.org/wiki/File:John_Bauer_-_Princess_Tuvstarr_gazing_down_into_the_dark_waters_of_the_forest_tarn._-_Google_Art_Project.jpg) | **Palett och ljus:** svart vatten, mörkgröna granar, ett gåtfullt ljus på stranden. **Komposition:** vattnet nederst, skogen som en vägg. |
| | [Ferdinand von Wright – Landscape in Morning Fog](https://commons.wikimedia.org/wiki/File:Ferdinand_von_Wright_-_Landscape_in_Morning_Fog_-_A_I_60_-_Finnish_National_Gallery.jpg) | **Ljus:** dimman i tonade lager, för dimman i fas 3 och vädret i fas 6. |
| Myren | [Otto Hesselbom – Summer Night. Study](https://commons.wikimedia.org/wiki/File:Hesselbom_-_Summer_Night._Study.jpg) | **Komposition:** stora, enkla färgfält. Lätt att dela i lager. |
| | [Arnold Böcklin - Das Irrlicht -1882.jpeg](<https://commons.wikimedia.org/wiki/File:Arnold_Böcklin_-_Das_Irrlicht_-1882.jpeg>) | **Ljus:** ett ensamt ljus som glöder i mörkt landskap. Irrblosset långt bort i bakgrunden. |
| Berget | [När kvällen kom, smögo sig trollmor och pojken ut ur berget](https://commons.wikimedia.org/wiki/File:N%C3%A4r_kv%C3%A4llen_kom,_sm%C3%B6go_sig_trollmor_och_pojken_ut_ur_berget._Trollkittlen_hade_de_emellan_sig_p%C3%A5_en_st%C3%A5ng.jpg) | **Ljus:** skymning vid bergets fot. **Palett:** grå sten, mossa, varmt ljus inifrån berget. |
| | [Tomten – titelsida 1881](https://commons.wikimedia.org/wiki/File:Tomten_-_Title_page_1881.jpg) | **Ljus:** nattljus och stjärnor över en kall yta, för himlen ovanför hällarna. |
| Kullen | [Midsommardans av Anders Zorn 1897.jpg](<https://commons.wikimedia.org/wiki/File:Midsommardans_av_Anders_Zorn_1897.jpg>) | **Ljus:** den ljusa natten, blågrön himmel, ljusa kläder som lyser. Övergången mot gryning. |
| | [Prins Eugen – A Summer Night at Tyresö](https://commons.wikimedia.org/wiki/File:Prins_Eugen_-_A_Summer_Night_at_Tyres%C3%B6_-_Google_Art_Project.jpg) | **Komposition:** mörka siluetter mot ljus himmel. Mosslurvens bo som siluett på kullen. |

*Lucka:* ingen gammal målning av en gryning finns i filerna. Kullen får Zorn och Prins Eugen
för natten och fotona i del 3 för solen som stiger.

### Mötena

| Möte | Nyckel | Vad vi tar |
|---|---|---|
| Skogsrået (2-3) | [Skogsrået Bauer.png](<https://commons.wikimedia.org/wiki/File:Skogsrået_Bauer.png>) | **Väsendet:** ljus gestalt mot mörka stammar, hår som flyter ihop med mossan. **Ljus:** hon är det ljusaste i bilden. |
| | [Huldra-Theodor Kittelsen.jpg](<https://commons.wikimedia.org/wiki/File:Huldra-Theodor_Kittelsen.jpg>) | **Väsendet:** hur hon smälter in i landskapet. Styr den falska av de två i fas 2. |
| Näcken (3-3) | [Ernst Josephsson - The Water Sprite - Google Art Project.jpg](<https://commons.wikimedia.org/wiki/File:Ernst_Josephsson_-_The_Water_Sprite_-_Google_Art_Project.jpg>) | **Väsendet:** naken figur med fiol vid forsen. **Palett:** vatten i grönt och vitt, varm hud. |
| | [Nøkken (The Water Sprite)](https://commons.wikimedia.org/wiki/File:Theodor_Kittelsen_-_The_Water_Sprite_-_NG.M.00863_-_National_Museum_of_Art,_Architecture_and_Design.jpg) | **Ljus:** bara ögonen lyser i svart vatten med näckrosor. Början av mötet, innan han stiger upp. |
| Lyktgubbarna (4-3) | [Will-o-the-wisp and snake by Hermann Hendrich 1823.jpg](<https://commons.wikimedia.org/wiki/File:Will-o-the-wisp_and_snake_by_Hermann_Hendrich_1823.jpg>) | **Väsendet:** irrblosset som en gestalt i sumpmark. **Ljus:** kallt ljus nerifrån. |
| | [The Story Without an End – The Child sees the Will o’ the Wisps](https://commons.wikimedia.org/wiki/File:The_Story_Without_an_End_-_The_Child_sees_the_Will_o%E2%80%99_the_Wisps.jpg) | **Ton:** sagobok, ett barn som ser ljusen. Hur Majken och Lasse står i bilden. |
| Bergtrollet (5-2) | [John Bauer - The Princess and the Trolls - Google Art Project.jpg](<https://commons.wikimedia.org/wiki/File:John_Bauer_-_The_Princess_and_the_Trolls_-_Google_Art_Project.jpg>) | **Väsendet:** trollets storlek mot människan. **Palett:** brunt, mossgrönt, guld. |
| | [John Bauer - Troll på lur (Troll hiding behind cliffs).jpg](<https://commons.wikimedia.org/wiki/File:John_Bauer_-_Troll_på_lur_(Troll_hiding_behind_cliffs).jpg>) | **Komposition:** trollet som en del av berget. Han kan synas i bakgrunden innan mötet. |
| Finalen (6-3) | [Midsommardans av Anders Zorn 1897.jpg](<https://commons.wikimedia.org/wiki/File:Midsommardans_av_Anders_Zorn_1897.jpg>) | **Ljus:** natten som går mot morgon, dansen. |
| | [Kurbits 1799 (Ålderstrappan)](https://commons.wikimedia.org/wiki/File:Kurbits_1799.jpg) | **Form:** kurbitsrankor och ordningen i en dalmålning, för ramen kring slutet och Mosslurvens bo. |

### Så styr nycklarna fas 6

Nycklarna blir först ett **färgblad** per område: himmel, tre till fem lagerfärger, ljusets
färg och konturfärgen. Bladet läggs i stämningstavlan (del 3). Sedan ritas lagren.

| Område | Himmel | Bortre lager | Mellanlager | Närmaste lager | Förgrund (ny) | Byte halvvägs |
|---|---|---|---|---|---|---|
| Trädgården | Bergh: blek blå skymning | björkhage, midsommarstången på håll | röd stuga, hässjor (Zorn) | gärdesgård (Liljefors) | högt gräs, blommor | 1-1: gården → ängen. 1-3: ängen → björkhagen (`bjorkhage` finns) |
| Skogen | ljus natt mellan stammarna | granar i rader | stenblock, omkullfallna träd | myrstackar, stubbar | mossa och blåbärsris (Beskow) | 2-1: granskog → gammelskog med glänta |
| Tjärnen | mörk, månen | skog som vägg, berget som speglar sig | stranden | vass | vass och näckrosblad | 3-1: skogsstigen → stranden |
| Myren | stora färgfält (Hesselbom) | skogsbryn långt bort, ett irrbloss | döda tallar | tuvor, gölar som glänser | ängsull, starr | 4-1: skogsbrynet → öppen myr |
| Berget | stjärnor (Nyström) | klippväggar i lager | gruvlavar, klockstapeln | hällar, räls | ingen: spelarna behöver se kanterna | 5-1: hällarna i det fria → ravinen |
| Kullen | natt → gryning (Zorn, Prins Eugen) | kullar i dimma | Mosslurvens bo som siluett | fåglar som vaknar | daggigt gräs | 6-1 och 6-2: himlen ljusnar längs banan |

Regler för lagren:
- **Himlen** bär ljuset. Den är det enda lagret som byter färg om natten går mot morgon.
- **Förgrunden** ligger längst ner i bilden, rör sig snabbare än banan och är halvgenomskinlig
  där spelarna kan stå bakom den. Berget får ingen förgrund.
- **Byte halvvägs** (`background_at`): webben tonar över, Mac byter hårt. Bytet läggs där banan
  har en naturlig gräns: en grind, ett skogsbryn, en strand.
- **Konturen** är svart tusch på figurerna, men lagren längre bort får mjukare och ljusare
  kontur, så att figurerna syns först.

## Del 3: stämningstavlor per område

En markdown-sida per område i `docs/inspiration/tavlor/`, med bilderna synliga. Tavlan är till
för att titta, välja och kassera innan någon ritar.

### Leveransen

- Filer: `tradgarden.md`, `skogen.md`, `tjarnen.md`, `myren.md`, `berget.md`, `kullen.md`.
- Varje sida har tre avsnitt: **Landskap**, **Ljus och väder**, **Figurer**. Tre eller fyra
  bilder i varje.
- Varje bild visas som miniatyr och länkar till filsidan:
  `[![Titel](https://commons.wikimedia.org/wiki/Special:FilePath/<Fil>?width=400)](<filsidan>)`.
  `<Fil>` är filnamnet utan `File:`, med understreck för mellanslag.
- Under varje bild: upphovsperson, licens och en rad om vad vi tar.
- Sist på sidan: **färgbladet** (del 2) och en rad per bild med **behåll** eller **kassera**.
- Videor (`.webm`) visas inte som miniatyr. De länkas bara.
- Inga bilder laddas ner och inga läggs i repot.

### Vem granskar

1. **Du tittar först.** Ingen har sett bilderna. Du öppnar varje tavla och kollar att
   bilden visar det titeln säger, att den håller kvalitet och att inga personer känns igen.
   Du skriver behåll eller kassera.
2. Därefter läses licensen på filsidan igen för de bilder som behålls.
3. Först sedan ritas något efter dem. En kasserad bild ersätts ur filerna eller av en ny sökning.

### Trädgården

| Avsnitt | Bilder |
|---|---|
| Landskap | [Gärdesgård i Storängen naturreservat.jpg](<https://commons.wikimedia.org/wiki/File:Gärdesgård_i_Storängen_naturreservat.jpg>), [Duvemåla 07.JPG](<https://commons.wikimedia.org/wiki/File:Duvemåla_07.JPG>), [Roundpole gate and fence with timber house in the background, Skansen, Stockholm, Sweden julesvernex2.jpg](<https://commons.wikimedia.org/wiki/File:Roundpole_gate_and_fence_with_timber_house_in_the_background,_Skansen,_Stockholm,_Sweden_julesvernex2.jpg>), [Hässja 2015.jpg](<https://commons.wikimedia.org/wiki/File:Hässja_2015.jpg>) |
| Ljus och väder | [Richard Bergh – Nordisk sommarkväll](https://commons.wikimedia.org/wiki/File:Bergh_Richard_Nordic_Summer_Evening.jpg), [Anders Zorn - Morastuga med kulla och hässja 1877.jpg](<https://commons.wikimedia.org/wiki/File:Anders_Zorn_-_Morastuga_med_kulla_och_hässja_1877.jpg>), [Bruno Liljefors - Autumn landscape with roundpole fence 1923.jpg](<https://commons.wikimedia.org/wiki/File:Bruno_Liljefors_-_Autumn_landscape_with_roundpole_fence_1923.jpg>), [Windy meadow](https://commons.wikimedia.org/wiki/File:Windy_meadow.jpg) |
| Figurer | [European badger (Meles meles).png](<https://commons.wikimedia.org/wiki/File:European_badger_(Meles_meles).png>), [European badger (Meles meles taxus) Drenthe.jpg](<https://commons.wikimedia.org/wiki/File:European_badger_(Meles_meles_taxus)_Drenthe.jpg>), [En Räv på jakt.jpg](<https://commons.wikimedia.org/wiki/File:En_Räv_på_jakt.jpg>), [Wooden wheelbarrow.jpg](<https://commons.wikimedia.org/wiki/File:Wooden_wheelbarrow.jpg>) |

### Skogen

| Avsnitt | Bilder |
|---|---|
| Landskap | [Kronskogen, mossiga stenar.JPG](<https://commons.wikimedia.org/wiki/File:Kronskogen,_mossiga_stenar.JPG>), [Mossiga stenar Stenshuvud.jpg](<https://commons.wikimedia.org/wiki/File:Mossiga_stenar_Stenshuvud.jpg>), [Hypholoma on moss 01.jpg](<https://commons.wikimedia.org/wiki/File:Hypholoma_on_moss_01.jpg>), [Skogsbäck i Tyresta Naturreservat i närheten av Gudö, Haninge kommun.jpg](<https://commons.wikimedia.org/wiki/File:Skogsbäck_i_Tyresta_Naturreservat_i_närheten_av_Gudö,_Haninge_kommun.jpg>) |
| Ljus och väder | [Oaks and Scots Pine, bending in the wind](https://commons.wikimedia.org/wiki/File:Oaks_and_Scots_Pine,_bending_in_the_wind_-_geograph.org.uk_-_6483467.jpg), [Wind-shaped spruce beside the Skyline Trail in fog](https://commons.wikimedia.org/wiki/File:Wind-shaped_spruce_beside_the_Skyline_Trail_in_fog,_looking_along_the_path,_Cape_Breton_Highlands_National_Park,_Nova_Scotia.jpg), [Broder Martin by John Bauer 1913.jpg](<https://commons.wikimedia.org/wiki/File:Broder_Martin_by_John_Bauer_1913.jpg>), [Tomtebobarnen, färgplansch](https://commons.wikimedia.org/wiki/File:Elsa_Beskow_-_Tomtebobarnen,_f%C3%A4rgplansch_till_3-e_uppslaget_-_Google_Art_Project.jpg) |
| Figurer | [Tawny Owl in Flight.jpg](<https://commons.wikimedia.org/wiki/File:Tawny_Owl_in_Flight.jpg>), [Ural owl (Strix uralensis) in Kõrvemaa, Estonia (March 2022).jpg](<https://commons.wikimedia.org/wiki/File:Ural_owl_(Strix_uralensis)_in_Kõrvemaa,_Estonia_(March_2022).jpg>), [Skogsrået Bauer.png](<https://commons.wikimedia.org/wiki/File:Skogsrået_Bauer.png>), [Huldra-Theodor Kittelsen.jpg](<https://commons.wikimedia.org/wiki/File:Huldra-Theodor_Kittelsen.jpg>) |

### Tjärnen

| Avsnitt | Bilder |
|---|---|
| Landskap | [Fagertärn, Tiveden](https://commons.wikimedia.org/wiki/File:Fagert%C3%A4rn_Tiveden.jpg), [Nymphaea alba, Stora Idgölen](https://commons.wikimedia.org/wiki/File:Nymphaea_alba_Stora_Idg%C3%B6len.jpg), [Rapid of the Fyris river in Uppsala.jpg](<https://commons.wikimedia.org/wiki/File:Rapid_of_the_Fyris_river_in_Uppsala.jpg>), [Young girls on a footbridge, Sweden (10205321786).jpg](<https://commons.wikimedia.org/wiki/File:Young_girls_on_a_footbridge,_Sweden_(10205321786).jpg>) |
| Ljus och väder | [Dimma över sjö](https://commons.wikimedia.org/wiki/File:Dimma_%C3%B6ver_sj%C3%B6.jpg), [Ferdinand von Wright – Landscape in Morning Fog](https://commons.wikimedia.org/wiki/File:Ferdinand_von_Wright_-_Landscape_in_Morning_Fog_-_A_I_60_-_Finnish_National_Gallery.jpg), [Prinsessan Tuvstarr skådar ned i tjärnens mörka vatten](https://commons.wikimedia.org/wiki/File:John_Bauer_-_Princess_Tuvstarr_gazing_down_into_the_dark_waters_of_the_forest_tarn._-_Google_Art_Project.jpg), [Nøkken (The Water Sprite)](https://commons.wikimedia.org/wiki/File:Theodor_Kittelsen_-_The_Water_Sprite_-_NG.M.00863_-_National_Museum_of_Art,_Architecture_and_Design.jpg) |
| Figurer | [Dragonfly caught mid-flight over a pond at Parco Nazionale del Pollino.jpg](<https://commons.wikimedia.org/wiki/File:Dragonfly_caught_mid-flight_over_a_pond_at_Parco_Nazionale_del_Pollino.jpg>), [Aeshna cyanea in flight-pjt.jpg](<https://commons.wikimedia.org/wiki/File:Aeshna_cyanea_in_flight-pjt.jpg>), [RanaArvalisBlueMaleGroup.jpg](<https://commons.wikimedia.org/wiki/File:RanaArvalisBlueMaleGroup.jpg>), [Ernst Josephsson - The Water Sprite - Google Art Project.jpg](<https://commons.wikimedia.org/wiki/File:Ernst_Josephsson_-_The_Water_Sprite_-_Google_Art_Project.jpg>) |

### Myren

| Avsnitt | Bilder |
|---|---|
| Landskap | [Gungfly-09638.jpg](<https://commons.wikimedia.org/wiki/File:Gungfly-09638.jpg>), [Mossaträsk-Stormyran-07388.jpg](<https://commons.wikimedia.org/wiki/File:Mossaträsk-Stormyran-07388.jpg>), [Bogg-pines 'dancing'.JPG](<https://commons.wikimedia.org/wiki/File:Bogg-pines_'dancing'.JPG>), [Sunset in Rösjö Mosse.jpg](<https://commons.wikimedia.org/wiki/File:Sunset_in_Rösjö_Mosse.jpg>) |
| Ljus och väder | [Otto Hesselbom – Summer Night. Study](https://commons.wikimedia.org/wiki/File:Hesselbom_-_Summer_Night._Study.jpg), [Arnold Böcklin - Das Irrlicht -1882.jpeg](<https://commons.wikimedia.org/wiki/File:Arnold_Böcklin_-_Das_Irrlicht_-1882.jpeg>), [Lantern-lit path](https://commons.wikimedia.org/wiki/File:Lantern-lit_path_%283262031484%29.jpg), [The Story Without an End – The Child sees the Will o’ the Wisps](https://commons.wikimedia.org/wiki/File:The_Story_Without_an_End_-_The_Child_sees_the_Will_o%E2%80%99_the_Wisps.jpg) |
| Figurer | [Will-o-the-wisp and snake by Hermann Hendrich 1823.jpg](<https://commons.wikimedia.org/wiki/File:Will-o-the-wisp_and_snake_by_Hermann_Hendrich_1823.jpg>), [Praetorius(1668)-p0000-06feuermaenner.jpg](<https://commons.wikimedia.org/wiki/File:Praetorius(1668)-p0000-06feuermaenner.jpg>), [Theodor Kittelsen - Nøkken som hvit hest.jpg](<https://commons.wikimedia.org/wiki/File:Theodor_Kittelsen_-_Nøkken_som_hvit_hest.jpg>), [Teichfrosch, Pelophylax esculentus, mit Schallblasen 1.JPG](<https://commons.wikimedia.org/wiki/File:Teichfrosch,_Pelophylax_esculentus,_mit_Schallblasen_1.JPG>) |

### Berget

| Avsnitt | Bilder |
|---|---|
| Landskap | [Trollporten.jpg](<https://commons.wikimedia.org/wiki/File:Trollporten.jpg>), [Slåttdalsskrevan 2017 01.jpg](<https://commons.wikimedia.org/wiki/File:Slåttdalsskrevan_2017_01.jpg>), [Bodås, Mine Entrance.JPG](<https://commons.wikimedia.org/wiki/File:Bodås,_Mine_Entrance.JPG>), [Falu gruva - KMB - 16000300019854.jpg](<https://commons.wikimedia.org/wiki/File:Falu_gruva_-_KMB_-_16000300019854.jpg>) |
| Ljus och väder | [Wet rock below Tjøtabreen, Briksdalen](https://commons.wikimedia.org/wiki/File:Wet_rock_below_Tj%C3%B8tabreen_in_Briksdalen,_Stryn,_Vestland,_Norway,_2025_June.jpg), [Rain on Rocks.](https://commons.wikimedia.org/wiki/File:Rain_on_Rocks._-_geograph.org.uk_-_255822.jpg), [Wet slabs by the sea](https://commons.wikimedia.org/wiki/File:Wet_slabs_by_the_sea_-_geograph.org.uk_-_1963204.jpg), [När kvällen kom, smögo sig trollmor och pojken ut ur berget](https://commons.wikimedia.org/wiki/File:N%C3%A4r_kv%C3%A4llen_kom,_sm%C3%B6go_sig_trollmor_och_pojken_ut_ur_berget._Trollkittlen_hade_de_emellan_sig_p%C3%A5_en_st%C3%A5ng.jpg) |
| Figurer | [John Bauer - Troll på lur (Troll hiding behind cliffs).jpg](<https://commons.wikimedia.org/wiki/File:John_Bauer_-_Troll_på_lur_(Troll_hiding_behind_cliffs).jpg>), [Praetorius(1668)-p0000-02Bergmännerlein Wichtelin Unter-Irrdische.jpg](<https://commons.wikimedia.org/wiki/File:Praetorius(1668)-p0000-02Bergmännerlein_Wichtelin_Unter-Irrdische.jpg>), [An abandoned mica mine in Haywood County, North Carolina- A pair of eastern small-footed bats (49469791682).jpg](<https://commons.wikimedia.org/wiki/File:An_abandoned_mica_mine_in_Haywood_County,_North_Carolina-_A_pair_of_eastern_small-footed_bats_(49469791682).jpg>), [20260210 Grubenhunt und Holzschienen aus Siebenbürgen (1700) Deutsches Technikmuseum Berlin anagoria.jpg](<https://commons.wikimedia.org/wiki/File:20260210_Grubenhunt_und_Holzschienen_aus_Siebenbürgen_(1700)_Deutsches_Technikmuseum_Berlin_anagoria.jpg>) |

### Kullen

| Avsnitt | Bilder |
|---|---|
| Landskap | [Sunrise over Havängsdösen](https://commons.wikimedia.org/wiki/File:Sunrise_over_%E2%80%9DHav%C3%A4ngsd%C3%B6sen%E2%80%9D.jpg), [Misty morning in Skane County](https://commons.wikimedia.org/wiki/File:Misty_morning_in_Skane_County.jpg), [Majstångsresning, Sätra by, 2016-06-19.jpg](<https://commons.wikimedia.org/wiki/File:Majstångsresning,_Sätra_by,_2016-06-19.jpg>), [Maypole Sweden.jpg](<https://commons.wikimedia.org/wiki/File:Maypole_Sweden.jpg>) |
| Ljus och väder | [Midsommardans av Anders Zorn 1897.jpg](<https://commons.wikimedia.org/wiki/File:Midsommardans_av_Anders_Zorn_1897.jpg>), [Prins Eugen – A Summer Night at Tyresö](https://commons.wikimedia.org/wiki/File:Prins_Eugen_-_A_Summer_Night_at_Tyres%C3%B6_-_Google_Art_Project.jpg), [Ulvsundasjön](https://commons.wikimedia.org/wiki/File:Ulvsundasj%C3%B6n_00.jpg), [Corvus frugilegus sundown.JPG](<https://commons.wikimedia.org/wiki/File:Corvus_frugilegus_sundown.JPG>) |
| Figurer | [Pica pica NBII.jpg](<https://commons.wikimedia.org/wiki/File:Pica_pica_NBII.jpg>), [Pica pica in flight.jpg](<https://commons.wikimedia.org/wiki/File:Pica_pica_in_flight.jpg>), [Midsommarkransar.jpg](<https://commons.wikimedia.org/wiki/File:Midsommarkransar.jpg>), [Kurbits 1799 (Ålderstrappan)](https://commons.wikimedia.org/wiki/File:Kurbits_1799.jpg) |

## Licenser

**Att rita efter en bild är fritt,** oavsett licens: vi tittar och ritar en egen figur med egen
pose, form och färg. Det skapar inget beroende. Bilden får inte spåras av eller målas över.

Om en bild någon gång används **själv** i spelet, i trailern eller i en sagoboksida:

| Licens | Vad som krävs |
|---|---|
| Public domain, PDM, CC0, No restrictions | Inget. Ange ändå konstnär och källa som god sed. |
| CC BY | Upphovspersonens namn, länk till licensen, länk till filsidan och om bilden är ändrad. |
| CC BY-SA | Som CC BY. Dessutom måste bearbetningen släppas under CC BY-SA. Använd dem därför aldrig i själva spelet. |
| GFDL (bara som dubbellicens) | Välj CC-licensen i stället. |

Särskilt:
- Kittelsens *Nøkken (The Water Sprite)* i NG.M-versionen har tre märkningar på filsidan. Följ
  public domain.
- Hallwylska museets fickur: föremålet är fritt, fotot CC BY-SA. Bara förlaga.
- Museernas egna villkor kan skilja sig från Commons. Läs filsidan igen innan en målning visas
  direkt.

### Källförteckningen: docs/ursprung/BILDKALLOR.md

`docs/ursprung/BILDKALLOR.md` finns redan. Den listar fria foton från Pexels, Unsplash, Pixabay och
Commons som förlagor till bakgrunderna. Förslaget är att den blir förteckningen över **varje
bild vi använt**, som förlaga eller i spelet:

- Ett nytt första avsnitt, **Använda bilder**, med en rad per bild:

  | Bild | Länk | Av | Licens | Använd till | Hur | Fil i spelet |
  |---|---|---|---|---|---|---|
  | … | filsidan | … | … | grävlingen, fas 3 | förlaga / i spelet | `assets/art/…` eller – |

- En bild förs in när någon ritar efter den, inte när den läggs på en tavla.
- Raden "Hur" är **förlaga** eller **i spelet**. Står där i spelet, ska licensen läsas igen och
  namnet in i eftertexterna om licensen kräver det.
- De nuvarande avsnitten blir kvar under rubriken **Förlagor från andra källor**.

## Ordning och storlek

| Steg | Innehåll | Storlek | Hör till |
|---|---|---|---|
| 1 | Stämningstavlorna: sex sidor i `docs/inspiration/tavlor/` | ½ dag | före fas 2 |
| 2 | Du granskar tavlorna, behåll eller kassera | 1–2 timmar per område | före fas 2 |
| 3 | Ny sökning för det som saknar förlaga | ½ dag | före fas 3 |
| 4 | Färgblad per område och möte (del 2) | ½ dag per område | före fas 2 punkt 4–5 och fas 6 |
| 5 | Figurerna i färdbanorna: trollslända, fladdermus, skata eller gren, räv, Näcken under ytan, vittrans vagn | 3 dagar | fas 2 punkt 2–3 |
| 6 | Mötenas nya poser: falska skogsrået, Näcken drar, grodkören, vittran, trollet | 3 dagar | fas 2 punkt 4–5 |
| 7 | Fas 3: grävling, uggla, dimma, gungfly, vättar, skator, mossbollar, snubbeltrådar | 1 dag per sak, ungefär 8 dagar | fas 3 (ryms i dess 2 dagar per sak) |
| 8 | Fas 4: buske, fallvindar, kråkflocken, fåglarna, skenande bäckahäst | 3 dagar | fas 4 |
| 9 | Fas 5: kransarnas märken, katten med smultron | 1 dag | fas 5 |
| 10 | Gungbrädan | ½ dag | när första samarbetsstället görs |
| 11 | Fas 6: nya landskap efter nycklarna, förgrund och byte halvvägs | 3–4 veckor, som i PLAN_VARIATION.md | parallellt med allt annat |
| 12 | `BILDKALLOR.md` hålls aktuell | några minuter per figur | löpande |

Steg 1–4 är billiga och gör att ingen ritar efter en bild som visar fel sak. Varje figur ritas
först i SVG, provas på webben, fångas med `capture_art.py` och provas på Mac innan nästa börjar.

## Öppna frågor

1. **`BILDKALLOR.md` finns redan,** med andra foton. Ska den byggas ut som ovan, eller ska
   förteckningen över använda bilder ligga i en egen fil?
2. **Får bilderna laddas ner** till en tillfällig mapp utanför repot, så att den som ritar kan
   se dem bredvid sin SVG? Tavlorna visar dem bara som länkade miniatyrer.
3. **Ska någon bild användas själv,** till exempel en målning av Bauer eller Zorn i trailern
   eller på en sagoboksida? I så fall bara public domain och CC0.
4. **Skottkärran i fas 2:** grenar ovanifrån, som i PLAN_VARIATION.md, eller skatan som i den
   provisoriska bilden?
5. **Luckorna:** ny sökning för snubbeltrådarna, busken, fåglarna att landa på, vättarnas
   rullning och katten, eller rita dem fritt?
6. **Eftertexterna:** ska Bauer, Kittelsen, Josephson, Zorn och de andra konstnärerna nämnas
   på slutskärmen som tack, fast det inte krävs?
7. **Mac-minnet i fas 6:** godtar du att landskapen laddas per bana i stället för per område,
   om de nya lagren inte ryms?
