#!/bin/sh
# Makes the second trailer, "Midsommarnattens tjuv – Välj två" (docs/planer/PLAN_TRAILER2.md), after
# tools/trailer/klipp.txt:
#   filmer/trailrar/Midsommarnattens_tjuv_Valj_tva.mp4   1920 x 1080, 50 a second, about 75 s
# The first trailer (make.sh) is not touched.
#
#   make_valj_tva.sh            everything: the Blender scenes too, if there are none yet
#   make_valj_tva.sh klipp      only the cut again (after a change in klipp.txt or the scenes)
#   make_valj_tva.sh snabb      the cut at 25 a second, to look at quickly
# BLENDER=<dir>: the Blender scenes' pictures (default build/trailer2/blender, made by
# tools/trailer/blender/rendera.sh from FIGURER, default ~/blender/Utan titel.blend).
# Needs the native and web builds, Swift (AVFoundation), Node and a headless Chromium: CHROME, or
# the one Playwright keeps in ~/Library/Caches/ms-playwright.
set -e
cd "$(dirname "$0")/../.."
OUT=build/trailer2
BLENDER=${BLENDER:-$OUT/blender}
mkdir -p "$OUT/webb" "$OUT/mac" filmer/trailrar
cmake --build build --target msnt_trailer2
swiftc -O -o "$OUT/encode_stream" tools/film/encode_stream.swift 2>/dev/null
swiftc -O -o "$OUT/compose" tools/trailer/compose.swift 2>/dev/null

if [ "$1" != klipp ] && [ "$1" != snabb ]; then
    # the Blender scenes, if they are not there
    if [ ! -d "$BLENDER/b1_tjarnen" ] && [ -x tools/trailer/blender/rendera.sh ]; then
        tools/trailer/blender/rendera.sh "${FIGURER:-$HOME/blender/Utan titel.blend}"
    fi
    # the Mac's pictures of the split shot (the split shots in klipp.txt)
    for k in $(awk '$1 == "delad" { print $2 }' tools/trailer/klipp.txt); do
        ./build/platform/sdl/msnt_trailer2 mac "$k" | "$OUT/encode_stream" "$OUT/mac/$(printf k%02d "$k").mp4" 50 hevc 30 2 nearest
    done
    # the web's pictures of every game shot
    cmake --build build-web
    CHROME=${CHROME:-$(ls -d "$HOME"/Library/Caches/ms-playwright/chromium_headless_shell-*/chrome-headless-shell-mac-*/chrome-headless-shell 2>/dev/null | tail -1)}
    [ -x "$CHROME" ] || { echo "ingen Chromium: sätt CHROME"; exit 1; }
    python3 -m http.server 8654 --bind 127.0.0.1 --directory build-web/site >/dev/null 2>&1 &
    SERVER=$!
    trap 'kill $SERVER 2>/dev/null' EXIT
    sleep 1
    node tools/trailer/record2.mjs "$CHROME" "http://127.0.0.1:8654/?trailer" "$OUT/encode_stream" "$OUT/webb"
fi

# the sound, and the cut
./build/platform/sdl/msnt_trailer2 ljud tools/trailer/klipp.txt "$OUT/ljud.wav"
if [ "$1" = snabb ]; then
    "$OUT/compose" tools/trailer/klipp.txt "$BLENDER" "$OUT/webb" "$OUT/mac" "$OUT/ljud.wav" filmer/trailrar/Valj_tva_snabb.mp4 --snabb
else
    "$OUT/compose" tools/trailer/klipp.txt "$BLENDER" "$OUT/webb" "$OUT/mac" "$OUT/ljud.wav" filmer/trailrar/Midsommarnattens_tjuv_Valj_tva.mp4
fi
