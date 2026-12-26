# three.js, låst version

three.js **0.187.0** (MIT, se `LICENSE`), bara för 2,5D-ritaren (`platform/web/tredee/`), som är webbens
standard sedan 2026-12-15. Med `?3d=0`, SVG-ritningen, laddas den aldrig. Filerna ligger här i stället för att hämtas från ett CDN, så att
spelet fungerar utan andra servrar och alltid får exakt samma version.

| Fil | SHA-256 |
| --- | --- |
| `three.module.js` | `104f56145899722094556490d787aae0617cc2fc3382f31df02d724ea1aee341` |
| `three.core.js` | `613e370f76638fdef83926642bf256dc9615684922de1ce1f63a8583e5d78578` |

Sajten får bara de minifierade filerna (`platform/web/CMakeLists.txt`), 770 kB i stället för 2,1 MB
och ungefär 200 kB komprimerade. De är gjorda ur filerna ovan med esbuild 0.25.12 (2026-12-15):

    esbuild three.core.js --minify --format=esm --legal-comments=inline --outfile=three.core.min.js
    esbuild three.module.js --minify --format=esm --legal-comments=inline --outfile=three.module.min.js

och sedan `"./three.core.js"` utbytt mot `"./three.core.min.js"` i `three.module.min.js` (två ställen).

| Fil | SHA-256 |
| --- | --- |
| `three.module.min.js` | `9d3faf332390190af0092aefeb6ad944cd4de3382cc0221b15d4f08ef1d353aa` |
| `three.core.min.js` | `04750c60541ce68acf84ea72bdaea4b2dc7696b0501d36faeaa9d1d0cc63ba78` |

Originalfilerna är oförändrade ur npm-paketet `three@0.187.0` (`build/`), och kontrollsummorna är jämförda med
paketet från registry.npmjs.org (2026-12-15). Byts versionen ska alla fyra filerna bytas samtidigt, eftersom
`three.module.js` hämtar resten ur `three.core.js`, och tabellen här skrivas om.
