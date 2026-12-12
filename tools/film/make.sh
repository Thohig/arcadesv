#!/bin/sh
# Makes the film on playing with phones as game pads: Lasse and Mosslurven in front of the tv,
# then the computer, and a voice telling how (macOS's Swedish voice Alva).
#   tools/film/make.sh <work dir> [out.mp4]
# Needs build-web (the game, with MSNT_DEBUG), build/msnt_music_wav and a Chromium-like browser
# (CHROME=…); everything is made in <work dir>, the film last.
set -e
W=${1:?work dir}; OUT=${2:-$W/telefoner.mp4}
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
CHROME=${CHROME:-"/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"}
PORT=${PORT:-8652}; CDP_PORT=${CDP_PORT:-9336}; export CDP_PORT SITE="http://127.0.0.1:$PORT/"
mkdir -p "$W/voice" "$W/tvimg"
# the voice, a line at a time
i=0
while IFS= read -r line; do
  i=$((i + 1))
  say -v Alva -r 168 -o "$W/voice/v$i.aiff" "$line"
  afconvert -f WAVE -d LEI16@44100 -c 1 "$W/voice/v$i.aiff" "$W/voice/v$i.wav"
done < "$ROOT/tools/film/manus.txt"
# the music under it
"$ROOT/build/msnt_music_wav" "$W/musik.wav" > /dev/null
afconvert -f WAVE -d LEI16@44100 -c 1 "$W/musik.wav" "$W/musik44.wav"
# the site, the film page beside the game, and a browser to drive
SITE_DIR="$ROOT/build-web/site"
cp "$ROOT/tools/film/telefoner.html" "$SITE_DIR/film.html"
python3 -m http.server "$PORT" --bind 127.0.0.1 --directory "$SITE_DIR" > /dev/null 2>&1 & SRV=$!
"$CHROME" --headless=new --remote-debugging-port="$CDP_PORT" --user-data-dir="$W/chrome" --hide-scrollbars --mute-audio about:blank > /dev/null 2>&1 & CHR=$!
trap 'kill $SRV $CHR 2>/dev/null; rm -rf "$SITE_DIR/film.html" "$SITE_DIR/tvimg"' EXIT
sleep 2
cd "$ROOT/tools/film"
node capture.mjs "$W/tvimg"
rm -rf "$SITE_DIR/tvimg"; cp -R "$W/tvimg" "$SITE_DIR/tvimg"
python3 sound.py "$W"
node record.mjs "$W"
swiftc -O "$ROOT/tools/trailer/encode_web.swift" -o "$W/encode_web"
"$W/encode_web" "$W/frames" "$W/audio.wav" "$OUT"
echo "$OUT"
