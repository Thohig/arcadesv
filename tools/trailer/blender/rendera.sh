#!/bin/sh
# Renderar alla Blender-scener till trailern, en mapp per scen:
#   build/trailer2/blender/<scen>/0001.png …
#
# Användning:
#   tools/trailer/blender/rendera.sh [figurfil] [--snabb] [scen …]
#
# Figurfilen är som standard ~/blender/Utan titel.blend. Den öppnas bara,
# och sparas aldrig. --snabb ger en snabb provrendering (halv upplösning,
# få samples, varannan bild). Anges scener renderas bara de.
# Miljövariabler: BLENDER_APP (Blender-programmet), BLENDER (utmappen).
set -e

cd "$(dirname "$0")/../../.."

APP="${BLENDER_APP:-/Applications/Blender.app/Contents/MacOS/Blender}"
UT="${BLENDER:-build/trailer2/blender}"
FIGURFIL="$HOME/blender/Utan titel.blend"
SNABB=""
SCENER=""

for a in "$@"; do
    case "$a" in
        --snabb) SNABB="--snabb" ;;
        *.blend) FIGURFIL="$a" ;;
        *) SCENER="$SCENER $a" ;;
    esac
done

if [ -z "$SCENER" ]; then
    SCENER="b1_tjarnen b2_stolden b3_leendet b4_fonstret b5_lasse b5_majken b5_stina b6_tre b7_datorer"
fi

if [ ! -f "$FIGURFIL" ]; then
    echo "Hittar inte figurfilen: $FIGURFIL" >&2
    exit 1
fi

for scen in $SCENER; do
    mapp="$UT/$scen"
    rm -rf "$mapp"
    mkdir -p "$mapp"
    echo "== $scen"
    start=$(date +%s)
    "$APP" -b "$FIGURFIL" -P tools/trailer/blender/scener.py -- "$scen" "$mapp" $SNABB \
        > "$mapp.log" 2>&1 || { echo "Blender misslyckades med $scen, se $mapp.log" >&2; exit 1; }
    antal=$(ls "$mapp" | grep -c '\.png$' || true)
    echo "   $antal bilder på $(( $(date +%s) - start )) s"
done
