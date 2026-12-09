# Provspelning med datorspelare

`core/bot.c` är en datorspelare som läser spelets läge och trycker på knappar, precis som en människa vid tangentbordet. Den ändrar inga regler. Samma läge, spelartyp och frö ger alltid samma knapptryckningar, så varje körning går att upprepa exakt. Samma styrning ska senare bli medspelare åt den som spelar ensam.

`tools/playtest.c` låter två datorspelare spela varje bana i `assets/levels/levels.c` med många frön och skriver en rapport i Markdown:

```
cmake --build build && ./build/msnt_playtest 200 rapport.md
PLAYTEST_TRACE=1 ./build/msnt_playtest 20 /dev/null   # varje förlorad dalahäst, med väsendet som tog den
```

## Spelartyper

| Typ | Reaktion | Missar ett väsen | Anfaller | Plockar | Stannar ibland |
| --- | --- | --- | --- | --- | --- |
| van | 80 ms | 3 % | ja | smultron när den saknar hästar | nej |
| girig | 120 ms | 8 % | ja | alla blommor och smultron den når | nej |
| nybörjare | 240 ms | 20 % | ja | nej | ja |
| barn | 240 ms | 25 % | nej, hoppar bara | nej | ja |

## Rapporten

För varje bana och spelartyp visar rapporten:
- hur ofta banan klaras, slutar med game over eller når gryningen;
- tiden till nära-fångsten och hur mycket av natten som gick åt;
- förlorade dalahästar, hur ofta en figur fick hämta andan, och en karta längs banan över var hästarna gick förlorade;
- "Nästan!", stulna ljud, blommor och smultron;
- körningar som fastnade (5 sekunder utan framsteg), och fröna för de körningar som inte klarade banan.

## I CI

Testjobbet kör 200 frön per spelartyp och lägger rapporten på körningens sammanfattningssida och som artefakt (`playtest-report`). Jobbet misslyckas om de vana spelarna klarar en bana mindre än 80 % av gångerna. PowerPC-jobbet kör 20 frön under QEMU, och rapporten måste vara identisk med den vanliga. Det visar att även datorspelarna räknar lika på Mac.

## Vad den har hittat

**Fel som är rättat (2026-12-10):** om Mosslurven skuttade förbi fångstpunkten i ett "Nästan!" försvann han i dimman innan nära-fångsten. Han kunde då aldrig nås, och banan låste sig till gryningen. Det hände i ungefär en körning av 200. Nu börjar nära-fångsten även mitt i ett skutt, och ett test håller koll på det.

**Läget i Tjärnen 3-1 (200 frön per typ):**

| | van | girig | nybörjare | barn |
| --- | --- | --- | --- | --- |
| Klarad | 100 % | 100 % | 100 % | 83 % |
| Game over | 0 % | 0 % | 0 % | 17 % |
| Tid till nära-fångsten | 23 s | 23 s | 27 s | 40 s |
| Förlorade dalahästar | 0,06 | 0,17 | 0,75 | 14,1 |
| "Nästan!" | 5,0 | 4,9 | 2,3 | 0,1 |
| Blommor (av 7) | 4,9 | 4,8 | 4,8 | 1,7 |

**Frågor till designen:**
- **Stockarna går inte att nå.** Ett hopp når 55 px för Lasse och 70 px för Majken. Den lägsta stocken ligger 80 px över marken, och de högsta 180 px. Smultronen, de tre blommorna och vittrorna på stockarna går alltså inte att komma åt. Prototypen har samma mått. Därför kan ingen plocka alla sju blommor i banan.
- **Lasse kommer knappt över ett väsen.** Ett väsen träffar den som är mindre än cirka 52 px ovanför dess fötter, och Lasse hoppar 55 px. Den som bara hoppar (typen "barn") förlorar många hästar vid den första vittran, kring 600–700 px.
- **Banan är kort för en natt.** De vana spelarna når nära-fångsten på 23 sekunder och använder 4 % av natten. Det är rimligt för en första bana, men natten blir ett hot först när banorna är många fler, eller längre.
