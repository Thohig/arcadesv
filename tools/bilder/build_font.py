#!/usr/bin/env python3
"""Render a 1-bit bitmap font to C source for the 8-bit renderer.

Usage: build_font.py output.c [size] [preview.png] [--name FONT_NAME]

Uses Pillow's built-in font (Aileron Regular, CC0), so the output can be shared freely.
Aileron has no Swedish letters or arrows, so those are composed here: a base letter plus
dots, a ring or an accent drawn on top. The generated file is committed, so building the
game does not need Pillow.
"""
import sys
from PIL import Image, ImageDraw, ImageFont

EXTRA = "åäöÅÄÖéÉüÜ×…–←→↑↓·"


PAD = 6

# Composed characters: base letter and mark.
COMPOSED = {
    "å": ("a", "ring"), "ä": ("a", "dots"), "ö": ("o", "dots"), "ü": ("u", "dots"),
    "Å": ("A", "ring"), "Ä": ("A", "dots"), "Ö": ("O", "dots"), "Ü": ("U", "dots"),
    "é": ("e", "acute"), "É": ("E", "acute"),
}

# The smallest size (9, the Mac's small text) drawn by hand, pixel by pixel: Pillow's font at 9 px
# loses the dot of i and j, runs the strokes of s, e, r and B together, and the composed dots of
# ä and ö land askew. Each: the row its top is on (from the pen's top; the baseline is row 9,
# x-height rows 4-8, ascenders from row 2, descenders down to row 10) and its rows.
HAND_SMALL = {
    "a": (4, [".##.", "...#", ".###", "#..#", ".###"]),
    "b": (2, ["#...", "#...", "###.", "#..#", "#..#", "#..#", "###."]),
    "c": (4, [".##", "#..", "#..", "#..", ".##"]),
    "d": (2, ["...#", "...#", ".###", "#..#", "#..#", "#..#", ".###"]),
    "e": (4, [".##.", "#..#", "####", "#...", ".###"]),
    "f": (2, [".##", "#..", "###", "#..", "#..", "#..", "#.."]),
    "g": (4, [".###", "#..#", "#..#", "#..#", ".###", "...#", ".##."]),
    "h": (2, ["#...", "#...", "###.", "#..#", "#..#", "#..#", "#..#"]),
    "i": (2, ["#", ".", "#", "#", "#", "#", "#"]),
    "j": (2, [".#", "..", ".#", ".#", ".#", ".#", ".#", ".#", "#."]),
    "k": (2, ["#...", "#...", "#..#", "#.#.", "##..", "#.#.", "#..#"]),
    "l": (2, ["#", "#", "#", "#", "#", "#", "#"]),
    "m": (4, ["####.", "#.#.#", "#.#.#", "#.#.#", "#.#.#"]),
    "n": (4, ["###.", "#..#", "#..#", "#..#", "#..#"]),
    "o": (4, [".##.", "#..#", "#..#", "#..#", ".##."]),
    "p": (4, ["###.", "#..#", "#..#", "#..#", "###.", "#...", "#..."]),
    "q": (4, [".###", "#..#", "#..#", "#..#", ".###", "...#", "...#"]),
    "r": (4, ["#.##", "##..", "#...", "#...", "#..."]),
    "s": (4, [".###", "#...", ".##.", "...#", "###."]),
    "t": (3, ["#..", "###", "#..", "#..", "#..", ".##"]),
    "u": (4, ["#..#", "#..#", "#..#", "#..#", ".###"]),
    "v": (4, ["#...#", "#...#", ".#.#.", ".#.#.", "..#.."]),
    "w": (4, ["#...#", "#...#", "#.#.#", "#.#.#", ".#.#."]),
    "x": (4, ["#..#", "#..#", ".##.", "#..#", "#..#"]),
    "y": (4, ["#..#", "#..#", "#..#", "#..#", ".###", "...#", ".##."]),
    "z": (4, ["####", "...#", ".##.", "#...", "####"]),
    "å": (1, ["..#.", ".#.#", "..#.", ".##.", "...#", ".###", "#..#", ".###"]),
    "ä": (2, ["#..#", "....", ".##.", "...#", ".###", "#..#", ".###"]),
    "ö": (2, ["#..#", "....", ".##.", "#..#", "#..#", "#..#", ".##."]),
    "ü": (2, ["#..#", "....", "#..#", "#..#", "#..#", "#..#", ".###"]),
    "é": (2, ["..#.", ".#..", ".##.", "#..#", "####", "#...", ".###"]),
    "B": (3, ["###.", "#..#", "###.", "#..#", "#..#", "###."]),
    "P": (3, ["###.", "#..#", "#..#", "###.", "#...", "#..."]),
    "R": (3, ["###.", "#..#", "#..#", "###.", "#.#.", "#..#"]),
    ",": (8, [".#", "#."]),
    "!": (2, ["#", "#", "#", "#", "#", ".", "#"]),
    ":": (5, ["#", ".", ".", "#"]),
    ";": (5, [".#", "..", "..", ".#", "#."]),
}


def render(font, ch, size):
    """Render one character into an L image with the pen at (PAD, PAD). Returns (image, advance)."""
    img = Image.new("L", (size * 3, size * 3), 0)
    d = ImageDraw.Draw(img)
    x_top = font.getbbox("x")[1] + PAD
    cap_top = font.getbbox("H")[1] + PAD
    if ch in COMPOSED:
        base, mark = COMPOSED[ch]
        d.text((PAD, PAD), base, font=font, fill=255)
        bb = font.getbbox(base)
        cx = PAD + (bb[0] + bb[2]) / 2
        top = PAD + bb[1] - 1  # one pixel above the base letter
        if mark == "dots":
            if size >= 12:
                # two dots of 2 x 2 with two clear columns between: three columns wide each, one
                # apart, they ran together into a bar ("Kāringtand")
                for x in (round(cx - 3), round(cx + 1)):
                    d.rectangle([x, top - 3, x + 1, top - 2], fill=255)
            else:
                for dx in (-2.5, 1.5):
                    d.rectangle([round(cx + dx - 0.5), top - 3, round(cx + dx + 0.5), top - 2], fill=255)
        elif mark == "ring":
            d.ellipse([round(cx - 2), top - 4, round(cx + 1), top - 1], outline=255)
        elif mark == "acute":
            d.line([round(cx), top - 2, round(cx + 2), top - 4], fill=255)
        return img, round(font.getlength(base))
    if ch in "←→↑↓":
        mid_y = (x_top + PAD + font.getmetrics()[0]) // 2
        x0, x1 = PAD + 1, PAD + 9
        if ch == "←":
            d.line([x0, mid_y, x1, mid_y], fill=255); d.line([x0, mid_y, x0 + 3, mid_y - 3], fill=255); d.line([x0, mid_y, x0 + 3, mid_y + 3], fill=255)
        elif ch == "→":
            d.line([x0, mid_y, x1, mid_y], fill=255); d.line([x1, mid_y, x1 - 3, mid_y - 3], fill=255); d.line([x1, mid_y, x1 - 3, mid_y + 3], fill=255)
        else:
            cx, y0, y1 = PAD + 5, cap_top, PAD + font.getmetrics()[0]
            d.line([cx, y0, cx, y1], fill=255)
            tip = y0 if ch == "↑" else y1
            sgn = 1 if ch == "↑" else -1
            d.line([cx, tip, cx - 3, tip + 3 * sgn], fill=255); d.line([cx, tip, cx + 3, tip + 3 * sgn], fill=255)
        return img, 12
    if ch == "×":
        y0 = x_top + 1
        d.line([PAD + 1, y0, PAD + 6, y0 + 5], fill=255); d.line([PAD + 1, y0 + 5, PAD + 6, y0], fill=255)
        return img, 9
    if ch == "–":
        y = (x_top + PAD + font.getmetrics()[0]) // 2 + 1
        d.line([PAD, y, PAD + 7, y], fill=255)
        return img, 9
    if ch == "…":
        y = PAD + font.getmetrics()[0] - 2
        for i in range(3):
            d.rectangle([PAD + 1 + i * 4, y, PAD + 2 + i * 4, y + 1], fill=255)
        return img, 13
    if ch == "·":
        y = (x_top + PAD + font.getmetrics()[0]) // 2
        d.rectangle([PAD + 1, y, PAD + 2, y + 1], fill=255)
        return img, 5
    d.text((PAD, PAD), ch, font=font, fill=255)
    return img, round(font.getlength(ch))


def main():
    name = "FONT_MAIN"
    if "--name" in sys.argv:
        i = sys.argv.index("--name")
        name = sys.argv[i + 1]
        del sys.argv[i:i + 2]
    out = sys.argv[1]
    size = int(sys.argv[2]) if len(sys.argv) > 2 else 13
    font = ImageFont.load_default(size)
    ascent, descent = font.getmetrics()
    chars = sorted(set([chr(c) for c in range(32, 127)] + list(EXTRA)))
    glyphs, bits = [], []
    for ch in chars:
        if size <= 9 and ch in HAND_SMALL:
            top, rows = HAND_SMALL[ch]
            w, h = max(len(r) for r in rows), len(rows)
            offset = len(bits)
            for r in rows:
                for xb in range((w + 7) // 8):
                    bits.append(sum(0x80 >> b for b in range(8) if xb * 8 + b < len(r) and r[xb * 8 + b] == "#"))
            glyphs.append((ord(ch), 0, top, w, h, w + 1, offset))
            continue
        img, adv = render(font, ch, size)
        mask = img.point(lambda v: 255 if v >= 110 else 0)
        bbox = mask.getbbox()
        if ch == "!" and bbox:
            # at these sizes the stroke runs into the dot and "!" reads as "l": one row clear
            # above the dot
            for x in range(bbox[0], bbox[2]):
                mask.putpixel((x, bbox[3] - 2), 0)
        if not bbox:
            # The rounded space of the small sizes is 2 px, hardly more than between letters:
            # "Blommor som" read as one word. A space is at least 3 px, as in the main font.
            if ch == " ":
                adv = max(adv, 3)
            glyphs.append((ord(ch), 0, 0, 0, 0, adv, len(bits)))
            continue
        w, h = bbox[2] - bbox[0], bbox[3] - bbox[1]
        offset = len(bits)
        row_bytes = (w + 7) // 8
        px = mask.load()
        for y in range(h):
            for xb in range(row_bytes):
                byte = 0
                for bit in range(8):
                    x = xb * 8 + bit
                    if x < w and px[bbox[0] + x, bbox[1] + y]:
                        byte |= 0x80 >> bit
                bits.append(byte)
        glyphs.append((ord(ch), bbox[0] - PAD, bbox[1] - PAD, w, h, adv, offset))

    # Preview sheet for checking by eye (not used by the build).
    if len(sys.argv) > 3:
        sheet = Image.new("L", (16 * 18, ((len(chars) + 15) // 16) * 20), 255)
        for i, ch in enumerate(chars):
            img, _ = render(font, ch, size)
            if size <= 9 and ch in HAND_SMALL:
                img = Image.new("L", img.size, 0)
                top, rows = HAND_SMALL[ch]
                for y, r in enumerate(rows):
                    for x, c in enumerate(r):
                        if c == "#": img.putpixel((PAD + x, PAD + top + y), 255)
            sheet.paste(img.point(lambda v: 0 if v >= 110 else 255).crop((0, 0, 18, 20)), ((i % 16) * 18, (i // 16) * 20))
        sheet.resize((sheet.width * 3, sheet.height * 3), Image.NEAREST).save(sys.argv[3])

    lines = [
        "/* Generated by tools/bilder/build_font.py from Pillow's default font (Aileron Regular, CC0). Do not edit. */",
        '#include "font.h"',
        "",
        f"static const uint8_t BITS[{len(bits)}] = {{",
    ]
    for i in range(0, len(bits), 20):
        lines.append("    " + ", ".join(str(b) for b in bits[i:i + 20]) + ",")
    lines.append("};")
    lines.append("")
    lines.append(f"static const font_glyph GLYPHS[{len(glyphs)}] = {{")
    for g in glyphs:
        lines.append("    {{ {}, {}, {}, {}, {}, {}, {} }},".format(*g))
    lines.append("};")
    lines.append("")
    lines.append(f"const font_t {name} = {{ {ascent + descent}, {ascent}, {len(glyphs)}, GLYPHS, BITS }};")
    with open(out, "w") as f:
        f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
