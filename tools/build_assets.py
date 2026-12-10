#!/usr/bin/env python3
"""Step 2 of the art pipeline: turn the captured art (assets/art/, from capture_art.py) into
8-bit data for the shells that draw the 256-colour frame (SDL desktop and Mac OS).

  * One palette per region (here: region 3, "Månsken vid tjärnen"). Index 0 is white and
    255 black, as the Mac requires. The other 254 colours come from median cut over every
    picture, refined with a few rounds of k-means. Figures, creatures and the GUI weigh more
    than the large backgrounds, so small important details keep their own colours.
  * Every picture is matched to the palette without dithering (the art is flat cartoon
    colour) and stored row by row as run-length codes, which suit both the flat art and a
    601's memory bandwidth:
        0x00         end of row
        0x01..0x7F   skip n transparent pixels
        0x80|n       n literal pixels follow (n 1..63)
        0x80 lo hi   n = lo + 256 hi literal pixels follow (long runs: one memcpy for a row
                     of opaque background instead of eleven)
        0xC0|n       n pixels of the following colour (n 1..63)
        0xC0 lo hi c n pixels of colour c
    Runs of one colour shorter than FILL_MIN stay in the literal, so that the 601 makes fewer,
    longer copies. Each picture also records `solid`: the first row from which every row is
    opaque across the whole width, so layers behind it can stop drawing there.
  * Output: platform/common/art_data.c and art_data.h (committed, like font_data.c).

Standard library only. Usage: python3 tools/build_assets.py
"""
import json
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = os.path.join(ROOT, "assets", "art")
OUT_C = os.path.join(ROOT, "platform", "common", "art_data.c")
OUT_H = os.path.join(ROOT, "platform", "common", "art_data.h")

ALPHA_MIN = 128
IMPORTANT = {"char", "creature", "item", "gui", "log", "lily"}  # weighed more when choosing colours
WEIGHT = 8

# Poses captured for every character, in capture order; scene.c uses these offsets.
POSES = ["idle0", "idle1", "idle2", "idle3"] + [f"walk{i}" for i in range(8)] + [f"run{i}" for i in range(8)] + \
    ["up", "down", "attack0", "attack1", "attack2", "blow", "slide", "pound", "hurt", "scare", "scareup"] + \
    [f"flee{i}" for i in range(6)] + [f"hide{i}" for i in range(4)] + [f"peek{i}" for i in range(4)] + \
    [f"sink{i}" for i in range(6)]  # (the last four kinds: Mosslurven only)


# ---------------------------------------------------------------- PNG (8-bit RGBA, as written by capture_art.py)

def read_png(path):
    data = open(path, "rb").read()
    assert data[:8] == b"\x89PNG\r\n\x1a\n", path
    pos, idat, w = 8, b"", 0
    while pos < len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            w, h, depth, ctype = struct.unpack(">IIBB", body[:10])
            assert depth == 8 and ctype == 6, path + ": expected 8-bit RGBA"
        elif kind == b"IDAT":
            idat += body
        pos += 12 + n
    raw = zlib.decompress(idat)
    stride = w * 4
    out = bytearray(w * h * 4)
    prev = bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - 4] if i >= 4 else 0
            b = prev[i]
            c = prev[i - 4] if i >= 4 else 0
            if f == 1:
                line[i] = (line[i] + a) & 255
            elif f == 2:
                line[i] = (line[i] + b) & 255
            elif f == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        out[y * stride:(y + 1) * stride] = line
        prev = line
    return w, h, bytes(out)


# ---------------------------------------------------------------- palette

def median_cut(colours, n):
    """colours: list of ((r, g, b), weight). Returns n average colours."""
    boxes = [colours]
    while len(boxes) < n:
        best, best_score = None, -1
        for i, b in enumerate(boxes):
            if len(b) < 2:
                continue
            rng = max(max(c[0][k] for c in b) - min(c[0][k] for c in b) for k in range(3))
            score = rng * sum(c[1] for c in b) ** 0.5
            if score > best_score:
                best, best_score = i, score
        if best is None:
            break
        b = boxes.pop(best)
        ranges = [max(c[0][k] for c in b) - min(c[0][k] for c in b) for k in range(3)]
        k = ranges.index(max(ranges))
        b.sort(key=lambda c: c[0][k])
        total, acc, cut = sum(c[1] for c in b), 0, 1
        for i, c in enumerate(b):
            acc += c[1]
            if acc >= total / 2:
                cut = max(1, min(len(b) - 1, i + 1))
                break
        boxes += [b[:cut], b[cut:]]
    return [average(b) for b in boxes]


def average(box):
    t = sum(c[1] for c in box)
    return tuple(round(sum(c[0][k] * c[1] for c in box) / t) for k in range(3))


def nearest(pal, c):
    best, bd = 0, 1 << 30
    for i, p in enumerate(pal):
        d = (p[0] - c[0]) ** 2 * 3 + (p[1] - c[1]) ** 2 * 4 + (p[2] - c[2]) ** 2 * 2
        if d < bd:
            best, bd = i, d
    return best


def build_palette(images):
    counts = {}
    for img in images:
        w, h, px = img["pixels"]
        weight = WEIGHT if img["kind"] in IMPORTANT else 1
        for i in range(0, len(px), 4):
            if px[i + 3] >= ALPHA_MIN:
                c = (px[i], px[i + 1], px[i + 2])
                counts[c] = counts.get(c, 0) + weight
    # merge near-identical colours (antialiasing) to keep the search small
    merged = {}
    for (r, g, b), n in counts.items():
        k = (r >> 3, g >> 3, b >> 3)
        e = merged.setdefault(k, [0, 0, 0, 0])
        e[0] += r * n; e[1] += g * n; e[2] += b * n; e[3] += n
    colours = [((e[0] / e[3], e[1] / e[3], e[2] / e[3]), e[3]) for e in merged.values()]
    pal = median_cut(colours, 254)
    for _ in range(4):  # k-means refinement
        sums = [[0, 0, 0, 0] for _ in pal]
        for c, n in colours:
            s = sums[nearest(pal, c)]
            s[0] += c[0] * n; s[1] += c[1] * n; s[2] += c[2] * n; s[3] += n
        pal = [tuple(round(s[k] / s[3]) for k in range(3)) if s[3] else p for s, p in zip(sums, pal)]
    pal = sorted(set(pal), key=lambda c: (c[0] * 3 + c[1] * 4 + c[2] * 2))
    pal = [c for c in pal if c not in ((255, 255, 255), (0, 0, 0))]
    while len(pal) < 254:
        pal.append(pal[-1])
    return [(255, 255, 255)] + pal[:254] + [(0, 0, 0)]


# ---------------------------------------------------------------- encoding

def encode(img, pal, cache):
    w, h, px = img["pixels"]
    rows = []
    img["solid"] = h
    for y in range(h):
        idx = []
        for x in range(w):
            o = (y * w + x) * 4
            if px[o + 3] < ALPHA_MIN:
                idx.append(None)
            else:
                k = (px[o] >> 3) << 10 | (px[o + 1] >> 3) << 5 | px[o + 2] >> 3
                i = cache.get(k)
                if i is None:
                    i = cache[k] = nearest(pal, (px[o] & 0xF8 | 4, px[o + 1] & 0xF8 | 4, px[o + 2] & 0xF8 | 4))
                idx.append(i)
        out = bytearray()
        x = 0
        while x < w:
            if idx[x] is None:
                n = 0
                while x < w and idx[x] is None:
                    x += 1; n += 1
                if x >= w:
                    break  # trailing transparency needs no code
                while n > 0:
                    k = min(n, 127); out.append(k); n -= k
                continue
            # opaque segment up to the next transparent pixel
            end = x
            while end < w and idx[end] is not None:
                end += 1
            lit = []
            while x < end:
                run = 1
                while x + run < end and idx[x + run] == idx[x]:
                    run += 1
                if run >= FILL_MIN:
                    if lit:
                        flush_literal(out, lit); lit = []
                    if run < 64:
                        out += bytes([0xC0 | run, idx[x]])
                    else:
                        out += bytes([0xC0, run & 255, run >> 8, idx[x]])
                    x += run
                else:
                    lit += idx[x:x + run]; x += run
            if lit:
                flush_literal(out, lit)
        out.append(0)
        rows.append(bytes(out))
        if None in idx:
            img["solid"] = h
        elif img["solid"] == h:
            img["solid"] = y
    return rows


FILL_MIN = 32


def flush_literal(out, lit):
    if len(lit) < 64:
        out.append(0x80 | len(lit))
    else:
        out += bytes([0x80, len(lit) & 255, len(lit) >> 8])
    out += bytes(lit)


# ---------------------------------------------------------------- output

def c_name(name):
    return "ART_" + name.upper()


def main():
    manifest = json.load(open(os.path.join(ART, "manifest.json")))
    images = manifest["images"]
    for img in images:
        img["pixels"] = read_png(os.path.join(ART, img["name"] + ".png"))
    print("palette …")
    pal = build_palette(images)
    print("encoding …")
    cache = {}
    data = bytearray()
    row_offsets = []
    table = []
    for img in images:
        rows = encode(img, pal, cache)
        first_row = len(row_offsets)
        for r in rows:
            row_offsets.append(len(data))
            data += r
        table.append((img, first_row))

    for who in ("lasse", "majken", "moss"):
        names = [i["pose"] for i in images if i.get("who") == who and i["kind"] == "char"]
        assert names == POSES[:len(names)], who

    logs = [i for i in images if i["kind"] == "log"]
    fgs = [i for i in images if i["kind"] == "fg"]
    lilies = [i for i in images if i["kind"] == "lily"]
    with open(OUT_H, "w") as f:
        f.write("/* Generated by tools/build_assets.py from assets/art/ – do not edit. */\n")
        f.write("#ifndef MSNT_ART_DATA_H\n#define MSNT_ART_DATA_H\n\n#include <stdint.h>\n#include \"render8.h\"\n\n")
        f.write("typedef struct {\n    int16_t w, h;\n    int16_t ox, oy; /* pixel of the anchor (the thing's position) */\n"
                "    int16_t solid; /* rows from here down are opaque across the whole width (h: none) */\n"
                "    uint32_t row; /* first entry in ART_ROWS */\n} art_sprite;\n\n")
        f.write("enum {\n")
        for img, _ in table:
            f.write(f"    {c_name(img['name'])},\n")
        f.write("    ART_COUNT\n};\n\n")
        f.write("enum {\n" + "".join(f"    POSE_{p.upper()} = {i},\n" for i, p in enumerate(POSES)) + "};\n\n")
        f.write(f"#define ART_LOG_COUNT {len(logs)}\n#define ART_FG_COUNT {len(fgs)}\n#define ART_LILY_COUNT {len(lilies)}\n")
        f.write(f"#define ART_BG_LAYERS 5\n#define ART_BG_PERIOD {images[[i['name'] for i in images].index('bg0')]['w']}\n")
        for who, d in manifest["chars"].items():
            f.write(f"#define ART_{who.upper()}_STRIDE {d['stride']}\n#define ART_{who.upper()}_WALK {d['walkMax']}\n"
                    f"#define ART_{who.upper()}_RUN {d['runMax']}\n")
        g = manifest["gui"]
        f.write(f"#define ART_GUI_HAND_X {g['hand'][0]}\n#define ART_GUI_HAND_Y {g['hand'][1]}\n#define ART_GUI_HAND_LEN {g['hand'][2]}\n")
        f.write(f"#define ART_GUI_SOUNDS_X {g['sounds'][0]}\n#define ART_GUI_SOUNDS_Y {g['sounds'][1]}\n")
        f.write(f"#define ART_GUI_NIGHT_X {g['night'][0]}\n#define ART_GUI_NIGHT_Y {g['night'][1]}\n\n")
        f.write("/* Parallax of the background layers, in 1/100. */\nextern const uint8_t ART_BG_PARALLAX[ART_BG_LAYERS];\n")
        far = next(i for i in images if i["name"] == "far")
        mid = next(i for i in images if i["name"] == "mid")
        f.write("/* Low detail: ART_FAR (sky and layers 0-1) and ART_MID (layers 2-3) instead of them. */\n")
        f.write(f"#define ART_FAR_PARALLAX {round(far['parallax'] * 100)}\n#define ART_MID_PARALLAX {round(mid['parallax'] * 100)}\n")
        f.write("extern const art_sprite ART_SPRITES[ART_COUNT];\nextern const uint32_t ART_ROWS[];\nextern const uint8_t ART_DATA[];\n")
        f.write("extern const rgb8 ART_PALETTE[256];\n\n#endif\n")

    with open(OUT_C, "w") as f:
        f.write("/* Generated by tools/build_assets.py from assets/art/ – do not edit. */\n#include \"art_data.h\"\n\n")
        f.write("const rgb8 ART_PALETTE[256] = {\n")
        for i in range(0, 256, 4):
            f.write("    " + " ".join("{ %d, %d, %d }," % c for c in pal[i:i + 4]) + "\n")
        f.write("};\n\n")
        par = [round(next(i for i in images if i["name"] == f"bg{k}")["parallax"] * 100) for k in range(5)]
        f.write("const uint8_t ART_BG_PARALLAX[ART_BG_LAYERS] = { " + ", ".join(map(str, par)) + " };\n\n")
        f.write("const art_sprite ART_SPRITES[ART_COUNT] = {\n")
        for img, first in table:
            f.write(f"    {{ {img['w']}, {img['h']}, {img['ox']}, {img['oy']}, {img['solid']}, {first} }}, /* {img['name']} */\n")
        f.write("};\n\nconst uint32_t ART_ROWS[] = {\n")
        for i in range(0, len(row_offsets), 10):
            f.write("    " + ", ".join(map(str, row_offsets[i:i + 10])) + ",\n")
        f.write("};\n\nconst uint8_t ART_DATA[] = {\n")
        for i in range(0, len(data), 24):
            f.write("    " + ",".join(map(str, data[i:i + 24])) + ",\n")
        f.write("};\n")
    print(f"{len(images)} images, {len(data)} bytes of pixel codes, {len(row_offsets)} rows")


if __name__ == "__main__":
    main()
