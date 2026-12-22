#!/bin/sh
# Makes one of the films, with a voice telling how (macOS's Swedish voice Alva):
#   telefoner: Lasse and Mosslurven in front of the tv, then the computer, with phones as game pads
#   dator: at a computer, alone or two at one keyboard, with the phones named as a way too
#   tools/film/make_rost.sh <work dir> [telefoner|dator] [out.mp4]   (out: filmer/forklarar/<film>.mp4)
# Needs build-web (the game, with MSNT_DEBUG), build/msnt_music_wav and a Chromium-like browser
# (CHROME=…; else Google Chrome, or Playwright's Chromium); everything is made in <work dir>.
set -e
W=${1:?work dir}; mkdir -p "$W"; W=$(cd "$W" && pwd); FILM=${2:-telefoner}; ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT=${3:-$ROOT/filmer/forklarar/$FILM.mp4}
mkdir -p "$(dirname "$OUT")"
case $FILM in
  telefoner) PAGE=film.html; SRC=telefoner.html; SCRIPT=manus.txt ;;
  dator) PAGE=dator.html; SRC=dator.html; SCRIPT=manus_dator.txt ;;
  *) echo "okänd film: $FILM (telefoner eller dator)"; exit 2 ;;
esac
if [ -z "$CHROME" ]; then
  CHROME="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
  [ -x "$CHROME" ] || CHROME=$(ls -d "$HOME"/Library/Caches/ms-playwright/chromium-*/chrome-mac*/*.app/Contents/MacOS/* 2>/dev/null | head -1)
fi
PORT=${PORT:-8652}; CDP_PORT=${CDP_PORT:-9336}; export CDP_PORT SITE="http://127.0.0.1:$PORT/"
mkdir -p "$W/voice"
rm -f "$W"/voice/v*.wav
# the voice, a line at a time
i=0
while IFS= read -r line; do
  i=$((i + 1))
  say -v Alva -r 168 -o "$W/voice/v$i.aiff" "$line"
  afconvert -f WAVE -d LEI16@44100 -c 1 "$W/voice/v$i.aiff" "$W/voice/v$i.wav"
done < "$ROOT/tools/film/$SCRIPT"
# the music under it
"$ROOT/build/msnt_music_wav" "$W/musik.wav" > /dev/null
afconvert -f WAVE -d LEI16@44100 -c 1 "$W/musik.wav" "$W/musik44.wav"
# the site, the film page beside the game, and a browser to drive
SITE_DIR="$ROOT/build-web/site"
cp "$ROOT/tools/film/$SRC" "$SITE_DIR/$PAGE"
python3 -m http.server "$PORT" --bind 127.0.0.1 --directory "$SITE_DIR" > /dev/null 2>&1 & SRV=$!
"$CHROME" --headless=new --remote-debugging-port="$CDP_PORT" --user-data-dir="$W/chrome" --hide-scrollbars --mute-audio about:blank > /dev/null 2>&1 & CHR=$!
trap 'kill $SRV $CHR 2>/dev/null; rm -rf "$SITE_DIR/$PAGE" "$SITE_DIR/tvimg" "$SITE_DIR/img"' EXIT
sleep 2
cd "$ROOT/tools/film"
# the game on the screens: the two-player chase for both, and for dator the story book, one
# player and the pause
node capture.mjs "$W/tvimg"
[ "$FILM" = dator ] && node capture_dator.mjs "$W/img"
rm -rf "$SITE_DIR/tvimg" "$SITE_DIR/img"
cp -R "$W/tvimg" "$SITE_DIR/tvimg"
[ "$FILM" = dator ] && cp -R "$W/img" "$SITE_DIR/img"
python3 sound.py "$W" "$FILM"
node record.mjs "$W" "$PAGE"
swiftc -O "$ROOT/tools/trailer/encode_web.swift" -o "$W/encode_web"
"$W/encode_web" "$W/frames" "$W/audio.wav" "$OUT"
echo "$OUT"
