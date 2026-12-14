# three.js, låst version

three.js **0.187.0** (MIT, se `LICENSE`), bara för 2,5D-ritaren (`platform/web/tredee/`, adressen `?3d`).
Den vanliga sidan laddar den aldrig. Filerna ligger här i stället för att hämtas från ett CDN, så att
spelet fungerar utan andra servrar och alltid får exakt samma version.

| Fil | SHA-256 |
| --- | --- |
| `three.module.js` | `104f56145899722094556490d787aae0617cc2fc3382f31df02d724ea1aee341` |
| `three.core.js` | `613e370f76638fdef83926642bf256dc9615684922de1ce1f63a8583e5d78578` |

Filerna är oförändrade ur npm-paketet `three@0.187.0` (`build/`), och kontrollsummorna är jämförda med
paketet från registry.npmjs.org (2026-12-15). Byts versionen ska båda filerna bytas samtidigt, eftersom
`three.module.js` hämtar resten ur `three.core.js`, och tabellen här skrivas om.
