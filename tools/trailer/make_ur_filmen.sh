#!/bin/sh
# Three short trailers cut from the films of the whole game (docs/FILMER.md, "Trailrar ur filmerna"):
#   filmer/trailrar/Hela_natten_pa_en_minut.mp4   1920 x 1080, about a minute
#   filmer/trailrar/Forr_och_nu.mp4               1920 x 1080, about 40 s
#   filmer/trailrar/Kort_1.mp4 … Kort_4.mp4       1080 x 1920 (standing), 13–15 s each
# Needs the two films (tools/film/make.sh) and Swift. H.264, for sharing.
#   make_ur_filmen.sh [natt] [forr] [kort]    (without arguments: all)
set -e
cd "$(dirname "$0")/../.."
OUT=build/trailer3 FILM=build/film FILMER=filmer/trailrar
mkdir -p "$OUT" "$FILM" "$FILMER"
swiftc -O -o "$OUT/ur_filmen" tools/trailer/ur_filmen.swift
[ -x "$FILM/encode_stream" ] || swiftc -O -o "$FILM/encode_stream" tools/film/encode_stream.swift
[ -x "$FILM/mux" ] || swiftc -O -o "$FILM/mux" tools/film/mux.swift
cmake --build build --target msnt_music_wav >/dev/null
./build/msnt_music_wav "$OUT/musik.wav" >/dev/null
# where the end screen comes in the web film, for "natt" (ur_filmen.swift): SLUT=<picture>, or
# endAt in what tools/film/game.mjs wrote beside the film's pictures
if [ -z "$SLUT" ] && [ -f "$FILM/webb/bild.mp4.json" ]; then
    SLUT=$(python3 -c 'import json, sys; e = json.load(open(sys.argv[1])).get("endAt", -1); print(e if e > 0 else "")' "$FILM/webb/bild.mp4.json")
fi
case $SLUT in '' | *[!0-9]*) SLUT= ;; *) export SLUT ;; esac
WEB=filmer/hela-spelet/Midsommarnattens_tjuv_webb.mp4 MAC=filmer/hela-spelet/Midsommarnattens_tjuv_Mac.mp4
make() { # <mode …> <name> <Mbit/s>
    name=$1 mbit=$2; shift 2
    "$OUT/ur_filmen" "$@" "$WEB" "$MAC" "$OUT/musik.wav" "$OUT/$name.wav" | "$FILM/encode_stream" "$OUT/$name.bild.mp4" 50 h264 "$mbit"
    "$FILM/mux" "$OUT/$name.bild.mp4" "$OUT/$name.wav" 0 "$FILMER/$name.mp4"
    rm -f "$OUT/$name.bild.mp4" "$OUT/$name.wav"
}
all=${1:-natt forr kort}
fel=0
for what in $all; do
    case $what in
    natt) if [ -z "$SLUT" ]; then # (the others do not need it: they are made all the same)
              echo "hoppar över natt: vet inte var slutskärmen kommer i webbfilmen. Gör den med tools/film/make.sh ($FILM/webb/bild.mp4.json) eller sätt SLUT=<bild>" >&2
              fel=1
              continue
          fi
          make Hela_natten_pa_en_minut 16 natt ;;
    forr) make Forr_och_nu 16 forr ;;
    kort) for n in 0 1 2 3; do make "Kort_$((n + 1))" 12 kort $n; done ;;
    esac
done
ls -la "$FILMER"/*.mp4 || true
exit $fel
