#!/bin/sh
# Makes the third trailer, "Midsommarnattens tjuv – Papperteatern" (docs/planer/PLAN_TRAILER3.md),
# after tools/trailer/klipp3.txt:
#   filmer/trailrar/Midsommarnattens_tjuv_Papperteatern.mp4   1920 x 1080, 50 a second, 66 s
# Only Blender scenes: the toy theatre, and the puppets telling of the new pictures in speech bubbles.
# The other trailers are not touched.
#
#   make_papperteatern.sh            everything: the game shots, the paper dolls and the backdrops,
#                                    and the Blender scenes if there are none
#   make_papperteatern.sh klipp      only the sound and the cut again (after a change in klipp3.txt)
#   make_papperteatern.sh snabb      the cut at 25 a second, to look at quickly
#   make_papperteatern.sh spelet     the same pictures with the puppets telling of the game instead
#                                    (tools/trailer/klipp4.txt): only the sound and the cut, into
#                                    filmer/trailrar/Midsommarnattens_tjuv_Papperteatern_spelet.mp4
#   make_papperteatern.sh tre        the same pictures, the puppets telling of the game as it is now
#                                    (all three, the computer's help; tools/trailer/klipp5.txt), into
#                                    filmer/trailrar/Midsommarnattens_tjuv_Papperteatern_tre.mp4
#   make_papperteatern.sh tre_en     the same in English (klipp5_en.txt), into
#                                    filmer/trailrar/The_Thief_of_Christmas_Night_Paper_Theatre.mp4
#   make_papperteatern.sh kort       a short trailer, 19 s (klipp6.txt): the theatre, the three
#                                    showing their attacks, the chase and the title, into
#                                    filmer/trailrar/Midsommarnattens_tjuv_Papperteatern_kort.mp4
#   make_papperteatern.sh kort_en    the same in English (klipp6_en.txt), into
#                                    filmer/trailrar/The_Thief_of_Christmas_Night_Paper_Theatre_short.mp4
#                                    (their scenes p6_attacker and p7_jakten are rendered first if missing)
#   make_papperteatern.sh saga       the whole story in 79 s (klipp7.txt), only Blender, with the game's
#                                    own backgrounds as layered scenery, into
#                                    filmer/trailrar/Midsommarnattens_tjuv_Sagan.mp4
#   make_papperteatern.sh saga_en    the same in English (klipp7_en.txt), into
#                                    filmer/trailrar/The_Thief_of_Christmas_Night_The_Story.mp4
#                                    (the scenes s1_julafton … s5_fest, about 2,5 hours, if missing)
#   (a second word snabb with spelet, tre or tre_en: the cut at 25 a second, to look at quickly)
# BLENDER=<dir>: the Blender scenes' pictures (default build/trailer3/blender, made by
# tools/trailer/blender/papperteater.sh from the dolls and backdrops made here: the game's figures
# by tools/trailer/dockor.mjs, and the first picture of the depth shot by stillbild.swift).
# Delete the scenes (or run papperteater.sh) to have them made again.
# The game shots are filmed in 2,5D, which needs Chrome for Testing (it draws WebGL with the
# Mac's graphics; the headless shell draws it on the processor, far too slowly): CHROME, or the
# one Playwright keeps in ~/Library/Caches/ms-playwright (docs/FILMER.md).
set -e
cd "$(dirname "$0")/../.."
OUT=build/trailer3
BLENDER=${BLENDER:-$OUT/blender}
CUT=tools/trailer/klipp3.txt
FILM=filmer/trailrar/Midsommarnattens_tjuv_Papperteatern.mp4
case $1 in
spelet) CUT=tools/trailer/klipp4.txt FILM=filmer/trailrar/Midsommarnattens_tjuv_Papperteatern_spelet.mp4 ;;
tre) CUT=tools/trailer/klipp5.txt FILM=filmer/trailrar/Midsommarnattens_tjuv_Papperteatern_tre.mp4 ;;
tre_en) CUT=tools/trailer/klipp5_en.txt FILM=filmer/trailrar/The_Thief_of_Christmas_Night_Paper_Theatre.mp4 ;;
kort) CUT=tools/trailer/klipp6.txt FILM=filmer/trailrar/Midsommarnattens_tjuv_Papperteatern_kort.mp4 ;;
kort_en) CUT=tools/trailer/klipp6_en.txt FILM=filmer/trailrar/The_Thief_of_Christmas_Night_Paper_Theatre_short.mp4 ;;
saga) CUT=tools/trailer/klipp7.txt FILM=filmer/trailrar/Midsommarnattens_tjuv_Sagan.mp4 ;;
saga_en) CUT=tools/trailer/klipp7_en.txt FILM=filmer/trailrar/The_Thief_of_Christmas_Night_The_Story.mp4 ;;
esac
case $1 in kort | kort_en | saga | saga_en)
    for scen in $(awk '$1 == "blender" { print $2 }' $CUT); do
        [ -d "$BLENDER/$scen" ] || BLENDER="$BLENDER" DOCKOR="$OUT/dockor" FONDER="$OUT/fond" tools/trailer/blender/papperteater.sh "$scen"
    done ;;
esac
case $1 in spelet | tre | tre_en | kort | kort_en | saga | saga_en) if [ "$2" = snabb ]; then set -- snabb; else set -- klipp; fi ;; esac
mkdir -p "$OUT/webb" filmer/trailrar
cmake --build build --target msnt_trailer2
swiftc -O -o "$OUT/encode_stream" tools/film/encode_stream.swift 2>/dev/null
swiftc -O -o "$OUT/compose" tools/trailer/compose.swift 2>/dev/null
swiftc -O -o "$OUT/stillbild" tools/trailer/stillbild.swift 2>/dev/null

if [ "$1" != klipp ] && [ "$1" != snabb ]; then
    cmake --build build-web
    CHROME=${CHROME:-$(ls -d "$HOME"/Library/Caches/ms-playwright/chromium-*/chrome-mac*/*.app/Contents/MacOS/* 2>/dev/null | tail -1)}
    [ -x "$CHROME" ] || { echo "ingen Chrome for Testing: sätt CHROME"; exit 1; }
    python3 -m http.server 8655 --bind 127.0.0.1 --directory build-web/site >/dev/null 2>&1 &
    SERVER=$!
    trap 'kill $SERVER 2>/dev/null' EXIT
    sleep 1
    URL="http://127.0.0.1:8655/?trailer&jul=1"
    REC="node tools/trailer/record2.mjs $CHROME"
    # every shot in 2,5D (spel3d and svep)
    SHOTS=$(awk '$1 == "spel3d" || $1 == "svep" { print $2 }' $CUT | sort -nu)
    [ -z "$SHOTS" ] || node tools/trailer/record2.mjs "$CHROME" "$URL&3d=1" "$OUT/encode_stream" "$OUT/webb" $SHOTS --version 3
    # the sweeps' SVG pictures
    SHOTS=$(awk '$1 == "svep" { print $2 }' $CUT | sort -nu)
    [ -z "$SHOTS" ] || node tools/trailer/record2.mjs "$CHROME" "$URL&3d=0" "$OUT/encode_stream" "$OUT/webb" $SHOTS --version 3 --namn s
    # the depth turned: one film a djup line
    awk '$1 == "djup" { a = 0.6; b = 2.8; for (i = 6; i < NF; i++) if ($i == "över") { a = $(i + 1); b = $(i + 2) } print $2, a, b, $4, $5 }' $CUT |
    while read -r shot from secs k0 k1; do
        node tools/trailer/record2.mjs "$CHROME" "$URL&3d=1" "$OUT/encode_stream" "$OUT/webb" "$shot" --version 3 --namn d --djup "$from" "$secs" "$k0" "$k1"
    done
    # the paper dolls, the backdrops behind them, and the flat picture the curtain opens on
    node tools/trailer/dockor.mjs "$CHROME" "$URL&3d=0" "$OUT/dockor" "$OUT/fond"
    SHOT=$(awk '$1 == "djup" { print $2; exit }' $CUT)
    [ -z "$SHOT" ] || "$OUT/stillbild" "$OUT/webb/$(printf d%02d "$SHOT").mp4" 0 "$OUT/fond/ridan.png"
    # the Blender scenes of the cut, those that are not there
    for scen in $(awk '$1 == "blender" { print $2 }' $CUT); do
        [ -d "$BLENDER/$scen" ] || BLENDER="$BLENDER" DOCKOR="$OUT/dockor" FONDER="$OUT/fond" tools/trailer/blender/papperteater.sh "$scen"
    done
fi

# the sound, and the cut
./build/platform/sdl/msnt_trailer2 ljud $CUT "$OUT/ljud.wav"
if [ "$1" = snabb ]; then
    "$OUT/compose" $CUT "$BLENDER" "$OUT/webb" "$OUT/webb" "$OUT/ljud.wav" filmer/trailrar/Papperteatern_snabb.mp4 --snabb
else
    "$OUT/compose" $CUT "$BLENDER" "$OUT/webb" "$OUT/webb" "$OUT/ljud.wav" "$FILM"
fi
