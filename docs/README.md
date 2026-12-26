# Dokumentationen

Mappen har tre delar:

- **`docs/`** beskriver spelet och koden som de är nu. Ändras något i spelet ska dokumentet här ändras med det.
- **`docs/planer/`** har planerna i den ordning de skrevs. De som är byggda står kvar som historik: de visar varför något blev som det blev, men inte alltid hur det är nu.
- **`docs/ursprung/`** har det som fanns före koden: designdokumentet, prototypen och de första uppdragen.

`docs/inspiration/` har bildförlagorna och stämningstavlorna för grafiken.

## Så fungerar det nu

| Dokument | Handlar om |
| --- | --- |
| [SPELA.md](SPELA.md) | Figurerna, banorna, tangenterna, sagoboken, menyerna, språket, webben och telefonen |
| [FIGURER.md](FIGURER.md) | Vad varje figur kan, förmågorna i kärnan och hur paren fungerar |
| [JUL.md](JUL.md) | Julnatten 1 november–6 januari: vad som ändras och hur det är byggt |
| [LEVEL_FORMAT.md](LEVEL_FORMAT.md) | Banorna i Tiled och det binära banformatet |
| [NATVERK.md](NATVERK.md) | Nätspel: koder, Spelare i närheten, Snabbspel, reläet, Macen och uppdateringarna |
| [MUSIK.md](MUSIK.md) | Trackern, låten och hur man ändrar den |
| [PRESTANDA.md](PRESTANDA.md) | Vad en bildruta kostar på Macen och vad som återstår för en 601 |
| [PROVSPELNING.md](PROVSPELNING.md) | Datorspelarna, `msnt_playtest` och vad provspelningen har hittat |
| [BAKGRUNDER.md](BAKGRUNDER.md) | Bakgrunderna och färdbanorna: SVG som original, Blender på webben, lagren i skivor för 2,5D, Macens fångade bilder |
| [FILMER.md](FILMER.md) | Trailrarna och filmerna, också de av hela spelet |
| [gemensam-server.md](gemensam-server.md) | Servern hos Hetzner som tre spel delar: en hänvisning till serverns eget repo, `thohig-server-hetzner`, som beskriver den |

## Planer

| Plan | Läge |
| --- | --- |
| [PLAN.md](planer/PLAN.md) | Byggd 2026-12-09–10: den tekniska grunden och Tjärnen 3-1 |
| [PLAN_SPELET.md](planer/PLAN_SPELET.md) | Faserna A–E byggda. Fas F har det som återstår: riktiga Macar, prestanda på en 601, släppet |
| [PLAN_BANOR.md](planer/PLAN_BANOR.md) | Byggd 2026-12-11: de åtta sista banorna och finalen |
| [PLAN_VARIATION.md](planer/PLAN_VARIATION.md) | Delvis byggd: väsen, hinder och bonusbanor. Fas 6, nya bakgrunder, pågår område för område. Alla lager utom himlen har på webben fått volym i Blender, se [BAKGRUNDER.md](BAKGRUNDER.md) |
| [PLAN_BILDER.md](planer/PLAN_BILDER.md) | Delvis byggd: hur bilderna i `inspiration/` används, och arbetet med nya landskap |
| [FORSLAG_HUD.md](planer/FORSLAG_HUD.md) | Byggd 2026-12-11: medaljongen. Skisserna ligger i `planer/hud/` |
| [PLAN_STINA.md](planer/PLAN_STINA.md) | Byggd 2026-12-12: Stina och välj två av tre. Nuläget står i [FIGURER.md](FIGURER.md) |
| [PLAN_MEDSPELARE.md](planer/PLAN_MEDSPELARE.md) | Byggd 2026-12-12–13: Snabbspel och listan. Nuläget står i [NATVERK.md](NATVERK.md). Macens del är inte provad på en riktig Mac |
| [PLAN_MENY.md](planer/PLAN_MENY.md) | Byggd 2026-12-13: sagoboken i stället för titelmenyn. Nuläget står i [SPELA.md](SPELA.md) |
| [PLAN_TRAILER2.md](planer/PLAN_TRAILER2.md) | Byggd 2026-12-13: trailern "Välj två" |
| [PLAN_TRAILER3.md](planer/PLAN_TRAILER3.md) | Byggd 2026-12-15: trailern "Papperteatern", 66 s i julnatten, bara Blender: dockorna berättar om 2,5D i pratbubblor |
| [PLAN_25D.md](planer/PLAN_25D.md) | Byggd och standard 2026-12-15: hela spelet i 2,5D, SVG med `?3d=0` och på `klassisk/`. Filmen av hela spelet i 2,5D är genomgången |
| [PLAN_MODIGT.md](planer/PLAN_MODIGT.md) | Byggd 2026-12-16: modigt läge med tändstickor och game over. Nuläget står i [SPELA.md](SPELA.md) |
| [PLAN_TRE.md](planer/PLAN_TRE.md) | Byggd 2026-12-16: tre jämlika spelare, Lasse, Majken och Stina tillsammans. Nuläget står i [FIGURER.md](FIGURER.md) |
| [PLAN_DROMBRON.md](planer/PLAN_DROMBRON.md) | Byggd 2026-12-16: i modigt läge måste man drömma för att komma över höljet i Myren 4-1. Nuläget står i [SPELA.md](SPELA.md) |
| [UTGAVELINJE.md](planer/UTGAVELINJE.md) | **Byggd 2026-12-15.** Macen och den klassiska webben (`klassisk/`) byggs från grenen `mac-1` |
| [PLAN_ENGELSKA.md](planer/PLAN_ENGELSKA.md) | Byggd 2026-12-15: spelet på engelska på webben. Sedan 2026-12-19 ger en svensk webbläsare svenska och alla andra engelska första gången; sedan gäller raden i sagoboken, och `?lang=en` eller `?lang=sv` |
| [PLAN_LJUD.md](planer/PLAN_LJUD.md) | Byggd 2026-12-15 på webben: musiken i `music_hq.c`, en låt per region på folkinstrument. Nuläget står i [MUSIK.md](MUSIK.md) |

## Ursprung

| Fil | Vad |
| --- | --- |
| [DESIGNDOKUMENT.md](ursprung/DESIGNDOKUMENT.md) | Designdokumentet. Det är nyare än PDF:en och är det som gäller. Bilderna ligger i `ursprung/images/` |
| [DESIGNDOKUMENT.pdf](ursprung/DESIGNDOKUMENT.pdf) | Designdokumentet som det var 2026-12-09 |
| [PROTOTYP.html](ursprung/PROTOTYP.html) | Prototypen i webbläsaren, facit för känslan. Spelets värden i `core/tuning.h` är tagna därifrån |
| [MOSSLURVEN_GA_OCH_SPRING.html](ursprung/MOSSLURVEN_GA_OCH_SPRING.html), [MOSSLURVEN_VILOANIMATION.html](ursprung/MOSSLURVEN_VILOANIMATION.html) | Mosslurvens första animationer |
| [UPPDRAGET.md](ursprung/UPPDRAGET.md) | Det första uppdraget till Claude Code, som [PLAN.md](planer/PLAN.md) svarade på |
| [PROMPTER_GITHUB.md](ursprung/PROMPTER_GITHUB.md) | Sju spår från GitHub-ämnet platformer-game. Spår 1–6 är byggda; spår 7 är en jämförelse |
| [BILDKALLOR.md](ursprung/BILDKALLOR.md) | Fria foton som förlagor till banorna, med licenserna |
