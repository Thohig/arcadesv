#!/usr/bin/env python3
"""Step 2 of the art pipeline: turn the captured art (assets/art/, from capture_art.py) into
8-bit data for the shells that draw the 256-colour frame (SDL desktop and Mac OS).

  * One palette per region (docs/planer/PLAN_SPELET.md, decision 3). Index 0 is white and 255
    black, as the Mac requires. Indices 1..FIXED are the same in every region: they come from
    the pictures every region shares (figures, creatures, items, the GUI), and those pictures
    use only them, so they look the same everywhere. The rest of each palette comes from that
    region's own pictures (sky, background layers, and its levels' ground, logs, pads,
    foreground and decor). Colours come from median cut, refined with a few rounds of k-means;
    figures, creatures and the GUI weigh more, so small important details keep their colours.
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
  * The pictures every region shares are built into the program; each region's own pictures
    are a block of their own, split in parts (PARTS: midsommar, Christmas, each pair's pages in
    each season), so that a Mac holds only what one region shows (art_region_open). Output, all
    committed like font_data.c:
      platform/common/art_data.c, art_data.h   the shared pictures and every picture's table
      platform/common/art_regions.c            every region's block, built in (SDL, the bench)
      platform/mac/art_r<slot>_<part>.bin      one part of a region's block for the Mac's resource fork:
                                                 "ARTR", rows n (u32), n row offsets (u32), the
                                                 codes; all big-endian, as a PowerPC reads them

Standard library only. Usage: python3 tools/bilder/build_assets.py
"""
import json
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ART = os.path.join(ROOT, "assets", "art")
OUT_C = os.path.join(ROOT, "platform", "common", "art_data.c")
OUT_H = os.path.join(ROOT, "platform", "common", "art_data.h")
OUT_REGIONS_C = os.path.join(ROOT, "platform", "common", "art_regions.c")
OUT_REGION_BIN = os.path.join(ROOT, "platform", "mac", "art_r{}_{}.bin")
# A region's own pictures are split in parts, so that a Mac holds only what it shows: the
# midsommar night's (0), the Christmas night's (1), and the story pages of one pair in one
# season (2 + 2 * pair + christmas). docs/planer/PLAN_SPELET.md, "Minne på Mac".
PARTS = 2 + 2 * 3


def part_of(img):
    jul = 1 if img.get("jul") else 0
    if img["kind"] != "page":
        return jul
    pair = 2 if "_p2" in img["name"] else 1 if "_p1" in img["name"] else 0
    return 2 + 2 * pair + jul

ALPHA_MIN = 128
IMPORTANT = {"char", "creature", "item", "gui", "log", "lily"}  # weighed more when choosing colours
WEIGHT = 8
REGION_KINDS = {"sky", "bg", "bgmerge", "ground", "log", "lily", "fg", "deco", "page"}  # a region's own pictures (and its story pages')
FIXED = 96  # palette entries shared by every region

# Poses captured for every character, in capture order; scene.c uses these offsets.
POSES = ["idle0", "idle1", "idle2", "idle3"] + [f"walk{i}" for i in range(8)] + [f"run{i}" for i in range(8)] + \
    ["up", "down", "attack0", "attack1", "attack2", "blow", "slide", "pound", "hurt", "scare", "scareup"] + \
    [f"flee{i}" for i in range(6)] + [f"hide{i}" for i in range(4)] + [f"peek{i}" for i in range(4)] + \
    [f"sink{i}" for i in range(6)] + ["sit", "sad0", "sad1", "give"] + [f"dance{i}" for i in range(4)]  # (the last kinds: Mosslurven only)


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


def nearest(choices, c):
    """choices: list of (palette index, colour)."""
    best, bd = 0, 1 << 30
    for i, p in choices:
        d = (p[0] - c[0]) ** 2 * 3 + (p[1] - c[1]) ** 2 * 4 + (p[2] - c[2]) ** 2 * 2
        if d < bd:
            best, bd = i, d
    return best


def quantize(images, n):
    """n colours for the pictures, by median cut and k-means; fewer if they have fewer."""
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
    for (r, g, b), n_ in counts.items():
        k = (r >> 3, g >> 3, b >> 3)
        e = merged.setdefault(k, [0, 0, 0, 0])
        e[0] += r * n_; e[1] += g * n_; e[2] += b * n_; e[3] += n_
    colours = [((e[0] / e[3], e[1] / e[3], e[2] / e[3]), e[3]) for e in merged.values()]
    pal = median_cut(colours, n)
    for _ in range(4):  # k-means refinement
        sums = [[0, 0, 0, 0] for _ in pal]
        idx = list(enumerate(pal))
        for c, w in colours:
            s_ = sums[nearest(idx, c)]
            s_[0] += c[0] * w; s_[1] += c[1] * w; s_[2] += c[2] * w; s_[3] += w
        pal = [tuple(round(s_[k] / s_[3]) for k in range(3)) if s_[3] else p for s_, p in zip(sums, pal)]
    pal = sorted(set(pal), key=lambda c: (c[0] * 3 + c[1] * 4 + c[2] * 2))
    return [c for c in pal if c not in ((255, 255, 255), (0, 0, 0))]


def pad(cols, n):
    cols = list(cols[:n])
    while len(cols) < n:
        cols.append(cols[-1] if cols else (128, 128, 128))
    return cols


# ---------------------------------------------------------------- encoding

def encode(img, choices, cache):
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
                    i = cache[k] = nearest(choices, (px[o] & 0xF8 | 4, px[o + 1] & 0xF8 | 4, px[o + 2] & 0xF8 | 4))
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

def winter_colour(c):
    """The Christmas night's colour for a region's colour: platform/common/scene.c, winter_colour."""
    r, g, b = (v / 255 for v in c)
    mx, mn = max(r, g, b), min(r, g, b)
    l, dd, hue = (mx + mn) / 2, mx - mn, 0.0
    sat = 0 if dd == 0 else dd / (1 - abs(2 * l - 1))
    if dd > 0:
        hue = 60 * ((g - b) / dd) if mx == r else 60 * ((b - r) / dd + 2) if mx == g else 60 * ((r - g) / dd + 4)
        if hue < 0:
            hue += 360
    H, S, L = hue, sat * 0.8, l
    if 55 <= hue <= 175 and sat > 0.1:
        if l >= 0.3:
            H, S, L = 212, 0.32, min(0.96, 0.84 + (l - 0.3) * 0.2)
        else:
            H, S, L = 168, sat * 0.45, l * 0.92
    elif 25 <= hue < 55 and l > 0.62 and sat < 0.75:
        H, S, L = 214, 0.25, 0.9
    cc = (1 - abs(2 * L - 1)) * S
    x = cc * (1 - abs((H / 60) % 2 - 1))
    m = L - cc / 2
    R, G, B = [(cc, x, 0), (x, cc, 0), (0, cc, x), (0, x, cc), (x, 0, cc), (cc, 0, x)][min(5, int(H // 60))]
    return tuple(int((v + m) * 255 + 0.5) for v in (R, G, B))


def c_name(name):
    return "ART_" + name.upper()


def main():
    manifest = json.load(open(os.path.join(ART, "manifest.json")))
    images = manifest["images"]
    levels = manifest["levels"]
    regions = manifest["regions"]  # in the order they were captured: the slots of ART_REGION
    for img in images:
        img["pixels"] = read_png(os.path.join(ART, img["name"] + ".png"))
        if img["kind"] in REGION_KINDS:
            img["region"] = img.get("region", levels[img["level"]]["region"] if "level" in img else None)
    # the shared pictures first, then each region's own together (stable: the order within
    # each group, which scene.c relies on, stays as captured)
    images.sort(key=lambda i: regions.index(i["region"]) if i["kind"] in REGION_KINDS else -1)
    common = [i for i in images if i["kind"] not in REGION_KINDS]
    print("palette …")
    # the Christmas night's pictures (docs/JUL.md, "jul" in the manifest) are drawn with the
    # colours the others chose: they leave the palettes, and so every other picture, as they were
    fixed = pad(quantize([i for i in common if not i.get("jul")], FIXED), FIXED)
    palettes = {}
    for r in regions:
        own = quantize([i for i in images if i["kind"] in REGION_KINDS and i["region"] == r and not i.get("jul")], 254 - FIXED)
        own = [c for c in own if c not in fixed]
        palettes[r] = [(255, 255, 255)] + fixed + pad(own, 254 - FIXED) + [(0, 0, 0)]
    print("encoding …")
    common_choices = list(enumerate([(255, 255, 255)] + fixed)) + [(255, (0, 0, 0))]
    caches = {}
    blocks = {None: (bytearray(), [])}  # (region, part) (None: shared) -> (codes, row offsets)
    for r in regions:
        for part in range(PARTS):
            blocks[(r, part)] = (bytearray(), [])
    table = []
    for img in images:
        r = img.get("region") if img["kind"] in REGION_KINDS else None
        choices = common_choices if r is None else list(enumerate(palettes[r]))
        key = r
        if r is not None and img.get("jul") and img["kind"] == "page":
            # a Christmas page is shown only in the Christmas night's colours, where the Mac has
            # wintered the region's own (scene.c, scene_palette): it is drawn with those
            choices = [(k, winter_colour(c) if FIXED < k < 255 else c) for k, c in choices]
            key = (r, "winter")
        rows = encode(img, choices, caches.setdefault(key, {}))
        part = 0 if r is None else part_of(img)
        data, row_offsets = blocks[None if r is None else (r, part)]
        first_row = len(row_offsets)
        for row in rows:
            row_offsets.append(len(data))
            data += row
        table.append((img, first_row, -1 if r is None else regions.index(r), part))
    data, row_offsets = blocks[None]

    for who in ("lasse", "majken", "moss", "stina"):
        names = [i["pose"] for i in images if i.get("who") == who and i["kind"] == "char"]
        assert names == POSES[:len(names)], who

    ids = {img["name"]: k for k, (img, _, _, _) in enumerate(table)}

    def first(kind, **match):
        found = [i for i in images if i["kind"] == kind and all(i.get(k) == v for k, v in match.items())]
        found.sort(key=lambda i: i.get("index", 0))
        for a, b in zip(found, found[1:]):
            assert ids[b["name"]] == ids[a["name"]] + 1, (kind, match)  # consecutive
        return (ids[found[0]["name"]] if found else -1), len(found)

    def bgset(tag, r):
        if f"sky{tag}_r{r}" not in ids:
            return (-1, -1, -1, -1)
        assert [ids[f"bg{k}{tag}_r{r}"] for k in range(5)] == list(range(ids[f"bg0{tag}_r{r}"], ids[f"bg0{tag}_r{r}"] + 5))
        return (ids[f"sky{tag}_r{r}"], ids[f"bg0{tag}_r{r}"], ids[f"far{tag}_r{r}"], ids[f"mid{tag}_r{r}"])

    region_rows = []
    for r in regions:
        region_rows.append((r,) + tuple(bgset(tag, r) for tag in ("", "_b", "_t", "_e")))
    level_rows = []
    for lv in levels:
        L = lv["index"]
        g = ids.get(f"ground_l{L}", -1)
        logs = first("log", level=L)
        lilies = first("lily", level=L)
        fgs = first("fg", level=L)
        decos = [i for i in images if i["kind"] == "deco" and i["level"] == L]
        deco = [(ids[d["name"]], round(d["parallax"] * 100)) for d in decos] + [(-1, 0)] * (2 - len(decos))
        level_rows.append((regions.index(lv["region"]), g, logs, lilies, fgs, deco))
    bg0 = next(i for i in images if i["name"] == f"bg0_r{regions[0]}")
    with open(OUT_H, "w") as f:
        f.write("/* Generated by tools/bilder/build_assets.py from assets/art/ – do not edit. */\n")
        f.write("#ifndef MSNT_ART_DATA_H\n#define MSNT_ART_DATA_H\n\n#include <stdint.h>\n#include \"render8.h\"\n\n")
        f.write("typedef struct {\n    int16_t w, h;\n    int16_t ox, oy; /* pixel of the anchor (the thing's position) */\n"
                "    int16_t solid; /* rows from here down are opaque across the whole width (h: none) */\n"
                "    int16_t region; /* slot in ART_REGION whose block holds it, or -1: shared (ART_DATA) */\n"
                "    int16_t part; /* which part of the region's block (ART_PART_*) */\n"
                "    uint32_t row; /* first entry in ART_ROWS, or in its part's rows */\n} art_sprite;\n\n")
        f.write("enum {\n")
        for img, _, _, _ in table:
            f.write(f"    {c_name(img['name'])},\n")
        f.write("    ART_COUNT\n};\n\n")
        f.write("enum {\n" + "".join(f"    POSE_{p.upper()} = {i},\n" for i, p in enumerate(POSES)) + "};\n\n")
        f.write("/* A set of backgrounds: the sky, five layers (bg0..bg4 follow each other), and the two\n"
                "   merged ones for slow Macs; -1: none. */\n")
        f.write("typedef struct {\n    int16_t sky, bg0, far, mid;\n} art_bgset;\n\n")
        f.write("/* A region's backgrounds, its bonus levels', and (Tjärnen) the title's, (Kullen) the end's. */\n")
        f.write("typedef struct {\n    int16_t region; /* 1..6 */\n    art_bgset bg, bonus, title, end;\n} art_region;\n\n")
        f.write("/* A level's own pictures: first id and count (-1 / 0: none). Ground -1: a ride. */\n")
        f.write("typedef struct {\n    int16_t region; /* slot in ART_REGION */\n    int16_t ground;\n"
                "    int16_t log0, logs, lily0, lilies, fg0, fgs;\n"
                "    int16_t deco[2], deco_parallax[2]; /* behind the level, slower than it (1/100) */\n} art_level;\n\n")
        f.write("/* The parts of a region's block: its midsommar pictures, its Christmas pictures, and the\n"
                "   story pages of one pair (0..2) in one season. */\n"
                f"#define ART_PARTS {PARTS}\n#define ART_PART_MIDSOMMAR 0\n#define ART_PART_JUL 1\n"
                "#define ART_PART_PAGES(pair, jul) (2 + 2 * (pair) + (jul))\n")
        f.write(f"#define ART_REGIONS {len(regions)}\n#define ART_LEVELS {len(levels)}\n#define ART_FIXED_COLOURS {FIXED}\n")
        f.write(f"#define ART_BG_LAYERS 5\n#define ART_BG_PERIOD {bg0['w']}\n")
        for who, d in manifest["chars"].items():
            f.write(f"#define ART_{who.upper()}_STRIDE {d['stride']}\n#define ART_{who.upper()}_WALK {d['walkMax']}\n"
                    f"#define ART_{who.upper()}_RUN {d['runMax']}\n")
        g = manifest["gui"]
        f.write(f"#define ART_GUI_HAND_X {g['hand'][0]}\n#define ART_GUI_HAND_Y {g['hand'][1]}\n#define ART_GUI_HAND_LEN {g['hand'][2]}\n")
        f.write(f"#define ART_GUI_WATCH_R {g['watch'][0]}\n#define ART_GUI_FACE_R {g['watch'][1]}\n")
        f.write(f"#define ART_GUI_SOUNDS_X {g['sounds'][0]}\n#define ART_GUI_SOUNDS_Y {g['sounds'][1]}\n\n")
        f.write("/* Parallax of the background layers, in 1/100. */\nextern const uint8_t ART_BG_PARALLAX[ART_BG_LAYERS];\n")
        far = next(i for i in images if i["kind"] == "bgmerge" and i["name"].startswith("far"))
        mid = next(i for i in images if i["kind"] == "bgmerge" and i["name"].startswith("mid"))
        f.write("/* Low detail: a region's far (sky and layers 0-3) and mid (layers 2-3) instead of them. */\n")
        f.write(f"#define ART_FAR_PARALLAX {round(far['parallax'] * 100)}\n#define ART_MID_PARALLAX {round(mid['parallax'] * 100)}\n")
        f.write("extern const art_sprite ART_SPRITES[ART_COUNT];\nextern const uint32_t ART_ROWS[];\nextern const uint8_t ART_DATA[];\n")
        f.write("extern const art_region ART_REGION[ART_REGIONS];\nextern const art_level ART_LEVEL[ART_LEVELS];\n")
        f.write("extern const rgb8 ART_PALETTES[ART_REGIONS][256];\n")
        f.write("/* The Christmas night's picture for each picture (<name>_jul), or -1: scene.c draws it instead. */\n"
                "extern const int16_t ART_JUL_OF[ART_COUNT];\n\n")
        f.write("/* A region's own pictures: row offsets into its codes, as ART_ROWS into ART_DATA. */\n"
                "typedef struct {\n    const uint32_t *rows;\n    const uint8_t *data;\n} art_region_pixels;\n\n"
                "/* Makes part `part` of region slot's pictures available. The midsommar part lets every\n"
                "   part held before go (a new region); another part lets the one before it of its kind\n"
                "   go (the Christmas part, or one pair's pages). 0, or -1 if they could not be had (then\n"
                "   those pictures are not drawn). Built in (art_regions.c) or read from the Mac's\n"
                "   resource fork (platform/mac/art_res.c). */\n"
                "int art_region_open(int slot, int part, art_region_pixels *out);\n\n#endif\n")

    with open(OUT_C, "w") as f:
        f.write("/* Generated by tools/bilder/build_assets.py from assets/art/ – do not edit. */\n#include \"art_data.h\"\n\n")
        f.write("const rgb8 ART_PALETTES[ART_REGIONS][256] = {\n")
        for r in regions:
            f.write("    {\n")
            pal = palettes[r]
            for i in range(0, 256, 4):
                f.write("        " + " ".join("{ %d, %d, %d }," % c for c in pal[i:i + 4]) + "\n")
            f.write("    },\n")
        f.write("};\n\n")
        par = [round(next(i for i in images if i["name"] == f"bg{k}_r{regions[0]}")["parallax"] * 100) for k in range(5)]
        f.write("const uint8_t ART_BG_PARALLAX[ART_BG_LAYERS] = { " + ", ".join(map(str, par)) + " };\n\n")
        f.write("const art_region ART_REGION[ART_REGIONS] = {\n")
        for row in region_rows:
            f.write("    { %d, " % row[0] + ", ".join("{ %d, %d, %d, %d }" % s for s in row[1:]) + " },\n")
        f.write("};\n\nconst art_level ART_LEVEL[ART_LEVELS] = {\n")
        for slot, g, logs, lilies, fgs, deco in level_rows:
            f.write(f"    {{ {slot}, {g}, {logs[0]}, {logs[1]}, {lilies[0]}, {lilies[1]}, {fgs[0]}, {fgs[1]}, "
                    f"{{ {deco[0][0]}, {deco[1][0]} }}, {{ {deco[0][1]}, {deco[1][1]} }} }},\n")
        f.write("};\n\nconst art_sprite ART_SPRITES[ART_COUNT] = {\n")
        for img, first_row, slot, part in table:
            f.write(f"    {{ {img['w']}, {img['h']}, {img['ox']}, {img['oy']}, {img['solid']}, {slot}, {part}, {first_row} }}, /* {img['name']} */\n")
        f.write("};\n\nconst int16_t ART_JUL_OF[ART_COUNT] = {\n")
        jul_of = [ids.get(img["name"] + "_jul", -1) for img, _, _, _ in table]
        for i in range(0, len(jul_of), 16):
            f.write("    " + ", ".join(map(str, jul_of[i:i + 16])) + ",\n")
        f.write("};\n\nconst uint32_t ART_ROWS[] = {\n")
        for i in range(0, len(row_offsets), 10):
            f.write("    " + ", ".join(map(str, row_offsets[i:i + 10])) + ",\n")
        f.write("};\n\nconst uint8_t ART_DATA[] = {\n")
        for i in range(0, len(data), 24):
            f.write("    " + ",".join(map(str, data[i:i + 24])) + ",\n")
        f.write("};\n")
    with open(OUT_REGIONS_C, "w") as f:
        f.write("/* Generated by tools/bilder/build_assets.py from assets/art/ – do not edit.\n"
                "   Every region's own pictures, built into the program (SDL, the bench). The Mac reads one\n"
                "   region's parts at a time from its resource fork instead (platform/mac/art_res.c). */\n"
                "#include \"art_data.h\"\n\n")
        for k, r in enumerate(regions):
            for part in range(PARTS):
                rdata, rrows = blocks[(r, part)]
                f.write(f"static const uint32_t ROWS_{k}_{part}[] = {{\n    0,\n")  # never empty
                for i in range(0, len(rrows), 10):
                    f.write("    " + ", ".join(map(str, rrows[i:i + 10])) + ",\n")
                f.write(f"}};\n\nstatic const uint8_t DATA_{k}_{part}[] = {{\n    0,\n")
                for i in range(0, len(rdata), 24):
                    f.write("    " + ",".join(map(str, rdata[i:i + 24])) + ",\n")
                f.write("};\n\n")
        f.write("static const art_region_pixels BLOCKS[ART_REGIONS][ART_PARTS] = {\n")
        for k in range(len(regions)):
            f.write("    { " + ", ".join(f"{{ ROWS_{k}_{part} + 1, DATA_{k}_{part} + 1 }}" for part in range(PARTS)) + " },\n")
        f.write("};\n\nint art_region_open(int slot, int part, art_region_pixels *out)\n{\n"
                "    if (slot < 0 || slot >= ART_REGIONS || part < 0 || part >= ART_PARTS) return -1;\n"
                "    *out = BLOCKS[slot][part];\n    return 0;\n}\n")
    for old in os.listdir(os.path.dirname(OUT_REGION_BIN)):  # the blocks before they were split, and parts no longer there
        if old.startswith("art_r") and old.endswith(".bin"):
            os.remove(os.path.join(os.path.dirname(OUT_REGION_BIN), old))
    for k, r in enumerate(regions):
        for part in range(PARTS):
            rdata, rrows = blocks[(r, part)]
            with open(OUT_REGION_BIN.format(k, part), "wb") as f:
                f.write(b"ARTR" + struct.pack(">I", len(rrows)) + b"".join(struct.pack(">I", o) for o in rrows) + rdata)
    sizes = ", ".join(f"region {r}: " + "/".join(str(len(blocks[(r, part)][0])) for part in range(PARTS)) for r in regions)
    print(f"{len(images)} images; shared: {len(data)} bytes of pixel codes, {len(row_offsets)} rows; {sizes}; "
          f"{len(levels)} levels")


if __name__ == "__main__":
    main()
