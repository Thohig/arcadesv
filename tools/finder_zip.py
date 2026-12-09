#!/usr/bin/env python3
"""Packs a Retro68 application as a zip the way the macOS Finder does: the data fork as the
file itself and resource fork plus Finder info as an AppleDouble file in __MACOSX/. Emulators
such as Infinite Mac unpack such zips with both forks intact.

Usage: finder_zip.py <build dir> <target name> "<name on the Mac>" <out.zip>
"""
import os
import sys
import zipfile

build, target, name, out = sys.argv[1:5]
data = os.path.join(build, target + ".ad")  # Retro68: data fork
double = os.path.join(build, "%" + target + ".ad")  # Retro68: AppleDouble header and resource fork
with open(double, "rb") as f:
    if f.read(4) != b"\x00\x05\x16\x07":
        sys.exit(double + " is not an AppleDouble file")
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    z.write(data, name)
    z.write(double, "__MACOSX/._" + name)
