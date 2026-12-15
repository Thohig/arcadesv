#!/bin/sh
# Renderar Blender-scenerna till trailern "Papperteatern" (docs/planer/PLAN_TRAILER3.md), en mapp per scen:
#   build/trailer3/blender/<scen>/0001.png …
#
# Användning:
#   tools/trailer/blender/papperteater.sh [--snabb] [scen …]
#
# Utan scener: de som klipp3.txt använder. Dockorna och fonderna ska finnas: build/trailer3/dockor
# (lasse.png …) och build/trailer3/fond (dockorna.png …). tools/trailer/make_papperteatern.sh gör dem.
# --snabb ger en snabb provrendering (halv upplösning, få samples).
# Miljövariabler: BLENDER_APP (Blender-programmet), BLENDER (utmappen), DOCKOR, FONDER.
set -e
cd "$(dirname "$0")/../../.."
APP="${BLENDER_APP:-/Applications/Blender.app/Contents/MacOS/Blender}"
UT="${BLENDER:-build/trailer3/blender}"
DOCKOR="${DOCKOR:-build/trailer3/dockor}"
FONDER="${FONDER:-build/trailer3/fond}"
SNABB=""
SCENER=""
for a in "$@"; do
    case "$a" in
        --snabb) SNABB="--snabb" ;;
        *) SCENER="$SCENER $a" ;;
    esac
done
[ -n "$SCENER" ] || SCENER=$(awk '$1 == "blender" { print $2 }' tools/trailer/klipp3.txt)
for scen in $SCENER; do
    mapp="$UT/$scen"
    rm -rf "$mapp"
    mkdir -p "$mapp"
    echo "== $scen"
    start=$(date +%s)
    "$APP" -b -P tools/trailer/blender/papperteater.py -- "$scen" "$mapp" "$DOCKOR" "$FONDER" $SNABB \
        > "$mapp.log" 2>&1 || { echo "Blender misslyckades med $scen, se $mapp.log" >&2; exit 1; }
    echo "   $(ls "$mapp" | grep -c '\.png$' || true) bilder på $(( $(date +%s) - start )) s"
done
