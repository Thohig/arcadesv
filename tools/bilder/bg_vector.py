#!/usr/bin/env python3
"""Draws the six regions' backgrounds as vector art (docs: the Claude doc "Förslag: ny
vektorgrafik efter stämningstavlorna", sketches in docs/inspiration/skisser/).

Each region gets a sky and five layers, as SVG files of 1800 x 460 units, in
assets/backgrounds/<region>/{sky,l0,l1,l2,l3,l4}.svg. They take the place of the prototype's
PNG files of the same names: the web page draws them as sharp as the screen allows, and
tools/bilder/capture_art.py rasterizes them for the Mac like before.

The layers scroll at 8, 16, 28, 42 and 60 % of the camera and repeat every 1800 units, so
every shape is periodic: ridges are sums of whole sine periods over 1800, and a thing near an
edge is drawn again one tile away. The play's ground lies at about y 380; every layer is
filled down to the bottom, because rides lift the far layers.

Style: ink outlines (2-3 units) on the two nearest layers, thinner in the middle, none far
away; flat colour from each region's colour key, the far layers blended toward the sky.

Standard library only, deterministic. Usage: python3 tools/bilder/bg_vector.py
"""
import math
import os
import random

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "assets", "backgrounds")
W, H = 1800, 460
INK = "#2a2420"


def svg(body, defs=""):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">'
            f"<defs>{defs}</defs>{body}</svg>\n")


def grad(gid, stops):
    s = "".join(f'<stop offset="{o}" stop-color="{c}" stop-opacity="{a}"/>' for o, c, a in
                ((st + (1,)) if len(st) == 2 else st for st in stops))
    return f'<linearGradient id="{gid}" x1="0" y1="0" x2="0" y2="1">{s}</linearGradient>'


def radial(gid, colour):
    return (f'<radialGradient id="{gid}"><stop offset="0" stop-color="{colour}" stop-opacity="1"/>'
            f'<stop offset="1" stop-color="{colour}" stop-opacity="0"/></radialGradient>')


def ridge_y(x, base, waves):
    return base + sum(a * math.sin(2 * math.pi * k * x / W + p) for k, a, p in waves)


def ridge(base, waves, fill, stroke=None, sw=0, step=12):
    """A filled hill line over the whole tile, seamless: whole sine periods only."""
    pts = " ".join(f"L{x} {ridge_y(x, base, waves):.1f}" for x in range(0, W + step, step))
    st = f' stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round"' if stroke else ""
    return f'<path d="M0 {H} {pts} L{W} {H} Z" fill="{fill}"{st}/>'


def waves(rnd, spec):
    return [(k, a, rnd.uniform(0, 2 * math.pi)) for k, a in spec]


def jagged(base, rnd, amp, n, fill, stroke=None, sw=0):
    """Mountain line: n peaks over the tile, the last meeting the first."""
    ys = [base - rnd.uniform(0, amp) for _ in range(n)]
    pts = []
    for i in range(n + 1):
        x = i * W / n
        pts.append(f"L{x:.0f} {ys[i % n]:.0f}")
        if i < n:
            mx = x + W / n / 2
            pts.append(f"L{mx:.0f} {base - rnd.uniform(0, amp * 0.4):.0f}")
    st = f' stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round"' if stroke else ""
    return f'<path d="M0 {H} {" ".join(pts)} L{W} {H} Z" fill="{fill}"{st}/>'


def tiled(x, margin, draw):
    """Draw at x, and again one tile away when it reaches over an edge."""
    out = draw(x)
    if x < margin:
        out += draw(x + W)
    if x > W - margin:
        out += draw(x - W)
    return out


def scatter(rnd, n, gap):
    """n x positions spread over the tile, about evenly, never closer than gap."""
    xs = []
    for i in range(n):
        for _ in range(20):
            x = (i + rnd.uniform(0.1, 0.9)) * W / n
            if all(min(abs(x - o), W - abs(x - o)) >= gap for o in xs):
                xs.append(x)
                break
    return xs


def ln(stroke, sw):
    return f' stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round" stroke-linecap="round"' if stroke else ""


# ------------------------------------------------------------------ shapes
def spruce(x, base, h, fill, stroke=None, sw=0, tiers=5):
    w = h * 0.3
    d = ""
    for i in range(tiers):
        ty = base - h + i * h / tiers
        by = ty + h / tiers * 1.7
        ww = w * (0.3 + 0.7 * (i + 1) / tiers)
        d += f"M{x:.1f} {ty:.1f} L{x + ww:.1f} {by:.1f} L{x - ww:.1f} {by:.1f} Z "
    return f'<path d="{d}" fill="{fill}"{ln(stroke, sw)}/><rect x="{x - h * 0.02:.1f}" y="{base - 6:.1f}" width="{h * 0.04:.1f}" height="8" fill="{fill}"/>'


def birch(x, base, h, crown, bark="#ece8dc", stroke=None, sw=0):
    o = f'<rect x="{x - 2.5:.1f}" y="{base - h:.1f}" width="5" height="{h:.1f}" fill="{bark}"{ln(stroke, sw)}/>'
    for k in range(3):
        o += f'<path d="M{x - 2.5:.1f} {base - h * (0.3 + 0.2 * k):.1f} h3" stroke="#3a3530" stroke-width="1.5"/>'
    o += f'<ellipse cx="{x:.1f}" cy="{base - h:.1f}" rx="{h * 0.24:.1f}" ry="{h * 0.36:.1f}" fill="{crown}"{ln(stroke, sw)}/>'
    return o


def round_tree(x, base, h, crown, trunk, stroke=None, sw=0):
    return (f'<rect x="{x - 4:.1f}" y="{base - h * 0.5:.1f}" width="8" height="{h * 0.5:.1f}" fill="{trunk}"{ln(stroke, sw)}/>'
            f'<circle cx="{x - h * 0.16:.1f}" cy="{base - h * 0.62:.1f}" r="{h * 0.24:.1f}" fill="{crown}"{ln(stroke, sw)}/>'
            f'<circle cx="{x + h * 0.16:.1f}" cy="{base - h * 0.6:.1f}" r="{h * 0.22:.1f}" fill="{crown}"{ln(stroke, sw)}/>'
            f'<circle cx="{x:.1f}" cy="{base - h * 0.82:.1f}" r="{h * 0.26:.1f}" fill="{crown}"{ln(stroke, sw)}/>')


def cottage(x, base, w, h, wall, roof, corner="#f1e6c8", stroke=INK, sw=1.5, chimney=True):
    o = f'<g{ln(stroke, sw)}>'
    o += f'<rect x="{x:.1f}" y="{base - h:.1f}" width="{w:.1f}" height="{h:.1f}" fill="{wall}"/>'
    o += f'<path d="M{x - w * 0.08:.1f} {base - h + 1:.1f} L{x + w / 2:.1f} {base - h - w * 0.36:.1f} L{x + w * 1.08:.1f} {base - h + 1:.1f} Z" fill="{roof}"/>'
    if chimney:
        o += f'<rect x="{x + w * 0.68:.1f}" y="{base - h - w * 0.3:.1f}" width="{w * 0.08:.1f}" height="{w * 0.16:.1f}" fill="{wall}"/>'
    o += f'<rect x="{x:.1f}" y="{base - h:.1f}" width="{w * 0.05:.1f}" height="{h:.1f}" fill="{corner}"/>'
    o += f'<rect x="{x + w * 0.95:.1f}" y="{base - h:.1f}" width="{w * 0.05:.1f}" height="{h:.1f}" fill="{corner}"/>'
    o += f'<rect x="{x + w * 0.18:.1f}" y="{base - h * 0.72:.1f}" width="{w * 0.15:.1f}" height="{h * 0.28:.1f}" fill="{corner}"/>'
    o += f'<rect x="{x + w * 0.67:.1f}" y="{base - h * 0.72:.1f}" width="{w * 0.15:.1f}" height="{h * 0.28:.1f}" fill="{corner}"/>'
    o += f'<rect x="{x + w * 0.42:.1f}" y="{base - h * 0.58:.1f}" width="{w * 0.16:.1f}" height="{h * 0.58:.1f}" fill="#5a3a2a"/>'
    return o + "</g>"


def hay_rack(x, base, w, fill="#c8a85a", stroke=INK, sw=1.2):
    return (f'<g{ln(stroke, sw)}><path d="M{x:.1f} {base:.1f} V{base - 34:.1f} M{x + w:.1f} {base:.1f} V{base - 34:.1f}" stroke-width="3" fill="none"/>'
            f'<path d="M{x - 4:.1f} {base - 34:.1f} Q{x + w / 2:.1f} {base - 44:.1f} {x + w + 4:.1f} {base - 34:.1f} L{x + w + 2:.1f} {base - 10:.1f} Q{x + w / 2:.1f} {base - 16:.1f} {x - 2:.1f} {base - 10:.1f} Z" fill="{fill}"/></g>')


def grass(rnd, base, n, colour, hmin, hmax, sw=2.4, x0=0, x1=W):
    d = ""
    for _ in range(n):
        x = rnd.uniform(x0, x1)
        h = rnd.uniform(hmin, hmax)
        lean = rnd.uniform(-8, 8)
        for xx in ([x, x + W] if x < 12 else [x, x - W] if x > W - 12 else [x]):
            d += f"M{xx:.1f} {base:.1f} q{lean / 2:.1f} {-h / 2:.1f} {lean:.1f} {-h:.1f} "
    return f'<path d="{d}" stroke="{colour}" stroke-width="{sw}" fill="none" stroke-linecap="round"/>'


def blooms(rnd, base, n, colours, rmin=2.5, rmax=4.5, rise=(4, 24)):
    o = ""
    for _ in range(n):
        x, y = rnd.uniform(0, W), base - rnd.uniform(*rise)
        r = rnd.uniform(rmin, rmax)
        c = rnd.choice(colours)
        o += tiled(x, 8, lambda xx: f'<circle cx="{xx:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{c}" stroke="{INK}" stroke-width="0.8"/>')
    return o


def stars(rnd, n, ymax, colour="#e6e2c8"):
    return "".join(f'<circle cx="{rnd.uniform(0, W):.0f}" cy="{rnd.uniform(8, ymax):.0f}" r="{rnd.uniform(0.7, 1.8):.1f}" fill="{colour}"/>' for _ in range(n))


def clouds(rnd, n, ymin, ymax, colour, op):
    o = ""
    for _ in range(n):
        x, y, w = rnd.uniform(0, W), rnd.uniform(ymin, ymax), rnd.uniform(90, 200)
        o += tiled(x, w, lambda xx: f'<g fill="{colour}" opacity="{op}"><ellipse cx="{xx:.0f}" cy="{y:.0f}" rx="{w:.0f}" ry="{w * 0.12:.0f}"/><ellipse cx="{xx - w * 0.3:.0f}" cy="{y - w * 0.08:.0f}" rx="{w * 0.45:.0f}" ry="{w * 0.11:.0f}"/></g>')
    return o


def fill_below(y, colour):
    return f'<rect x="0" y="{y}" width="{W}" height="{H - y}" fill="{colour}"/>'


# ------------------------------------------------------------------ the regions
def tradgarden():
    """A farm in pale blue dusk (Bergh: Nordisk sommarkväll; Zorn: Morastuga med kulla och hässja)."""
    r = random.Random(11)
    out = {}
    out["sky"] = svg(f'<rect width="{W}" height="{H}" fill="url(#s)"/><circle cx="1260" cy="318" r="90" fill="url(#g)"/>'
                     + clouds(r, 7, 60, 200, "#c4d0dc", 0.55),
                     grad("s", [(0, "#7f97b2"), (0.6, "#a3b5c8"), (0.8, "#e6dcc4"), (1, "#f1e6c8")]) + radial("g", "#fbf0cc"))
    out["l0"] = svg(ridge(300, waves(r, [(2, 10), (5, 5), (9, 3)]), "#9aaab6"))
    b = ""
    for x in scatter(r, 34, 26):
        y = ridge_y(x, 318, [(3, 6, 0.4)])
        h = r.uniform(40, 62)
        b += tiled(x, 20, lambda xx, y=y, h=h: birch(xx, y + 4, h, "#a7b8a6", "#e4e2da"))
    out["l1"] = svg(b + ridge(318, [(3, 6, 0.4), (7, 3, 1.0)], "#93a69a"))
    m = ridge(334, waves(r, [(2, 7), (6, 3)]), "#86a066", "#6f8a52", 1)
    for x in scatter(r, 7, 120):
        y = ridge_y(x, 334, [])
        m += tiled(x, 40, lambda xx: hay_rack(xx, 340, 26, "#cfb672", "#5a5040", 0.8))
    out["l2"] = svg(m)
    f = ridge(352, waves(r, [(2, 5), (4, 3)]), "#7a9a50", INK, 1.2)
    # the farm: the red cottage, a shed and hay racks; then meadow with hay racks and trees
    f += cottage(260, 356, 170, 80, "#a8442e", "#4a3a30")
    f += cottage(470, 356, 80, 46, "#b7563c", "#4a3a30", chimney=False)
    f += round_tree(600, 358, 110, "#5f8a44", "#5a4030", INK, 1.2)
    f += round_tree(190, 358, 96, "#6a9450", "#5a4030", INK, 1.2)
    for x in (700, 790, 880):
        f += hay_rack(x, 358, 70)
    f += cottage(1240, 358, 120, 60, "#a8442e", "#4a3a30")
    for x in (1050, 1430, 1520, 1660):
        f += hay_rack(x, 358, 64)
    f += round_tree(1150, 360, 120, "#5f8a44", "#5a4030", INK, 1.2)
    f += round_tree(1760, 360, 100, "#6a9450", "#5a4030", INK, 1.2) + round_tree(1760 - W, 360, 100, "#6a9450", "#5a4030", INK, 1.2)
    out["l3"] = svg(f)
    # the gärdesgård: one long line of slanted rails, posts in pairs, a gate every 900
    n = fill_below(384, "#6f9a3e") + f'<path d="M0 384 H{W}" stroke="{INK}" stroke-width="2"/>'
    rails = ""
    for x in range(-40, W + 40, 22):
        if (x % 900) in range(400, 500):
            continue
        rails += f"M{x} 380 L{x + 38} 340 "
    n += f'<path d="{rails}" stroke="{INK}" stroke-width="6.5" stroke-linecap="round"/><path d="{rails}" stroke="#7a7860" stroke-width="4" stroke-linecap="round"/>'
    for x in range(0, W, 66):
        n += f'<rect x="{x}" y="332" width="5" height="52" fill="#6a6450" stroke="{INK}" stroke-width="1.2"/>'
    for gx in (400, 1300):
        n += (f'<g stroke="{INK}" stroke-width="1.5"><rect x="{gx}" y="326" width="8" height="58" fill="#6a6450"/><rect x="{gx + 92}" y="326" width="8" height="58" fill="#6a6450"/>'
              f'<path d="M{gx + 8} 336 H{gx + 92} M{gx + 8} 356 H{gx + 92} M{gx + 8} 376 H{gx + 92} M{gx + 8} 376 L{gx + 92} 336" stroke="#8a8468" stroke-width="5"/></g>')
    n += grass(r, 386, 260, "#5a8434", 8, 26, 2.2) + blooms(r, 386, 70, ["#f4eedf", "#e8c44a", "#f4eedf", "#c45a8a"])
    out["l4"] = svg(n)
    return out


def skogen():
    """Dark spruce forest with golden light between the trunks (Bauer: Broder Martin; Beskow)."""
    r = random.Random(22)
    out = {}
    beams = ""
    for x in (250, 700, 1150, 1550):
        beams += f'<path d="M{x} 0 L{x + 90} 0 L{x + 260} {H} L{x + 120} {H} Z" fill="url(#b)" opacity="0.55"/>'
    out["sky"] = svg(f'<rect width="{W}" height="{H}" fill="url(#s)"/>' + beams,
                     grad("s", [(0, "#24321f"), (0.5, "#3c4a2a"), (1, "#6a6034")]) + grad("b", [(0, "#e0b450"), (1, "#c99a3e", 0)]))
    t = ""
    for x in range(0, W, 30):
        w = r.uniform(8, 16)
        t += f'<rect x="{x + r.uniform(0, 12):.0f}" y="0" width="{w:.0f}" height="{H}" fill="#2c3a2c"/>'
    out["l0"] = svg(t + ridge(330, [(3, 6, 0.2)], "#2c3a2c"))
    s = ""
    for x in scatter(r, 16, 70):
        h = r.uniform(150, 230)
        s += tiled(x, 60, lambda xx, h=h: spruce(xx, 342, h, "#22301f"))
    out["l1"] = svg(s + ridge(338, [(4, 5, 0.3)], "#22301f"))
    m = ridge(356, waves(r, [(3, 6), (7, 3)]), "#2f4a3a", INK, 1)
    for x in scatter(r, 9, 120):
        rx, ry = r.uniform(46, 76), r.uniform(26, 40)
        m += tiled(x, rx, lambda xx, rx=rx, ry=ry: f'<ellipse cx="{xx:.0f}" cy="{360 - ry * 0.6:.0f}" rx="{rx:.0f}" ry="{ry:.0f}" fill="#3a5a44" stroke="{INK}" stroke-width="1.2"/><ellipse cx="{xx - rx * 0.2:.0f}" cy="{360 - ry * 1.2:.0f}" rx="{rx * 0.5:.0f}" ry="{ry * 0.3:.0f}" fill="#5a8a56"/>')
    out["l2"] = svg(m)
    f = ridge(372, waves(r, [(2, 4), (5, 2)]), "#304836", INK, 1.5)
    for x in scatter(r, 3, 450):
        w = r.uniform(18, 26)
        f += tiled(x, w * 2, lambda xx, w=w: f'<path d="M{xx - w * 1.6:.0f} 376 Q{xx - w * 0.8:.0f} 350 {xx - w * 0.9:.0f} 0 L{xx + w * 0.9:.0f} 0 Q{xx + w * 0.8:.0f} 350 {xx + w * 1.6:.0f} 376 Z" fill="#5a4632" stroke="{INK}" stroke-width="2.5"/><path d="M{xx - w * 0.3:.0f} 0 V300" stroke="#4a3826" stroke-width="3"/><path d="M{xx + w * 0.4:.0f} 40 V240" stroke="#6a563e" stroke-width="2"/>')
    out["l3"] = svg(f)
    n = fill_below(386, "#2f4a3a") + f'<path d="M0 386 H{W}" stroke="{INK}" stroke-width="2"/>'
    for x in scatter(r, 7, 180):
        n += tiled(x, 40, lambda xx: f'<g stroke="{INK}" stroke-width="2"><path d="M{xx - 26:.0f} 388 L{xx - 22:.0f} 350 Q{xx:.0f} 340 {xx + 22:.0f} 350 L{xx + 26:.0f} 388 Z" fill="#6a5238"/><ellipse cx="{xx:.0f}" cy="350" rx="22" ry="6" fill="#8a7050"/><path d="M{xx + 14:.0f} 352 v-14" stroke-width="3"/><path d="M{xx + 4:.0f} 340 Q{xx + 14:.0f} 322 {xx + 26:.0f} 340 Z" fill="#b5562f"/></g>')
    for x in scatter(r, 22, 50):
        n += tiled(x, 30, lambda xx: f'<path d="M{xx:.0f} 388 q-8 -22 4 -40 M{xx:.0f} 388 q10 -18 22 -26" stroke="#2c5a34" stroke-width="4" fill="none"/>' + "".join(f'<circle cx="{xx + dx:.0f}" cy="{388 - dy:.0f}" r="4" fill="#3b3f6b" stroke="{INK}" stroke-width="1"/>' for dx, dy in ((-4, 22), (8, 30), (16, 18))))
    out["l4"] = svg(n)
    return out


def tjarnen():
    """Black water under a wall of dark spruce, mist in bands (Bauer: Tuvstarr; von Wright)."""
    r = random.Random(33)
    out = {}
    out["sky"] = svg(f'<rect width="{W}" height="{H}" fill="url(#s)"/>' + stars(r, 50, 200, "#d8dccc")
                     + '<circle cx="1380" cy="96" r="70" fill="url(#g)"/><circle cx="1380" cy="96" r="30" fill="#e8d9a8"/>',
                     grad("s", [(0, "#0f1a22"), (0.7, "#24383c"), (1, "#3a4c48")]) + radial("g", "#e8d9a8"))
    far = ""
    for x in range(0, W, 26):
        far += spruce(x + r.uniform(-6, 6), 312, r.uniform(50, 90), "#1c2c2a")
    out["l0"] = svg(far + fill_below(306, "#1c2c2a"))
    wall = ""
    xs = list(range(-10, W + 20, 36))
    for x in xs:
        h = r.uniform(110, 170)
        wall += spruce(x, 300, h, "#1e3328")
    water = fill_below(300, "#0d1412")
    refl = f'<g transform="translate(0 600) scale(1 -1)" opacity="0.28">{wall}</g>'
    glint = f'<path d="M1330 302 L1430 302 L1410 {H} L1350 {H} Z" fill="#e8d9a8" opacity="0.12"/>'
    out["l1"] = svg(wall + water + refl + glint)
    mist = ""
    for i, (y, op) in enumerate(((262, 0.22), (296, 0.3), (330, 0.26))):
        for x in scatter(r, 3, 400):
            w = r.uniform(220, 340)
            mist += tiled(x, w, lambda xx, y=y, op=op, w=w: f'<ellipse cx="{xx:.0f}" cy="{y}" rx="{w:.0f}" ry="10" fill="#c8d3cf" opacity="{op * 0.6:.2f}"/><ellipse cx="{xx + w * 0.2:.0f}" cy="{y + 2}" rx="{w * 0.6:.0f}" ry="6" fill="#dde5e2" opacity="{op * 0.6:.2f}"/>')
    out["l2"] = svg(mist)
    shore = ridge(356, waves(r, [(2, 5), (5, 3)]), "#3e5848", INK, 1.2)
    for x in scatter(r, 8, 140):
        shore += tiled(x, 30, lambda xx: f'<ellipse cx="{xx:.0f}" cy="356" rx="{r.uniform(14, 26):.0f}" ry="9" fill="#6a706a" stroke="{INK}" stroke-width="1.2"/>')
    shore += grass(r, 362, 160, "#26382c", 20, 64, 2.8)
    out["l3"] = svg(shore)
    n = fill_below(386, "#3e5848") + f'<path d="M0 386 H{W}" stroke="{INK}" stroke-width="2"/>'
    for x in scatter(r, 10, 120):
        n += tiled(x, 40, lambda xx: f'<path d="M{xx:.0f} 388 Q{xx + 4:.0f} 340 {xx:.0f} 300" stroke="#2a3a2a" stroke-width="3" fill="none"/><ellipse cx="{xx + 1:.0f}" cy="316" rx="4" ry="12" fill="#5a3a22" stroke="{INK}" stroke-width="1"/>')
    n += grass(r, 388, 200, "#2e4434", 10, 36, 2.6)
    out["l4"] = svg(n)
    return out


def myren():
    """Open bog under a light night, dead pines, one will-o'-wisp far away (Hesselbom; Böcklin)."""
    r = random.Random(44)
    out = {}
    out["sky"] = svg(f'<rect width="{W}" height="{H}" fill="url(#s)"/>' + stars(r, 70, 220),
                     grad("s", [(0, "#1b2230"), (0.65, "#3b4656"), (1, "#5f6e7a")]))
    l0 = jagged(296, r, 8, 60, "#1a2028")
    l0 += '<circle cx="1220" cy="286" r="34" fill="url(#w)"/><circle cx="1220" cy="286" r="4" fill="#e9e4a0"/>'
    out["l0"] = svg(l0, radial("w", "#e9e4a0"))
    pines = ""
    for x in scatter(r, 6, 220):
        h = r.uniform(110, 160)
        pines += tiled(x, 40, lambda xx, h=h: f'<path d="M{xx:.0f} 330 q-6 {-h / 2:.0f} 4 {-h:.0f} M{xx - 2:.0f} {330 - h * 0.5:.0f} l-24 -14 M{xx + 2:.0f} {330 - h * 0.7:.0f} l22 -12 M{xx:.0f} {330 - h * 0.86:.0f} l-14 -18 M{xx + 1:.0f} {330 - h * 0.35:.0f} l18 -6" stroke="#2a2a22" stroke-width="4.5" fill="none" stroke-linecap="round"/>')
    out["l1"] = svg(pines + ridge(322, [(3, 3, 0.1)], "#3e3f2c"))
    pools = ridge(338, waves(r, [(2, 3)]), "#4a4a30")
    for x in scatter(r, 8, 160):
        pools += tiled(x, 80, lambda xx: f'<ellipse cx="{xx:.0f}" cy="348" rx="{r.uniform(50, 80):.0f}" ry="7" fill="#0f1416"/>')
    out["l2"] = svg(pools)
    strings = ridge(364, waves(r, [(4, 4), (9, 2)]), "#6b6a3a", INK, 1.5)
    for x in scatter(r, 14, 90):
        strings += tiled(x, 20, lambda xx: f'<path d="M{xx - 12:.0f} 366 q12 -26 24 0" fill="#7a783e" stroke="{INK}" stroke-width="1.2"/>')
    out["l3"] = svg(strings)
    n = fill_below(386, "#7a7a44") + f'<path d="M0 386 H{W}" stroke="{INK}" stroke-width="2"/>'
    for x in scatter(r, 14, 70):
        n += tiled(x, 50, lambda xx: f'<ellipse cx="{xx:.0f}" cy="{r.uniform(388, 394):.0f}" rx="{r.uniform(22, 48):.0f}" ry="{r.uniform(8, 14):.0f}" fill="#a9b48a" stroke="{INK}" stroke-width="1.2"/>')
    for x in [r.uniform(0, W) for _ in range(40)]:
        h = r.uniform(22, 46)
        n += tiled(x, 10, lambda xx, h=h: f'<path d="M{xx:.0f} 388 q2 {-h / 2:.0f} -2 {-h:.0f}" stroke="#d8d4c4" stroke-width="1.5" fill="none"/><circle cx="{xx - 2:.0f}" cy="{388 - h:.0f}" r="{r.uniform(4, 6.5):.1f}" fill="#f4f2ea"/>')
    out["l4"] = svg(n)
    return out


def berget():
    """Grey stone at the mountain's foot, warm light from inside (Bauer: Trollmor och pojken)."""
    r = random.Random(55)
    out = {}
    out["sky"] = svg(f'<rect width="{W}" height="{H}" fill="url(#s)"/>' + stars(r, 120, 240),
                     grad("s", [(0, "#0f1424"), (0.7, "#1e2536"), (1, "#2b2f3d")]))
    out["l0"] = svg(jagged(250, r, 70, 14, "#2b2f3d"))
    out["l1"] = svg(jagged(290, r, 60, 10, "#3e3e44"))
    wall = jagged(320, r, 70, 7, "#6e6a63", INK, 1.5)
    # a block wedged in a cleft, and the mine's timbered house with warm light in its door
    wall += f'<path d="M534 272 L538 300 L533 326 L537 350 L545 350 L541 326 L546 300 L548 272 Z" fill="#1e2230" stroke="{INK}" stroke-width="1.2"/><path d="M522 274 Q541 246 560 274 Q541 284 522 274 Z" fill="#8a857c" stroke="{INK}" stroke-width="1.5"/><path d="M530 266 q10 -8 20 -2" stroke="#a8a398" stroke-width="2" fill="none"/>'
    wall += '<circle cx="1210" cy="320" r="120" fill="url(#g)"/>'
    wall += (f'<g stroke="{INK}" stroke-width="2"><path d="M1160 352 V258 H1260 V352" fill="#3a2a1e"/>'
             f'<path d="M1176 352 V286 Q1210 262 1244 286 V352 Z" fill="#d48a3a"/><path d="M1148 258 L1210 222 L1272 258 Z" fill="#4a3a30"/>'
             f'<path d="M1160 280 H1176 M1244 280 H1260 M1160 310 H1176 M1244 310 H1260" stroke-width="1.5"/></g>')
    for x in scatter(r, 18, 70):
        wall += tiled(x, 20, lambda xx: f'<path d="M{xx:.0f} {r.uniform(270, 330):.0f} q8 -6 16 0" stroke="#4d5a3a" stroke-width="6" fill="none" stroke-linecap="round"/>')
    out["l2"] = svg(wall + fill_below(350, "#6e6a63"), radial("g", "#d48a3a"))
    slabs = ridge(368, waves(r, [(3, 6), (7, 3)]), "#5a5750", INK, 1.5)
    for x in scatter(r, 12, 110):
        slabs += tiled(x, 80, lambda xx: f'<path d="M{xx:.0f} {r.uniform(374, 392):.0f} l{r.uniform(50, 120):.0f} {r.uniform(6, 18):.0f}" stroke="#8a93a8" stroke-width="3" opacity="0.5"/>')
    for x in scatter(r, 6, 240):
        slabs += tiled(x, 60, lambda xx: f'<path d="M{xx - 50:.0f} 372 Q{xx - 40:.0f} 330 {xx:.0f} 326 Q{xx + 44:.0f} 330 {xx + 54:.0f} 372 Z" fill="#7a766e" stroke="{INK}" stroke-width="1.8"/><path d="M{xx - 24:.0f} 340 q20 -10 40 -4" stroke="#9a968c" stroke-width="3" fill="none"/>')
    out["l3"] = svg(slabs)
    n = fill_below(386, "#5a5750") + f'<path d="M0 386 H{W}" stroke="{INK}" stroke-width="2"/>'
    for x in scatter(r, 16, 80):
        n += tiled(x, 40, lambda xx: f'<ellipse cx="{xx:.0f}" cy="388" rx="{r.uniform(22, 40):.0f}" ry="12" fill="#4d5a3a" stroke="{INK}" stroke-width="1.2"/>')
    for x in scatter(r, 6, 200):
        n += tiled(x, 40, lambda xx: f'<path d="M{xx:.0f} 388 l-10 -30 M{xx:.0f} 388 l0 -36 M{xx:.0f} 388 l12 -28" stroke="#3a5a3a" stroke-width="5" stroke-linecap="round"/>')
    out["l4"] = svg(n)
    return out


def kullen():
    """The light night turning to dawn (Zorn: Midsommardans; Prins Eugen: Sommarnatt vid Tyresö)."""
    r = random.Random(66)
    out = {}
    out["sky"] = svg(f'<rect width="{W}" height="{H}" fill="url(#s)"/><circle cx="420" cy="300" r="120" fill="url(#g)"/><circle cx="420" cy="300" r="36" fill="#f0b85a"/>'
                     + clouds(r, 6, 80, 220, "#e7c9a0", 0.35),
                     grad("s", [(0, "#4f7a80"), (0.5, "#6f9a9a"), (0.82, "#e7c9a0"), (1, "#f0d6a8")]) + radial("g", "#f6d890"))
    out["l0"] = svg(ridge(300, waves(r, [(2, 16), (5, 6)]), "#9fb0a2") + f'<rect x="0" y="292" width="{W}" height="16" fill="#f4eedf" opacity="0.4"/>')
    hill = ridge(330, [(1, 8, 0.0), (3, 5, 1.2)], "#3a4a3c")
    # the hill with the maypole and a ring of dancers, Mosslurven's nest as a dark mound
    hill += '<path d="M680 336 Q900 190 1120 336 Z" fill="#2c3a30"/>'
    hill += '<g stroke="#1d2620" stroke-width="5" fill="none"><path d="M900 266 V150"/><path d="M866 178 H934"/></g><circle cx="878" cy="198" r="13" fill="none" stroke="#1d2620" stroke-width="5"/><circle cx="922" cy="198" r="13" fill="none" stroke="#1d2620" stroke-width="5"/>'
    for i in range(12):
        x = 846 + i * 10
        hill += f'<path d="M{x} 270 l-3 -12 l3 -6 l3 6 z" fill="#f3efe3"/><circle cx="{x}" cy="249" r="2.5" fill="#f3efe3"/>'
    hill += '<path d="M1500 334 Q1550 296 1600 334 Z" fill="#1d2620"/>'
    out["l1"] = svg(hill)
    trees = ""
    for x in [x for x in scatter(r, 10, 150) if not 760 < x < 1040]:
        h = r.uniform(90, 150)
        trees += tiled(x, 60, lambda xx, h=h: f'<path d="M{xx:.0f} 356 V{356 - h * 0.4:.0f}" stroke="#1d2620" stroke-width="6"/><ellipse cx="{xx:.0f}" cy="{356 - h * 0.66:.0f}" rx="{h * 0.3:.0f}" ry="{h * 0.36:.0f}" fill="#1d2620"/><ellipse cx="{xx - h * 0.2:.0f}" cy="{356 - h * 0.5:.0f}" rx="{h * 0.2:.0f}" ry="{h * 0.2:.0f}" fill="#1d2620"/>')
    out["l2"] = svg(trees + ridge(352, waves(r, [(3, 4)]), "#26322a"))
    bush = ridge(370, waves(r, [(2, 5), (6, 3)]), "#3c5a34", INK, 1.2)
    for x in scatter(r, 12, 110):
        bush += tiled(x, 40, lambda xx: f'<ellipse cx="{xx:.0f}" cy="368" rx="{r.uniform(26, 44):.0f}" ry="{r.uniform(16, 24):.0f}" fill="#2c4428" stroke="{INK}" stroke-width="1.2"/>')
    out["l3"] = svg(bush)
    n = fill_below(386, "#7a9a5a") + f'<path d="M0 386 H{W}" stroke="{INK}" stroke-width="2"/>'
    n += grass(r, 388, 260, "#5a7a3e", 10, 30, 2.2) + blooms(r, 388, 80, ["#f3efe3", "#e0788a", "#7aa0d8", "#e8c44a"])
    out["l4"] = svg(n)
    return out


# ------------------------------------------------------------------ the bonus variants
def strawberry(x, base, s=1.0):
    """A wild strawberry plant: three-fold leaves, a white flower and red berries hanging."""
    o = f'<g stroke="{INK}" stroke-width="1">'
    for dx, dy in ((-9, -10), (0, -15), (9, -10)):
        o += f'<path d="M{x:.1f} {base:.1f} L{x + dx * s:.1f} {base + dy * s:.1f}" stroke="#3e6a2e" stroke-width="1.5" fill="none"/>'
        o += f'<ellipse cx="{x + dx * s:.1f}" cy="{base + dy * s - 3 * s:.1f}" rx="{5 * s:.1f}" ry="{3.5 * s:.1f}" fill="#4f8a3a"/>'
    o += f'<path d="M{x:.1f} {base:.1f} q6 -10 14 -8" stroke="#3e6a2e" stroke-width="1.2" fill="none"/>'
    o += f'<path d="M{x + 14 * s:.1f} {base - 8 * s:.1f} l-3 6 l3 4 l3 -4 z" fill="#d8323a"/><path d="M{x + 8 * s:.1f} {base - 4 * s:.1f} l-2.5 5 l2.5 3 l2.5 -3 z" fill="#c8283a"/>'
    o += f'<circle cx="{x - 12 * s:.1f}" cy="{base - 20 * s:.1f}" r="{3 * s:.1f}" fill="#f8f4ea"/><circle cx="{x - 12 * s:.1f}" cy="{base - 20 * s:.1f}" r="1.1" fill="#e8c44a" stroke="none"/>'
    return o + "</g>"


def bonus(layers, seed, warm="#f2c46a"):
    """The region in the warm light of a strawberry place: a golden glow over the sky, fireflies
    in the middle layers and wild strawberries along the ground. Same shapes as the region, so
    a bonus level is plainly the same place, only kinder."""
    r = random.Random(seed)
    out = dict(layers)
    glow = (f'<rect width="{W}" height="{H}" fill="url(#bw)"/>' +
            "".join(f'<circle cx="{r.uniform(0, W):.0f}" cy="{r.uniform(160, 330):.0f}" r="{r.uniform(1.5, 3):.1f}" fill="#fff2a8" opacity="{r.uniform(0.5, 0.95):.2f}"/>' for _ in range(40)))
    out["sky"] = layers["sky"].replace("</defs>", grad("bw", [(0, warm, 0.05), (0.7, warm, 0.35), (1, "#ffe0a0", 0.6)]) + "</defs>").replace("</svg>", glow + "</svg>")
    flies = "".join(f'<circle cx="{x:.0f}" cy="{r.uniform(250, 360):.0f}" r="6" fill="url(#ff)"/><circle cx="{x:.0f}" cy="{r.uniform(250, 360):.0f}" r="1.6" fill="#fff6b0"/>' for x in (r.uniform(0, W) for _ in range(26)))
    out["l2"] = layers["l2"].replace("</defs>", radial("ff", "#fff2a8") + "</defs>").replace("</svg>", flies + "</svg>")
    berries = ""
    for x in scatter(r, 30, 40):
        berries += tiled(x, 30, lambda xx: strawberry(xx, 388, r.uniform(0.9, 1.3)))
    out["l4"] = layers["l4"].replace("</svg>", berries + blooms(r, 388, 40, ["#f8f4ea", "#f8f4ea", "#e8c44a"]) + "</svg>")
    return out


# ------------------------------------------------------------------ title and ending
def farm_by_tarn(dawn):
    """The red cottage seen across the tarn, the maypole beside it: the title in moonlight, the
    ending at sunrise. The title's camera rests near x 600, so the scene sits at x 250-750."""
    r = random.Random(77)
    out = {}
    if dawn:
        sky = svg(f'<rect width="{W}" height="{H}" fill="url(#s)"/><circle cx="700" cy="292" r="150" fill="url(#g)"/><circle cx="700" cy="292" r="42" fill="#f6c25a"/>'
                  + clouds(r, 6, 70, 210, "#f4d2b0", 0.6),
                  grad("s", [(0, "#6a8aa8"), (0.45, "#c8b0b8"), (0.8, "#f2c89a"), (1, "#f8e2b0")]) + radial("g", "#fbe0a0"))
        trees, water, wall, glint = "#3e5444", "#6a7a84", "#a8442e", "#f6d090"
    else:
        sky = svg(f'<rect width="{W}" height="{H}" fill="url(#s)"/>' + stars(r, 80, 220, "#d8dccc")
                  + '<circle cx="660" cy="96" r="80" fill="url(#g)"/><circle cx="660" cy="96" r="32" fill="#e8d9a8"/>',
                  grad("s", [(0, "#0c1622"), (0.7, "#22343c"), (1, "#384a48")]) + radial("g", "#e8d9a8"))
        trees, water, wall, glint = "#1a2c26", "#0d1412", "#6a2a22", "#e8d9a8"
    out["sky"] = sky
    far = ""
    for x in range(0, W, 26):
        far += spruce(x + r.uniform(-6, 6), 300, r.uniform(50, 90), trees)
    out["l0"] = svg(far + fill_below(296, trees))
    # the far shore: the cottage with a lit window, the maypole, then the water and its reflection
    bank = ridge(298, [(2, 3, 0.5)], trees)
    shore = cottage(500, 300, 120, 56, wall, "#2e2622" if not dawn else "#4a3a30", "#e8dcc0" if dawn else "#b8b0a0")
    if not dawn:
        shore += '<rect x="522" y="260" width="18" height="16" fill="#f2c460"/><rect x="580" y="260" width="18" height="16" fill="#f2c460"/>'
    pole = "#2a3a2c" if dawn else "#0e1814"
    shore += (f'<g stroke="{pole}" stroke-width="4" fill="none"><path d="M380 300 V196"/><path d="M352 222 H408"/>'
              f'<circle cx="362" cy="238" r="10"/><circle cx="398" cy="238" r="10"/></g>')
    if dawn:  # the night is over: two small figures and the stolen sounds home again, notes in the air
        shore += "".join(f'<path d="M{x} {y} q4 -2 4 -10" stroke="#3a2a2a" stroke-width="1.5" fill="none"/><ellipse cx="{x - 1}" cy="{y}" rx="3" ry="2.2" fill="#3a2a2a"/>' for x, y in ((420, 230), (446, 214), (470, 236), (640, 222)))
    # only the cottage and the pole mirror in the water, and only down to the near shore
    refl = f'<g transform="translate(0 604) scale(1 -1)" opacity="{0.35 if dawn else 0.28}">{shore}</g>'
    streaks = "".join(f'<ellipse cx="{700 + r.uniform(-30, 30):.0f}" cy="{y}" rx="{r.uniform(20, 50):.0f}" ry="1.5" fill="{glint}" opacity="0.5"/>' for y in range(310, 352, 6))
    out["l1"] = svg(bank + shore + fill_below(300, water) + refl + streaks)
    mist = ""
    for y, op in ((290, 0.25), (318, 0.3)):
        for x in scatter(r, 3, 400):
            w = r.uniform(220, 340)
            mist += tiled(x, w, lambda xx, y=y, op=op, w=w: f'<ellipse cx="{xx:.0f}" cy="{y}" rx="{w:.0f}" ry="9" fill="{"#f4e4cc" if dawn else "#c8d3cf"}" opacity="{op * 0.6:.2f}"/>')
    out["l2"] = svg(mist)
    near = ridge(354, waves(r, [(2, 5), (5, 3)]), "#4a6a50" if dawn else "#2e4434", INK, 1.2)
    near += grass(r, 360, 140, "#3a5a40" if dawn else "#22362a", 20, 56, 2.6)
    out["l3"] = svg(near)
    n = fill_below(386, "#6a8a54" if dawn else "#33483a") + f'<path d="M0 386 H{W}" stroke="{INK}" stroke-width="2"/>'
    n += grass(r, 388, 200, "#557a44" if dawn else "#2a3e30", 10, 34, 2.4)
    if dawn:
        n += blooms(r, 388, 60, ["#f8f4ea", "#e0788a", "#e8c44a"])
    out["l4"] = svg(n)
    return out


REGIONS = {"tradgarden": tradgarden, "skogen": skogen, "tjarnen": tjarnen, "myren": myren, "berget": berget, "kullen": kullen}


def write(name, layers):
    d = os.path.join(OUT, name)
    os.makedirs(d, exist_ok=True)
    for layer, text in layers.items():
        with open(os.path.join(d, layer + ".svg"), "w") as f:
            f.write(text)


def main():
    for i, (name, make) in enumerate(REGIONS.items()):
        write(name, make())
        write(name + "_bonus", bonus(make(), 100 + i))
    write("titel", farm_by_tarn(False))
    write("slut", farm_by_tarn(True))
    print("wrote", len(REGIONS), "regions, their bonus variants, the title and the ending to", OUT)


if __name__ == "__main__":
    main()
