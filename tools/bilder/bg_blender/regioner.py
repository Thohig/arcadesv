# -*- coding: utf-8 -*-
"""Regionernas bortre bakgrundslager (l0, l1, l2) i Blender, bara för webben.

Berget har ett eget skript (berget.py) där allt är byggt för hand. Här görs Trädgården,
Skogen, Tjärnen, Myren och Kullen på ett gemensamt sätt: varje form i lagrets SVG-fil (path,
rect, ellipse, circle) blir en platt kropp med rundade kanter, i sin ordning bakifrån och fram,
och får regionens färg i tre tonsteg efter månljuset från höger: skugga, egen färg och ljus.
Linjer (stroke utan fyllning) blir rör. Genomskinliga former (opacity) och sken
(radialGradient) blir platta och genomskinliga, utan volym och bläck. Det närmaste lagret får
tjockare bläck, det bortersta inget, som i berget.py.

Formerna står i SVG-filen redan en period till vänster och höger om sömmen, så bilderna går
runt i 1800 enheter som förut. Julnatten görs ur regionens _jul-filer (tools/bilder/bg_jul.py).

Ut: assets/backgrounds/<region>{,_jul}/l0.webp, l1.webp, l2.webp i 3600x920 (2x), genomskinliga
där SVG:n är det. SVG-filerna ligger kvar: Macens bilder fångas ur dem (tools/bilder/capture_art.py).

Körs så här (Blender 5.3, ändrar ingen .blend-fil):

    /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P tools/bilder/bg_blender/regioner.py -- [tradgarden,skogen,...|regioner|bonus|titel|alla] [midsommar|jul|båda] [--lager l0,l1,l2,l3,l4] [--skala 2] [--skivor 3]

Med --skivor N görs i stället varje lager i N skivor för 2,5D (docs/planer/PLAN_25D.md): formerna
delas i ritordning, de bakersta i l1_s0.webp och de främsta i l1_s{N-1}.webp, och varje skiva
renderas för sig med sitt eget bläck. Lagt på varandra blir de samma bild som l1.webp, men 2,5D
kan ställa dem på olika djup. Antalet skrivs i skivor.json bredvid. l1.webp rörs inte.
"""

import math
import os
import re
import sys
import xml.etree.ElementTree as ET

import bpy

ROT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
BG = os.path.join(ROT, "assets", "backgrounds")
INK = "#2a2420"
W, H = 1800, 460
REGIONER = ["tradgarden", "skogen", "tjarnen", "myren", "kullen"]
# grupper på kommandoraden; Bergets l0–l2 gör berget.py, så berget tas bara med för l3–l4
GRUPPER = {
    "regioner": REGIONER,
    "bonus": [r + "_bonus" for r in REGIONER + ["berget"]],
    "titel": ["titel", "slut"],
    "alla": REGIONER + ["berget"] + [r + "_bonus" for r in REGIONER + ["berget"]] + ["titel", "slut"],
}
KÄNDA = set(GRUPPER["alla"])

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
VALDA = list(REGIONER)
SÄSONGER = ["midsommar", "jul"]
LAGER = ["l0", "l1", "l2"]
SKALA = 2.0
SKIVOR = 1
i = 0
while i < len(argv):
    a = argv[i]
    if a in ("midsommar", "jul"):
        SÄSONGER = [a]
    elif a == "båda":
        SÄSONGER = ["midsommar", "jul"]
    elif all(r in KÄNDA or r in GRUPPER for r in a.split(",")):
        VALDA = [n for r in a.split(",") for n in GRUPPER.get(r, [r])]
    elif a == "--lager":
        i += 1
        LAGER = argv[i].split(",")
    elif a == "--skala":
        i += 1
        SKALA = float(argv[i])
    elif a == "--skivor":
        i += 1
        SKIVOR = int(argv[i])
    else:
        sys.exit(f"okänt argument: {a}")
    i += 1

LITEN = 80.0  # yta i SVG-enheter² (en prick med radien 5)
TUNN = 4.0    # linjebredd i SVG-enheter
# lager: (största rundning i meter, bläckets radie i meter eller 0)
LAGERFORM = {"l0": (0.05, 0.0), "l1": (0.09, 0.006), "l2": (0.12, 0.011),
             "l3": (0.15, 0.014), "l4": (0.18, 0.017)}
STEG = 0.3          # avståndet mellan två former, bakifrån och fram (större än två rundningar)
MÅNE = (-0.68, 0.45, -0.58)  # månljusets riktning: från höger, framifrån och uppifrån

# ---------------------------------------------------------------------------- färg


def hexrgb(h):
    h = h.strip()
    if len(h) == 4:
        h = "#" + "".join(c * 2 for c in h[1:])
    return tuple(int(h[k:k + 2], 16) / 255.0 for k in (1, 3, 5))


def tohex(c):
    return "#" + "".join(f"{max(0, min(255, round(v * 255))):02x}" for v in c)


def lin(h, a=1.0):
    def f(c):
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    r, g, b = hexrgb(h)
    return (f(r), f(g), f(b), a)


def mörkare(h, k):
    return tohex([v * k for v in hexrgb(h)])


def ljusare(h, k, mot=(0.92, 0.95, 1.0)):
    """Mot månljuset, mindre för mörka färger: en svart siluett ska inte bli blågrå."""
    c = hexrgb(h)
    k *= 0.35 + 0.65 * max(c)
    return tohex([v + (m - v) * k for v, m in zip(c, mot)])


MATERIAL = {}


def toon(hx):
    """Formens färg i tre steg: skugga där månen inte når, egen färg på framsidan, ljus på
    kanterna mot månen. Framsidan får cos = 0,45 (MÅNE), kanterna mot höger och uppåt mer."""
    if hx in MATERIAL:
        return MATERIAL[hx]
    m = bpy.data.materials.new("Färg " + hx)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    N = nt.nodes.new
    L = nt.links.new
    ut = N("ShaderNodeOutputMaterial")
    diff = N("ShaderNodeBsdfDiffuse")
    diff.inputs["Color"].default_value = (1, 1, 1, 1)
    s2r = N("ShaderNodeShaderToRGB")
    L(diff.outputs[0], s2r.inputs[0])
    bw = N("ShaderNodeRGBToBW")
    L(s2r.outputs["Color"], bw.inputs[0])
    r = N("ShaderNodeValToRGB")
    r.color_ramp.interpolation = "CONSTANT"
    els = r.color_ramp.elements
    els[0].position = 0.0
    els[0].color = lin(mörkare(hx, 0.74))
    els[1].position = 0.3
    els[1].color = lin(hx)
    e = els.new(0.56)
    e.color = lin(ljusare(hx, 0.2))
    L(bw.outputs[0], r.inputs[0])
    em = N("ShaderNodeEmission")
    L(r.outputs[0], em.inputs[0])
    L(em.outputs[0], ut.inputs[0])
    MATERIAL[hx] = m
    return m


def genomskinlig(hx, alfa):
    m = bpy.data.materials.new(f"Slöja {hx} {alfa:.2f}")
    m.use_nodes = True
    m.surface_render_method = "BLENDED"
    nt = m.node_tree
    nt.nodes.clear()
    N = nt.nodes.new
    L = nt.links.new
    em = N("ShaderNodeEmission"); em.inputs[0].default_value = lin(hx)
    tr = N("ShaderNodeBsdfTransparent")
    mix = N("ShaderNodeMixShader"); mix.inputs[0].default_value = alfa
    L(tr.outputs[0], mix.inputs[1]); L(em.outputs[0], mix.inputs[2])
    ut = N("ShaderNodeOutputMaterial")
    L(mix.outputs[0], ut.inputs[0])
    return m


def glöd(hx, alfa):
    """Ett runt sken som SVG:ns radialGradient: genomskinligt mot kanten (objektet är en
    cirkel med radien 1, skalad)."""
    m = bpy.data.materials.new(f"Sken {hx}")
    m.use_nodes = True
    m.surface_render_method = "BLENDED"
    nt = m.node_tree
    nt.nodes.clear()
    N = nt.nodes.new
    L = nt.links.new
    tc = N("ShaderNodeTexCoord")
    grad = N("ShaderNodeTexGradient"); grad.gradient_type = "SPHERICAL"
    L(tc.outputs["Object"], grad.inputs[0])
    gang = N("ShaderNodeMath"); gang.operation = "MULTIPLY"; gang.inputs[1].default_value = alfa
    L(grad.outputs[1], gang.inputs[0])
    em = N("ShaderNodeEmission"); em.inputs[0].default_value = lin(hx)
    tr = N("ShaderNodeBsdfTransparent")
    mix = N("ShaderNodeMixShader")
    L(gang.outputs[0], mix.inputs[0]); L(tr.outputs[0], mix.inputs[1]); L(em.outputs[0], mix.inputs[2])
    ut = N("ShaderNodeOutputMaterial")
    L(mix.outputs[0], ut.inputs[0])
    return m


# ---------------------------------------------------------------------------- SVG

TAL = r"-?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?"


def stigar(d):
    """En path:s d till delvägar [(punkter [(x, y)], sluten)]; Q och C delas i raka bitar."""
    tok = re.findall(r"[MmLlHhVvQqCcZz]|" + TAL, d)
    ut = []
    pts = []
    x = y = 0.0
    sx = sy = 0.0
    cmd = None
    k = 0

    def tal():
        nonlocal k
        v = float(tok[k]); k += 1
        return v

    def avsluta(sluten):
        nonlocal pts
        if len(pts) >= 2:
            ut.append((pts, sluten))
        pts = []

    while k < len(tok):
        t = tok[k]
        if re.match(r"[A-Za-z]", t):
            cmd = t; k += 1
            if cmd in "Zz":
                avsluta(True)
                x, y = sx, sy
                continue
        if cmd in "Mm":
            avsluta(False)
            nx, ny = tal(), tal()
            if cmd == "m":
                nx += x; ny += y
            x, y = nx, ny
            sx, sy = x, y
            pts = [(x, y)]
            cmd = "L" if cmd == "M" else "l"
        elif cmd in "Ll":
            nx, ny = tal(), tal()
            if cmd == "l":
                nx += x; ny += y
            x, y = nx, ny
            pts.append((x, y))
        elif cmd in "Hh":
            nx = tal()
            x = nx + (x if cmd == "h" else 0)
            pts.append((x, y))
        elif cmd in "Vv":
            ny = tal()
            y = ny + (y if cmd == "v" else 0)
            pts.append((x, y))
        elif cmd in "Qq":
            cx, cy, nx, ny = tal(), tal(), tal(), tal()
            if cmd == "q":
                cx += x; cy += y; nx += x; ny += y
            for s in range(1, 9):
                u = s / 8
                pts.append(((1 - u) ** 2 * x + 2 * (1 - u) * u * cx + u * u * nx,
                            (1 - u) ** 2 * y + 2 * (1 - u) * u * cy + u * u * ny))
            x, y = nx, ny
        elif cmd in "Cc":
            c1x, c1y, c2x, c2y, nx, ny = (tal() for _ in range(6))
            if cmd == "c":
                c1x += x; c1y += y; c2x += x; c2y += y; nx += x; ny += y
            for s in range(1, 11):
                u = s / 10
                a, b, c, e = (1 - u) ** 3, 3 * (1 - u) ** 2 * u, 3 * (1 - u) * u * u, u ** 3
                pts.append((a * x + b * c1x + c * c2x + e * nx, a * y + b * c1y + c * c2y + e * ny))
            x, y = nx, ny
        else:
            k += 1
    avsluta(False)
    return ut


def ellips(cx, cy, rx, ry, n=36):
    return [(cx + rx * math.cos(2 * math.pi * k / n), cy + ry * math.sin(2 * math.pi * k / n)) for k in range(n)]


def transform(s):
    """translate och scale (det som finns i filerna) till en funktion (x, y) -> (x, y)."""
    fs = []
    for namn, args in re.findall(r"(translate|scale)\(([^)]*)\)", s or ""):
        v = [float(a) for a in re.findall(TAL, args)]
        if namn == "translate":
            fs.append(("t", v[0], v[1] if len(v) > 1 else 0.0))
        else:
            fs.append(("s", v[0], v[1] if len(v) > 1 else v[0]))

    def f(p):
        x, y = p
        for typ, a, b in reversed(fs):
            if typ == "t":
                x, y = x + a, y + b
            else:
                x, y = x * a, y * b
        return (x, y)
    return f


def former(path):
    """Lagrets former i ritordning: dicts med delvägar, fyllning, linje och genomskinlighet."""
    rot = ET.parse(path).getroot()
    ns = "{http://www.w3.org/2000/svg}"
    grad = {}
    for g in rot.iter(ns + "radialGradient"):
        stop = g.find(ns + "stop")
        grad[g.get("id")] = stop.get("stop-color")
    ut = []

    ÄRVS = ("fill", "stroke", "stroke-width", "stroke-linecap")

    def gå(el, tf, alfa, arv):
        tag = el.tag.replace(ns, "")
        if tag == "defs":
            return
        arv = dict(arv)
        for k in ÄRVS:  # en grupps fyllning och linje gäller det i den
            if el.get(k) is not None:
                arv[k] = el.get(k)
        a = alfa * float(el.get("opacity", 1)) * float(el.get("fill-opacity", 1))
        f = el.get("transform")
        if f:
            inre = transform(f)
            tf2 = (lambda p, inre=inre, tf=tf: tf(inre(p)))
        else:
            tf2 = tf
        if tag in ("svg", "g"):
            for c in el:
                gå(c, tf2, a, arv)
            return
        if tag == "path":
            delar = stigar(el.get("d", ""))
        elif tag == "rect":
            x, y, w, h = (float(el.get(k, 0)) for k in ("x", "y", "width", "height"))
            delar = [([(x, y), (x + w, y), (x + w, y + h), (x, y + h)], True)]
        elif tag in ("ellipse", "circle"):
            cx, cy = float(el.get("cx", 0)), float(el.get("cy", 0))
            rx = float(el.get("rx", el.get("r", 0)))
            ry = float(el.get("ry", el.get("r", 0)))
            delar = [(ellips(cx, cy, rx, ry), True)]
        else:
            return
        fill = arv.get("fill", "#000")
        sken = None
        m = re.match(r"url\(#(\w+)\)", fill or "")
        if m:
            sken = grad.get(m.group(1))
            fill = None
        if fill == "none":
            fill = None
        delar = [([tf2(p) for p in pts], sl) for pts, sl in delar]
        ut.append({"delar": delar, "fill": fill, "stroke": arv.get("stroke"), "sw": float(arv.get("stroke-width", 1)),
                   "alfa": a, "sken": sken, "tag": tag, "rund": arv.get("stroke-linecap") == "round"})

    gå(rot, lambda p: p, 1.0, {})
    return ut


# ---------------------------------------------------------------------------- Blender

def ny_scen(skala):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    MATERIAL.clear()  # materialen från förra scenen finns inte längre
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_EEVEE"
    sc.render.resolution_x = int(W * skala)
    sc.render.resolution_y = int(H * skala)
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = True
    sc.render.filter_size = 1.0
    sc.view_settings.view_transform = "Standard"
    sc.view_settings.look = "None"
    sc.eevee.taa_render_samples = 16
    sc.render.image_settings.file_format = "WEBP"
    sc.render.image_settings.color_mode = "RGBA"
    sc.render.image_settings.quality = 90
    world = bpy.data.worlds.new("Natt")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.0
    sc.world = world
    cam = bpy.data.cameras.new("Kamera")
    cam.type = "ORTHO"
    cam.ortho_scale = W / 100.0
    cam.sensor_fit = "HORIZONTAL"
    cam.clip_start = 0.1
    cam.clip_end = 2000
    co = bpy.data.objects.new("Kamera", cam)
    co.location = (W / 200.0, -20.0, H / 200.0)
    co.rotation_euler = (math.radians(90), 0, 0)
    sc.collection.objects.link(co)
    sc.camera = co
    sol = bpy.data.lights.new("Måne", "SUN")
    sol.energy = math.pi  # så att ljusstyrkan blir cos(vinkeln mot månen)
    sol.color = (1, 1, 1)
    sol.use_shadow = False
    so = bpy.data.objects.new("Måne", sol)
    so.rotation_mode = "QUATERNION"
    from mathutils import Vector
    so.rotation_quaternion = Vector(MÅNE).normalized().to_track_quat("-Z", "Y")
    sc.collection.objects.link(so)
    return sc


def yta(pts):
    a = 0.0
    p = 0.0
    for k in range(len(pts)):
        x0, y0 = pts[k]
        x1, y1 = pts[(k + 1) % len(pts)]
        a += x0 * y1 - x1 * y0
        p += math.hypot(x1 - x0, y1 - y0)
    return abs(a) / 2, p


def rena(pts):
    ut = []
    for p in pts:
        if not ut or abs(p[0] - ut[-1][0]) > 0.01 or abs(p[1] - ut[-1][1]) > 0.01:
            ut.append(p)
    if len(ut) > 2 and abs(ut[0][0] - ut[-1][0]) < 0.01 and abs(ut[0][1] - ut[-1][1]) < 0.01:
        ut.pop()
    return ut


def kurva(namn, delar, djup, coll, mat, rundning=0.0, rör=0.0, platt=False):
    """Delvägarna (i spelenheter) som en kurva i planet y = djup: fylld med rundade kanter,
    eller ett rör med radien rör (meter). Bildens y nedåt blir z uppåt."""
    cu = bpy.data.curves.new(namn, "CURVE")
    if rör:
        cu.dimensions = "3D"
        cu.bevel_depth = rör
        cu.bevel_resolution = 2
        cu.use_fill_caps = True
    else:
        cu.dimensions = "2D"
        cu.fill_mode = "BOTH"
        if not platt:
            cu.extrude = 0.004
            cu.bevel_depth = rundning
            cu.bevel_resolution = 3
    for pts, sluten in delar:
        if sluten and not rör:
            # moturs i Blenders plan (y uppåt), annars vänds rundningens normaler inåt
            a = sum(x0 * (H - y1) - x1 * (H - y0) for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]))
            if a < 0:
                pts = pts[::-1]
        sp = cu.splines.new("POLY")
        sp.points.add(len(pts) - 1)
        for k, (x, y) in enumerate(pts):
            sp.points[k].co = (x / 100.0, (H - y) / 100.0, 0.0, 1.0)
        sp.use_cyclic_u = sluten
    cu.materials.append(mat)
    ob = bpy.data.objects.new(namn, cu)
    ob.rotation_euler = (math.radians(90), 0, 0)
    ob.location = (0.0, djup, 0.0)
    coll.objects.link(ob)
    return ob


def bygg(sc, path, lager):
    maxrund, bläck = LAGERFORM[lager]
    fast = bpy.data.collections.new("Former"); sc.collection.children.link(fast)
    slöjor = bpy.data.collections.new("Slöjor"); sc.collection.children.link(slöjor)
    fs = former(path)
    n = len(fs)
    # det som ritas sist ligger närmast kameran; varje delväg ett eget steg, så att den som
    # ligger framför döljer de andras kanter och bläck
    plats = sum(len(f["delar"]) for f in fs) + 1
    före = set(bpy.data.objects)
    for k, f in enumerate(fs):
        # (de nya kropparna från förra formen hör till dess skiva: bakifrån och fram, lika många former var)
        for ob in set(bpy.data.objects) - före:
            ob["skiva"] = min(SKIVOR - 1, (k - 1) * SKIVOR // max(n, 1))
        före = set(bpy.data.objects)
        plats -= len(f["delar"])
        djup = plats * STEG
        namn = f"{f['tag']}{k}"
        if f["sken"]:
            for pts, _ in f["delar"]:
                xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
                cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
                r = (max(xs) - min(xs)) / 2
                bpy.ops.mesh.primitive_circle_add(vertices=48, radius=1, fill_type="NGON",
                                                  location=(cx / 100, djup - STEG / 2, (H - cy) / 100), rotation=(math.radians(90), 0, 0))
                ob = bpy.context.object
                ob.scale = (r / 100, r / 100, 1)
                ob.data.materials.append(glöd(f["sken"], f["alfa"]))
                for c in ob.users_collection:
                    c.objects.unlink(ob)
                slöjor.objects.link(ob)
            continue
        fylld = False
        if f["fill"]:
            delar = []
            for pts, _ in f["delar"]:
                pts = rena(pts)
                if len(pts) >= 3 and yta(pts)[0] > 1.0:
                    delar.append((pts, True))
            fylld = bool(delar)
        if fylld:
            if f["alfa"] < 0.99:
                kurva(namn, delar, djup, slöjor, genomskinlig(f["fill"], f["alfa"]), platt=True)
                continue
            # rundningen efter formens tjocklek: smala former (stammar, strån) nästan platta
            a = sum(yta(p)[0] for p, _ in delar)
            o = sum(yta(p)[1] for p, _ in delar)
            tjock = 2 * a / max(o, 1e-6) / 100.0
            # varje delväg för sig: SVG fyller överlappande delvägar (nonzero), en kurva gör hål
            for j, d in enumerate(delar):
                a1, o1 = yta(d[0])
                tj = min(tjock, 2 * a1 / max(o1, 1e-6) / 100.0)
                # små former (prickar, eldflugor) utan bläck: en ring runt dem blir ett o
                kurva(f"{namn}_{j}", [d], djup + (len(delar) - 1 - j) * STEG, fast if a1 >= LITEN else slöjor,
                      toon(f["fill"]), rundning=min(maxrund, tj * 0.45))
        # linjer: rör, om formen inte har en fyllning som de bara ramar in (tunna ramar ritar
        # bläcket); en path med bara stroke har i SVG svart fyllning, men utan yta
        if f["stroke"] and f["stroke"] != "none" and (not fylld or f["sw"] >= 2.5):
            delar = [(rena(p), sl) for p, sl in f["delar"]]
            delar = [(p, sl) for p, sl in delar if len(p) >= 2]
            if not delar:
                continue
            mat = toon(f["stroke"]) if f["alfa"] >= 0.99 else genomskinlig(f["stroke"], f["alfa"])
            # tunna streck (strån) utan bläck: med kontur blir de svarta
            kurva(namn + "_rör", delar, djup - STEG * 0.5, fast if f["alfa"] >= 0.99 and f["sw"] >= TUNN else slöjor,
                  mat, rör=max(0.004, f["sw"] / 200.0))
    for ob in set(bpy.data.objects) - före:
        ob["skiva"] = SKIVOR - 1
    # kurvorna blir nät, så att Line Art ser dem
    bpy.ops.object.select_all(action="DESELECT")
    for ob in list(fast.objects) + list(slöjor.objects):
        if ob.type == "CURVE":
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
    if bpy.context.selected_objects:
        bpy.ops.object.convert(target="MESH")
    # framsidan och rundningen hänger inte ihop efter omvandlingen: lösa kanter ritar Line Art
    # som konturer, så de fogas ihop
    import bmesh
    for ob in list(fast.objects):
        if ob.type == "MESH":
            bm = bmesh.new()
            bm.from_mesh(ob.data)
            bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.0008)
            bm.to_mesh(ob.data)
            bm.free()
    if bläck:
        bpy.ops.object.grease_pencil_add(type="LINEART_SCENE")
        gp = bpy.context.object
        gp.name = "Bläck"
        mod = gp.modifiers[0]
        mod.source_type = "COLLECTION"
        mod.source_collection = fast
        mod.radius = bläck
        mod.use_crease = False
        mod.use_intersection = False
        mod.overscan = 0.2
        mod.use_image_boundary_trimming = True
        mat = mod.target_material or gp.active_material
        if mat and mat.grease_pencil:
            mat.grease_pencil.color = lin(INK)
    return n


for region in VALDA:
    for säsong in SÄSONGER:
        mapp = os.path.join(BG, region + ("_jul" if säsong == "jul" else ""))
        for lager in LAGER:
            if region == "berget" and lager in ("l0", "l1", "l2"):
                continue  # berget.py
            sc = ny_scen(SKALA)
            n = bygg(sc, os.path.join(mapp, lager + ".svg"), lager)
            if SKIVOR <= 1:
                sc.render.filepath = os.path.join(mapp, lager + ".webp")
                bpy.ops.render.render(write_still=True)
                print("SKREV", sc.render.filepath, n, "former", os.path.getsize(sc.render.filepath))
                continue
            for s in range(SKIVOR):
                # bara skivans kroppar syns, och bara de ger bläck och skymmer bläck
                for ob in bpy.data.objects:
                    if "skiva" in ob:
                        med = ob["skiva"] == s
                        ob.hide_render = not med
                        ob.lineart.usage = "INHERIT" if med else "EXCLUDE"
                sc.render.filepath = os.path.join(mapp, f"{lager}_s{s}.webp")
                bpy.ops.render.render(write_still=True)
                print("SKREV", sc.render.filepath, os.path.getsize(sc.render.filepath))
            import json
            fil = os.path.join(mapp, "skivor.json")
            alla = json.load(open(fil)) if os.path.exists(fil) else {}
            alla[lager] = SKIVOR
            with open(fil, "w") as ut:
                json.dump(dict(sorted(alla.items())), ut)
                ut.write("\n")
