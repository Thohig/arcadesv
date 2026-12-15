#!/usr/bin/env python3
"""The Christmas night's backgrounds (docs/JUL.md): the vector sets of tools/bilder/bg_vector.py
in winter, written to assets/backgrounds/<set>_jul/.

The layers keep their shapes and get winter colours, the same mapping as the web page's
winterHex (platform/web/index.html): green that is not dark turns to snow, dark green to a cold
spruce green, pale straw and sand to snow, the rest a little colder. The sky is drawn anew: a
deep winter night with stars and the northern lights over the region's horizon, and at the end
(slut) and on Kullen, where the night ends, the pink light of a winter dawn.

Standard library only, deterministic. Usage: python3 tools/bilder/bg_jul.py
"""
import colorsys
import math
import os
import random
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BG = os.path.join(ROOT, "assets", "backgrounds")
W, H = 1800, 460
REGIONS = ["tradgarden", "skogen", "tjarnen", "myren", "berget", "kullen"]
SETS = REGIONS + [r + "_bonus" for r in REGIONS] + ["titel", "slut"]
KEEP = {"#2a2420", "#6f8a3c"}  # ink, and the moss of the trail


def winter(m):
    h = m.group(0).lower()
    if h in KEEP:
        return h
    r, g, b = (int(h[i:i + 2], 16) / 255 for i in (1, 3, 5))
    hue, l, sat = colorsys.rgb_to_hls(r, g, b)
    hue *= 360
    H, S, L = hue, sat * 0.8, l
    if 55 <= hue <= 175 and sat > 0.1:
        if l >= 0.3:
            H, S, L = 212, 0.32, min(0.96, 0.84 + (l - 0.3) * 0.2)
        else:
            H, S, L = 168, sat * 0.45, l * 0.92
    elif 25 <= hue < 55 and l > 0.62 and sat < 0.75:
        H, S, L = 214, 0.25, 0.9
    R, G, B = colorsys.hls_to_rgb(H / 360, L, S)
    return "#%02x%02x%02x" % (round(R * 255), round(G * 255), round(B * 255))


def julgran(x, base, h, col, lit=True):
    """A Christmas tree's silhouette where the maypole stood: tiers of spruce, a straw star on top
    and, at night, a few lit candles."""
    rnd = random.Random(f"gran-{x}-{base}")
    out, w = "", h * 0.42
    for k in range(4):  # the tiers, the lowest widest
        top, bot = base - h + k * h * 0.2, base - h + (k + 1) * h * 0.25 + h * 0.05
        half = w * (0.35 + 0.65 * (k + 1) / 4)
        out += f'<path d="M{x} {top:.0f} L{x + half:.0f} {bot:.0f} L{x - half:.0f} {bot:.0f} Z" fill="{col}"/>'
    out += f'<rect x="{x - 3}" y="{base - h * 0.08:.0f}" width="6" height="{h * 0.08:.0f}" fill="{col}"/>'
    s = h * 0.07
    out += (f'<path d="M{x} {base - h - s:.1f} l{s * 0.3:.1f} {s * 0.7:.1f} l{s * 0.7:.1f} 0 l-{s * 0.55:.1f} {s * 0.45:.1f} '
            f'l{s * 0.2:.1f} {s * 0.75:.1f} l-{s * 0.65:.1f} -{s * 0.45:.1f} l-{s * 0.65:.1f} {s * 0.45:.1f} l{s * 0.2:.1f} -{s * 0.75:.1f} '
            f'l-{s * 0.55:.1f} -{s * 0.45:.1f} l{s * 0.7:.1f} 0 Z" fill="#f0c860"/>')
    if lit:
        for _ in range(9):
            t = rnd.uniform(0.15, 0.95)
            yy = base - h + t * h * 0.95
            xx = x + rnd.uniform(-1, 1) * w * 0.8 * t
            out += f'<circle cx="{xx:.0f}" cy="{yy:.0f}" r="{rnd.choice((1.6, 2.0, 2.4))}" fill="#ffd878"/>'
    return out


def spruce_for_tree(m):
    """A leafy tree (a stem and two ellipses) as a snowy spruce of the same height."""
    x, top, col = float(m.group(1)), float(m.group(2)), m.group(3)
    h = (356 - top) / 0.4
    w = h * 0.3
    tiers = "".join(f'<path d="M{x:.0f} {356 - h * (0.98 - k * 0.22):.0f} L{x + w * (0.45 + k * 0.2):.0f} {356 - h * (0.62 - k * 0.2):.0f} '
                    f'L{x - w * (0.45 + k * 0.2):.0f} {356 - h * (0.62 - k * 0.2):.0f} Z" fill="{col}"/>' for k in range(3))
    return f'<path d="M{x:.0f} 356 V{356 - h * 0.25:.0f}" stroke="{col}" stroke-width="6"/>' + tiers


TREE = re.compile(r'<path d="M([\d.]+) 356 V([\d.]+)" stroke="(#[0-9a-f]{6})" stroke-width="6"/>'
                  r'<ellipse [^>]*fill="\3"/><ellipse [^>]*fill="\3"/>')


def christmas(name, f, text):
    """What changes besides the colours: the maypoles (the title's by the cottage, Kullen's on
    the hill) become Christmas trees, and Kullen's leafy trees spruces."""
    text = re.sub(r'<g stroke="(#[0-9a-f]{6})" stroke-width="4" fill="none"><path d="M380 300 V196"/><path d="M352 222 H408"/>'
                  r'<circle cx="362" cy="238" r="10"/><circle cx="398" cy="238" r="10"/></g>',
                  lambda m: julgran(380, 300, 104, m.group(1), lit=name == "titel"), text)
    text = re.sub(r'<g stroke="(#[0-9a-f]{6})" stroke-width="5" fill="none"><path d="M900 266 V150"/><path d="M866 178 H934"/></g>'
                  r'<circle cx="878" cy="198" r="13" fill="none" stroke="\1" stroke-width="5"/>'
                  r'<circle cx="922" cy="198" r="13" fill="none" stroke="\1" stroke-width="5"/>',
                  lambda m: julgran(900, 266, 116, m.group(1), lit=False), text)
    return TREE.sub(spruce_for_tree, text)


def sky(name):
    rnd = random.Random("jul-" + name)
    dawn = name in ("slut", "kullen", "kullen_bonus")
    stops = ([("0", "#2a3560"), ("0.5", "#6a6a98"), ("0.8", "#d8a0b0"), ("1", "#f4d0b8")] if dawn else
             [("0", "#081430"), ("0.55", "#16284e"), ("0.85", "#2e4670"), ("1", "#486488")])
    defs = '<linearGradient id="s" x1="0" y1="0" x2="0" y2="1">' + "".join(
        f'<stop offset="{o}" stop-color="{c}"/>' for o, c in stops) + "</linearGradient>"
    defs += ('<linearGradient id="a" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#7af0c0" stop-opacity="0"/>'
             '<stop offset="0.6" stop-color="#6ae8b0" stop-opacity="0.55"/><stop offset="1" stop-color="#4ac8a0" stop-opacity="0"/></linearGradient>')
    defs += ('<linearGradient id="b" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#b07ae0" stop-opacity="0"/>'
             '<stop offset="0.7" stop-color="#9a8ae8" stop-opacity="0.35"/><stop offset="1" stop-color="#6ab0e0" stop-opacity="0"/></linearGradient>')
    body = f'<rect width="{W}" height="{H}" fill="url(#s)"/>'
    for _ in range(0 if dawn else 170):  # stars, every one drawn again a tile away near the edge
        x, y, r = rnd.uniform(0, W), rnd.uniform(0, 300) ** 1.0, rnd.choice((0.8, 1.0, 1.3, 1.8))
        op = rnd.uniform(0.45, 1)
        y = max(y, r + 2)  # none on the top row: the 2,5D draws that row on up above the sky (tredee.js UP)
        body += f'<circle cx="{x:.0f}" cy="{y:.0f}" r="{r}" fill="#fbf6e4" opacity="{op:.2f}"/>'
    # the northern lights: curtains, whole sine periods over the tile so they repeat seamlessly
    for k, (grad, base, amp, top) in enumerate((("a", 150, 34, 80), ("a", 120, 26, 60), ("b", 175, 30, 95))):
        if dawn and k:
            continue
        waves = [(n, rnd.uniform(0.4, 1.0), rnd.uniform(0, 2 * math.pi)) for n in (1, 2, 3)]
        ys = [base + amp * sum(a * math.sin(2 * math.pi * n * x / W + p) for n, a, p in waves) / 2 for x in range(0, W + 30, 30)]
        lower = " ".join(f"L{x} {y:.1f}" for x, y in zip(range(0, W + 30, 30), ys))
        upper = " ".join(f"L{x} {y - top - 20 * math.sin(x / 90 + k):.1f}" for x, y in reversed(list(zip(range(0, W + 30, 30), ys))))
        op = 0.35 if dawn else 0.9
        body += f'<path d="M0 {ys[0]:.1f} {lower} {upper} Z" fill="url(#{grad})" opacity="{op}"/>'
        for x in range(0, W, 26):  # the curtain's folds
            y = base + amp * sum(a * math.sin(2 * math.pi * n * x / W + p) for n, a, p in waves) / 2
            body += f'<path d="M{x} {y:.0f} v-{top * rnd.uniform(0.5, 1):.0f}" stroke="#a8f8d8" stroke-width="1.4" opacity="{0.12 * op:.2f}"/>'
    if not dawn:  # a low moon
        body += '<circle cx="1320" cy="96" r="22" fill="#f4eed8"/><circle cx="1313" cy="91" r="22" fill="#16284e" opacity="0.18"/>'
    else:  # the winter sun coming
        body += '<circle cx="1260" cy="330" r="110" fill="#f8d8a8" opacity="0.35"/>'
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">'
            f"<defs>{defs}</defs>{body}</svg>\n")


def main():
    for name in SETS:
        src, dst = os.path.join(BG, name), os.path.join(BG, name + "_jul")
        os.makedirs(dst, exist_ok=True)
        for f in sorted(os.listdir(src)):
            if not f.endswith(".svg"):
                continue
            if f == "sky.svg":
                out = sky(name)
            else:
                with open(os.path.join(src, f), encoding="utf-8") as fh:
                    out = christmas(name, f, re.sub(r"#[0-9a-fA-F]{6}\b", winter, fh.read()))
            with open(os.path.join(dst, f), "w", encoding="utf-8") as fh:
                fh.write(out)
        print(dst)


if __name__ == "__main__":
    main()
