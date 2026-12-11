#!/bin/sh
# Makes the trailer from the game itself: build/trailer/trailer.mp4 (75 s) and trailer15.mp4 (15 s).
# Needs the native build (cmake --build build) and a Mac with Swift (AVFoundation encodes the MP4).
set -e
cd "$(dirname "$0")/../.."
OUT=build/trailer
mkdir -p "$OUT/lang" "$OUT/kort"
cmake --build build --target msnt_trailer
swiftc -O -o "$OUT/encode" tools/trailer/encode.swift
./build/platform/sdl/msnt_trailer "$OUT/lang"
./build/platform/sdl/msnt_trailer "$OUT/kort" kort
"$OUT/encode" "$OUT/lang" "$OUT/trailer.mp4"
"$OUT/encode" "$OUT/kort" "$OUT/trailer15.mp4"
rm -f "$OUT/lang/frames.bin" "$OUT/kort/frames.bin"
