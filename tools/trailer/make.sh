#!/bin/sh
# Makes the trailer from the game itself, the same shots (platform/common/trailer_shots.c) twice:
#   filmer/trailrar/trailer_webb.mp4 and trailer_webb15.mp4: the web's vector pictures, 1920 x 1080, 50 a second
#   filmer/trailrar/trailer.mp4 and trailer15.mp4: the Mac's 8-bit pictures, 640 x 480 doubled
# Needs the native and web builds (cmake --build build, cmake --build build-web), a Mac with Swift
# (AVFoundation encodes the MP4) and, for the web's, Node and a headless Chromium: CHROME, or the
# one Playwright keeps in ~/Library/Caches/ms-playwright.
set -e
cd "$(dirname "$0")/../.."
OUT=build/trailer FILMER=filmer/trailrar
mkdir -p "$FILMER"
mkdir -p "$OUT/lang" "$OUT/kort" "$OUT/w" "$OUT/wk"
cmake --build build --target msnt_trailer
cmake --build build-web
swiftc -O -o "$OUT/encode" tools/trailer/encode.swift
swiftc -O -o "$OUT/encode_web" tools/trailer/encode_web.swift

# the Mac's pictures, and the sound for both
./build/platform/sdl/msnt_trailer "$OUT/lang"
./build/platform/sdl/msnt_trailer "$OUT/kort" kort
./build/platform/sdl/msnt_trailer "$OUT/w" webb
./build/platform/sdl/msnt_trailer "$OUT/wk" kort webb
"$OUT/encode" "$OUT/lang" "$FILMER/trailer.mp4"
"$OUT/encode" "$OUT/kort" "$FILMER/trailer15.mp4"
rm -f "$OUT/lang/frames.bin" "$OUT/kort/frames.bin"

# the web's pictures, filmed from the page served on a port of its own
CHROME=${CHROME:-$(ls -d "$HOME"/Library/Caches/ms-playwright/chromium_headless_shell-*/chrome-headless-shell-mac-*/chrome-headless-shell 2>/dev/null | tail -1)}
[ -x "$CHROME" ] || { echo "ingen Chromium: sätt CHROME"; exit 1; }
python3 -m http.server 8651 --bind 127.0.0.1 --directory build-web/site >/dev/null 2>&1 &
SERVER=$!
trap 'kill $SERVER 2>/dev/null' EXIT
sleep 1
node tools/trailer/record.mjs "$CHROME" "http://127.0.0.1:8651/?trailer" "$OUT/webb"
node tools/trailer/record.mjs "$CHROME" "http://127.0.0.1:8651/?trailer" "$OUT/webbk" kort
"$OUT/encode_web" "$OUT/webb" "$OUT/w/audio.wav" "$FILMER/trailer_webb.mp4"
"$OUT/encode_web" "$OUT/webbk" "$OUT/wk/audio.wav" "$FILMER/trailer_webb15.mp4"
rm -rf "$OUT/webb" "$OUT/webbk"
