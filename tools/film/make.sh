#!/bin/sh
# Films the whole game twice (README: Hela spelet på film):
#   filmer/hela-spelet/Midsommarnattens_tjuv_Mac.mp4   the Mac's pictures, 640 x 480 three times larger
#   filmer/hela-spelet/Midsommarnattens_tjuv_webb.mp4  the web page in 2.5D, 1920 x 1080
# The work files (the sound, the pictures before the sound is put to them) stay in build/film.
# Needs the native and web builds, Swift (AVFoundation encodes) and, for the web's, Node and a
# Chromium: CHROME, or the ones Playwright keeps in ~/Library/Caches/ms-playwright. The whole
# Chromium (Chrome for Testing) draws the 2.5D with the Mac's GPU, about 16 pictures a second;
# the headless shell draws it with the CPU (SwiftShader), about 2.6.
# make.sh mac or make.sh webb makes only one of them (the web's needs the Mac's sound).
set -e
cd "$(dirname "$0")/../.."
OUT=build/film FILMER=filmer/hela-spelet
mkdir -p "$OUT/mac" "$OUT/webb" "$FILMER"
cmake --build build --target msnt_film_mac
swiftc -O -o "$OUT/encode_stream" tools/film/encode_stream.swift
swiftc -O -o "$OUT/mux" tools/film/mux.swift

if [ "$1" != webb ]; then
    ./build/platform/sdl/msnt_film_mac "$OUT/mac" | "$OUT/encode_stream" "$OUT/mac/bild.mp4" 50 hevc 12 3 nearest
    "$OUT/mux" "$OUT/mac/bild.mp4" "$OUT/mac/film.wav" 0 "$FILMER/Midsommarnattens_tjuv_Mac.mp4"
    rm -f "$OUT/mac/bild.mp4"
fi
[ "$1" = mac ] && exit 0

cmake --build build-web
CHROME=${CHROME:-$(ls -d "$HOME"/Library/Caches/ms-playwright/chromium-*/chrome-mac*/*.app/Contents/MacOS/* 2>/dev/null | tail -1)}
CHROME=${CHROME:-$(ls -d "$HOME"/Library/Caches/ms-playwright/chromium_headless_shell-*/chrome-headless-shell-mac-*/chrome-headless-shell 2>/dev/null | tail -1)}
[ -x "$CHROME" ] || { echo "ingen Chromium: sätt CHROME"; exit 1; }
python3 -m http.server 8652 --bind 127.0.0.1 --directory build-web/site >/dev/null 2>&1 &
SERVER=$!
trap 'kill $SERVER 2>/dev/null' EXIT
sleep 1
node tools/film/game.mjs "$CHROME" "http://127.0.0.1:8652/?film&jul=0" "$OUT/encode_stream" "$OUT/webb/bild.mp4"
# the sound: the Mac film's title music, then its chase from the picture the web's chase starts at
python3 - "$OUT" <<'PY'
import json, sys, wave
out = sys.argv[1]
def rd(p):
    w = wave.open(p); d = w.readframes(w.getnframes()); w.close(); return d
film, jakt = rd(out + '/mac/film.wav'), rd(out + '/mac/jakt.wav')
mac_start = int(next(l for l in open(out + '/mac/film.txt', encoding='utf-8') if l.startswith('jakten börjar')).split()[-1])
j = json.load(open(out + '/webb/bild.mp4.json'))
web_start = j['firstStepAt'] - j['firstStep'] + 2  # the picture that shows the chase's first step (2191 in the film of 2026-12-13)
pf = 44100 // 50 * 2
intro = film[:min(mac_start, web_start) * pf]
w = wave.open(out + '/webb/ljud.wav', 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(44100)
w.writeframes(intro + b'\0' * (web_start * pf - len(intro)) + jakt); w.close()
PY
"$OUT/mux" "$OUT/webb/bild.mp4" "$OUT/webb/ljud.wav" 0 "$FILMER/Midsommarnattens_tjuv_webb.mp4"
rm -f "$OUT/webb/bild.mp4"
