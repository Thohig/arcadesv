# -*- coding: utf-8 -*-
"""Bergets bortre bakgrundslager (l0, l1, l2) renderade i Blender, bara för webben.

Piloten från utredningen 2026-12-13: Blender som kulissfabrik, inte som 3D-motor. Lagren
byggs efter konturerna i assets/backgrounds/berget/l0-l2.svg (samma horisont som förut), får
volym, månljus från höger och skuggor, och renderas platt tecknat: två tonsteg per material
(Shader to RGB + konstant färgramp), regionens färger, bläckkontur från Line Art på de två
närmare lagren och ingen på det bortersta, som i tools/bilder/bg_vector.py.

Lagren går runt i 1800 enheter som de andra lagren: allt byggs tre gånger, förskjutet en
period åt vardera hållet, så skuggor, ljus och linjer möts vid sömmen. En spelenhet är 1 cm.

Julnatten (berget_jul) får snö på bergens ovansidor och ett kallare månljus.

Ut: assets/backgrounds/berget{,_jul}/l0.webp, l1.webp, l2.webp i 3600x920 (2x) med
genomskinlig himmel. SVG-filerna ligger kvar: Macens bilder fångas ur dem
(tools/bilder/capture_art.py), och webben använder dem när den fångar.

Körs så här (Blender 5.3, ändrar ingen .blend-fil):

    /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P tools/bilder/bg_blender/berget.py -- [midsommar|jul|båda] [--lager l0,l1,l2] [--skala 2]
"""

import math
import os
import random
import re
import sys

import bmesh
import bpy

ROT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
BG = os.path.join(ROT, "assets", "backgrounds")
W, H = 1800, 460        # lagrets storlek i spelenheter
P = W / 100.0           # perioden i meter
INK = "#2a2420"

# ---------------------------------------------------------------------------- argument

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
SÄSONGER = ["midsommar", "jul"]
LAGER = ["l0", "l1", "l2"]
SKALA = 2
i = 0
while i < len(argv):
    a = argv[i]
    if a in ("midsommar", "jul"):
        SÄSONGER = [a]
    elif a == "båda":
        SÄSONGER = ["midsommar", "jul"]
    elif a == "--lager":
        i += 1
        LAGER = argv[i].split(",")
    elif a == "--skala":
        i += 1
        SKALA = float(argv[i])
    else:
        sys.exit(f"okänt argument: {a}")
    i += 1

# ---------------------------------------------------------------------------- hjälp


def lin(h):
    """#rrggbb (sRGB) till linjär RGBA, som färgrampen vill ha."""
    def f(c):
        c /= 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return (f(int(h[1:3], 16)), f(int(h[3:5], 16)), f(int(h[5:7], 16)), 1.0)


def bildz(y):
    """Bildens y (0 överst, 460 nederst) till höjd i meter."""
    return (H - y) / 100.0


def kontur(namn):
    """Första polylinjen i lagrets SVG: [(x, y)] i spelenheter, från 0 till 1800."""
    text = open(os.path.join(BG, "berget", namn + ".svg"), encoding="utf-8").read()
    d = re.search(r'<path d="M0 460 ([^"]*?) L1800 460 Z"', text).group(1)
    return [(float(x), float(y)) for x, y in re.findall(r"L([\d.]+) ([\d.]+)", d)]


def periodisk(pts):
    """En funktion x (meter, vilket som helst) -> toppens höjd i meter, linjärt mellan punkterna."""
    xs = [p[0] / 100.0 for p in pts]
    zs = [bildz(p[1]) for p in pts]

    def f(x):
        x %= P
        for k in range(len(xs) - 1):
            if xs[k] <= x <= xs[k + 1]:
                t = (x - xs[k]) / (xs[k + 1] - xs[k])
                return zs[k] + (zs[k + 1] - zs[k]) * t
        return zs[-1]
    return f


def smooth(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3 - 2 * t)


# ---------------------------------------------------------------------------- material

def toon(namn, skugga, ljus, snö=None, varm=False, snögräns=0.0, kant=1.0):
    """Platt tecknat material: månljuset delar ytan i skugga och ljus. snö: (skugga, ljus) för
    ytor som vetter uppåt över snögränsen. varm: lyktans orange sken ger två varma steg."""
    m = bpy.data.materials.new(namn)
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
    # månljuset: ljusstyrkan, i två steg
    sep = N("ShaderNodeSeparateColor")
    L(s2r.outputs["Color"], sep.inputs[0])
    lum = N("ShaderNodeMath"); lum.operation = "MAXIMUM"
    L(sep.outputs[1], lum.inputs[0]); L(sep.outputs[2], lum.inputs[1])

    def ramp(a, b):
        r = N("ShaderNodeValToRGB")
        r.color_ramp.interpolation = "CONSTANT"
        r.color_ramp.elements[0].color = lin(a)
        r.color_ramp.elements[1].position = kant / 3.0
        r.color_ramp.elements[1].color = lin(b)
        L(lum.outputs[0], r.inputs[0])
        return r

    färg = ramp(skugga, ljus).outputs[0]
    if snö:
        sr = ramp(*snö)
        geo = N("ShaderNodeNewGeometry")
        sepn = N("ShaderNodeSeparateXYZ"); L(geo.outputs["Normal"], sepn.inputs[0])
        sepp = N("ShaderNodeSeparateXYZ"); L(geo.outputs["Position"], sepp.inputs[0])
        # snögränsen böljar lite längs berget
        brus = N("ShaderNodeTexNoise"); brus.inputs["Scale"].default_value = 1.3
        brus.noise_dimensions = "1D"
        L(sepp.outputs[0], brus.inputs["W"])
        gräns = N("ShaderNodeMapRange")
        gräns.inputs["To Min"].default_value = snögräns - 0.25
        gräns.inputs["To Max"].default_value = snögräns + 0.25
        L(brus.outputs[0], gräns.inputs[0])
        över = N("ShaderNodeMath"); över.operation = "GREATER_THAN"
        L(sepp.outputs[2], över.inputs[0]); L(gräns.outputs[0], över.inputs[1])
        uppåt = N("ShaderNodeMath"); uppåt.operation = "GREATER_THAN"
        L(sepn.outputs[2], uppåt.inputs[0]); uppåt.inputs[1].default_value = 0.42
        båda = N("ShaderNodeMath"); båda.operation = "MULTIPLY"
        L(över.outputs[0], båda.inputs[0]); L(uppåt.outputs[0], båda.inputs[1])
        mix = N("ShaderNodeMix"); mix.data_type = "RGBA"
        L(båda.outputs[0], mix.inputs[0]); L(färg, mix.inputs[6]); L(sr.outputs[0], mix.inputs[7])
        färg = mix.outputs[2]
    if varm:
        # lyktans sken: rött minus blått i ljuset, i två steg mot orange
        d = N("ShaderNodeMath"); d.operation = "SUBTRACT"
        L(sep.outputs[0], d.inputs[0]); L(sep.outputs[2], d.inputs[1])
        steg = N("ShaderNodeValToRGB"); steg.color_ramp.interpolation = "CONSTANT"
        steg.color_ramp.elements[0].color = (0, 0, 0, 1)
        steg.color_ramp.elements[1].position = 0.12
        steg.color_ramp.elements[1].color = (0.22, 0.22, 0.22, 1)
        e = steg.color_ramp.elements.new(0.45); e.color = (0.45, 0.45, 0.45, 1)
        L(d.outputs[0], steg.inputs[0])
        mix = N("ShaderNodeMix"); mix.data_type = "RGBA"
        L(steg.outputs[0], mix.inputs[0]); L(färg, mix.inputs[6])
        mix.inputs[7].default_value = lin("#d48a3a")
        färg = mix.outputs[2]
    em = N("ShaderNodeEmission")
    L(färg, em.inputs[0])
    L(em.outputs[0], ut.inputs[0])
    return m


def platt(namn, hexf, styrka=1.0):
    """Självlysande enfärgat material (dörrens sken)."""
    m = bpy.data.materials.new(namn)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    em = nt.nodes.new("ShaderNodeEmission")
    em.inputs[0].default_value = lin(hexf)
    em.inputs[1].default_value = styrka
    ut = nt.nodes.new("ShaderNodeOutputMaterial")
    nt.links.new(em.outputs[0], ut.inputs[0])
    return m


def glöd(namn, hexf, alfa):
    """Ett mjukt runt sken som SVG:ns radialgradient: genomskinligt mot kanten."""
    m = bpy.data.materials.new(namn)
    m.use_nodes = True
    m.surface_render_method = "BLENDED"
    nt = m.node_tree
    nt.nodes.clear()
    N = nt.nodes.new
    L = nt.links.new
    tc = N("ShaderNodeTexCoord")
    grad = N("ShaderNodeTexGradient"); grad.gradient_type = "SPHERICAL"
    mp = N("ShaderNodeMapping")
    mp.inputs["Location"].default_value = (0, 0, 0)
    L(tc.outputs["Object"], mp.inputs[0]); L(mp.outputs[0], grad.inputs[0])
    gang = N("ShaderNodeMath"); gang.operation = "MULTIPLY"; gang.inputs[1].default_value = alfa
    L(grad.outputs[1], gang.inputs[0])
    em = N("ShaderNodeEmission"); em.inputs[0].default_value = lin(hexf)
    tr = N("ShaderNodeBsdfTransparent")
    mix = N("ShaderNodeMixShader")
    L(gang.outputs[0], mix.inputs[0]); L(tr.outputs[0], mix.inputs[1]); L(em.outputs[0], mix.inputs[2])
    ut = N("ShaderNodeOutputMaterial")
    L(mix.outputs[0], ut.inputs[0])
    return m


# ---------------------------------------------------------------------------- geometri

def mesh_obj(namn, verts, faces, mat, coll, smooth_shade=False, sluten=False):
    me = bpy.data.meshes.new(namn)
    me.from_pydata(verts, [], faces)
    if sluten:  # en sluten kropp: ytorna utåt, så att snön hamnar på ovansidan
        bm = bmesh.new()
        bm.from_mesh(me)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.to_mesh(me)
        bm.free()
    me.update()
    if smooth_shade:
        for p in me.polygons:
            p.use_smooth = True
    me.materials.append(mat)
    ob = bpy.data.objects.new(namn, me)
    coll.objects.link(ob)
    return ob


def bergskam(namn, topp, mat, coll, djup=3.0, kam=1.0, steg=0.25, ojämn=0.0, frö=1, slät=False):
    """En bergskam efter konturen topp(x): framkanten (y = 0) ligger vid marken (z = 0) så att
    lagret är fyllt ned till botten, kammen (y = kam) har konturens höjd, baksidan faller.
    ojämn: slumpade kanter (fasetterat berg), periodiska i x så att sömmen håller."""
    rnd = random.Random(frö)
    nx = int(round(P / steg))
    ys = [0.0, kam * 0.35, kam * 0.7, kam, kam + (djup - kam) * 0.5, djup]
    bs = [0.0, 0.55, 0.88, 1.0, 0.75, 0.25]
    brus = [[rnd.uniform(-1, 1) for _ in ys] for _ in range(nx)]
    verts = []
    # en enda yta över tre perioder: en kant mitt i bilden ritar Line Art som ett streck
    x0 = -P
    n = 3 * nx + 1
    for i in range(n):
        x = x0 + i * steg
        k = int(round((x % P) / steg)) % nx
        for j, (y, b) in enumerate(zip(ys, bs)):
            z = topp(x) * b
            yy = y
            if ojämn and 0 < j < len(ys) - 1:
                z += brus[k][j] * ojämn * b
                if j >= 2:
                    yy += brus[(k + 3) % nx][j] * ojämn * 0.3
            verts.append((x, yy, max(0.0, z)))
    m = len(ys)
    faces = []
    for i in range(n - 1):
        for j in range(m - 1):
            a = i * m + j
            faces.append((a, a + m, a + m + 1, a + 1))
    return mesh_obj(namn, verts, faces, mat, coll, smooth_shade=slät)


def djup_vid(topp, x, z, kam=1.0):
    """Var på framsidan av bergskam() höjden z ligger, för x: (y, z). Söker längs framsidan."""
    ys = [0.0, kam * 0.35, kam * 0.7, kam]
    bs = [0.0, 0.55, 0.88, 1.0]
    t = topp(x)
    if t <= 0:
        return 0.0
    f = min(0.999, max(0.0, z / t))
    for k in range(3):
        if bs[k] <= f <= bs[k + 1]:
            u = (f - bs[k]) / (bs[k + 1] - bs[k])
            return ys[k] + (ys[k + 1] - ys[k]) * u
    return kam


def låda(namn, x0, x1, z0, z1, y0, y1, mat, coll):
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
         (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    f = [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 6, 7), (0, 3, 2, 1)]
    return mesh_obj(namn, v, f, mat, coll, sluten=True)


def sten(namn, x, y, z, r, mat, coll, frö):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=r, location=(x, y, z))
    ob = bpy.context.object
    ob.name = namn
    rnd = random.Random(frö)
    for v in ob.data.vertices:
        v.co.x *= rnd.uniform(0.85, 1.25)
        v.co.z *= rnd.uniform(0.55, 0.8)
        v.co.y *= rnd.uniform(0.8, 1.1)
    ob.data.materials.append(mat)
    for c in ob.users_collection:
        c.objects.unlink(ob)
    coll.objects.link(ob)
    return ob


def gran(namn, x, y, z, h, mat, coll):
    """En enkel gran: tre kottar på varandra, fasetterade."""
    obs = []
    for k in range(3):
        r = h * (0.32 - k * 0.08)
        zz = z + h * (0.15 + k * 0.25)
        bpy.ops.mesh.primitive_cone_add(vertices=7, radius1=r, radius2=0, depth=h * 0.5, location=(x, y, zz + h * 0.2))
        ob = bpy.context.object
        ob.data.materials.append(mat)
        for c in ob.users_collection:
            c.objects.unlink(ob)
        coll.objects.link(ob)
        obs.append(ob)
    return obs


def tuva(namn, x, y, z, mat, coll):
    """En grästuva: några smala blad som SVG:ns 'q8 -6 16 0'."""
    verts, faces = [], []
    for k, (dxx, h, lut) in enumerate([(-0.06, 0.10, -0.05), (0.0, 0.14, 0.0), (0.06, 0.11, 0.05)]):
        b = len(verts)
        verts += [(x + dxx - 0.015, y, z), (x + dxx + 0.015, y, z), (x + dxx + lut, y - 0.01, z + h)]
        faces.append((b, b + 1, b + 2))
    return mesh_obj(namn, verts, faces, mat, coll)


# ---------------------------------------------------------------------------- scenen

def ny_scen(säsong, skala):
    bpy.ops.wm.read_factory_settings(use_empty=True)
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
    # kameran: ortografisk, exakt en period bred
    cam = bpy.data.cameras.new("Kamera")
    cam.type = "ORTHO"
    cam.ortho_scale = P
    cam.sensor_fit = "HORIZONTAL"
    co = bpy.data.objects.new("Kamera", cam)
    co.location = (P / 2, -20.0, H / 200.0)
    co.rotation_euler = (math.radians(90), 0, 0)
    cam.clip_start = 0.1
    cam.clip_end = 60
    sc.collection.objects.link(co)
    sc.camera = co
    # månen: från höger, lite framifrån och uppifrån
    sol = bpy.data.lights.new("Mane", "SUN")
    sol.energy = 3.0 if säsong == "midsommar" else 3.4
    sol.color = (0.92, 0.95, 1.0) if säsong == "midsommar" else (0.85, 0.92, 1.0)
    sol.angle = math.radians(1.0)
    so = bpy.data.objects.new("Mane", sol)
    so.rotation_euler = (math.radians(58), math.radians(-38), math.radians(28))
    sc.collection.objects.link(so)
    return sc


def lineart(sc, coll, radie, namn="Bläck"):
    """Bläckkonturen: Line Art över lagrets samling, i bläckfärg, radie i meter."""
    bpy.ops.object.grease_pencil_add(type="LINEART_SCENE")
    gp = bpy.context.object
    gp.name = namn
    mod = gp.modifiers[0]
    mod.source_type = "COLLECTION"
    mod.source_collection = coll
    mod.use_object_instances = True
    mod.radius = radie
    mod.use_crease = False
    mod.use_intersection = True
    mod.overscan = 0.2
    mod.use_image_boundary_trimming = True
    mat = mod.target_material or gp.active_material
    if mat and mat.grease_pencil:
        c = lin(INK)
        mat.grease_pencil.color = c
    return gp


# ---------------------------------------------------------------------------- lagren

FÄRG = {
    # lager: (skugga, ljus) midsommar, (skugga, ljus) jul, snö (skugga, ljus)
    "l0": (("#2b2f3d", "#363b4d"), ("#28304a", "#343e58"), ("#8a9ab8", "#d4def0")),
    "l1": (("#3e3e44", "#4b4b53"), ("#3a3f4c", "#474e5e"), ("#93a3bf", "#dfe7f4")),
    "l2": (("#57534d", "#6e6a63"), ("#55534f", "#6c6a66"), ("#9cabc4", "#e6edf7")),
}


def bygg_l0(sc, säsong):
    coll = bpy.data.collections.new("l0"); sc.collection.children.link(coll)
    topp = periodisk(kontur("l0"))
    sk, lj = FÄRG["l0"][0 if säsong == "midsommar" else 1]
    snö = FÄRG["l0"][2] if säsong == "jul" else None
    mat = toon("Berg l0", sk, lj, snö=snö, snögräns=2.45, kant=1.3)
    bergskam("l0", topp, mat, coll, djup=4.0, kam=1.4, steg=0.3, ojämn=0.12, frö=5)
    return coll, None


def bygg_l1(sc, säsong):
    coll = bpy.data.collections.new("l1"); sc.collection.children.link(coll)
    topp = periodisk(kontur("l1"))
    sk, lj = FÄRG["l1"][0 if säsong == "midsommar" else 1]
    snö = FÄRG["l1"][2] if säsong == "jul" else None
    mat = toon("Berg l1", sk, lj, snö=snö, snögräns=1.95, kant=1.2)
    gmat = toon("Gran l1", "#1f2a26", "#2c3a33", snö=("#8494b0", "#cdd8ea") if snö else None, snögräns=0.0)
    rnd = random.Random(11)
    granar = [(rnd.uniform(0, P), rnd.uniform(0.28, 0.42)) for _ in range(9)]
    bergskam("l1", topp, mat, coll, djup=3.0, kam=1.0, steg=0.2, ojämn=0.04, frö=7, slät=True)
    for dx in (-P, 0, P):
        for k, (gx, gh) in enumerate(granar):
            z = topp(gx) * 0.86
            y = djup_vid(topp, gx, z, 1.0)
            gran(f"gran{k}", gx + dx, y - 0.05, z - 0.05, gh, gmat, coll)
    return coll, lineart(sc, coll, 0.006)


def bygg_l2(sc, säsong):
    coll = bpy.data.collections.new("l2"); sc.collection.children.link(coll)
    text = open(os.path.join(BG, "berget", "l2.svg"), encoding="utf-8").read()
    topp = periodisk(kontur("l2"))
    jul = säsong == "jul"
    sk, lj = FÄRG["l2"][1 if jul else 0]
    snö = FÄRG["l2"][2] if jul else None
    mat = toon("Sluttning", sk, lj, snö=snö, varm=True, snögräns=1.5, kant=0.9)
    stenm = toon("Sten", "#6e6a63", "#8a857c", snö=snö, varm=True, snögräns=0.0, kant=1.1)
    trä = toon("Trä", "#2a1e16", "#3a2a1e")
    tak = toon("Tak", "#3a2e26", "#4a3a30", snö=snö, snögräns=0.0)
    stolpe = toon("Stolpe", "#161a24", "#1e2230")
    tuvm = toon("Tuva", "#3a4630", "#4d5a3a") if not jul else toon("Tuva", "#2c3a3c", "#3c4a4c")
    dörr = platt("Dörr", "#d48a3a", 1.0)
    sken = glöd("Sken", "#d48a3a", 0.8)
    tuvor = [(float(x), float(y)) for x, y in re.findall(r'<path d="M([\d.]+) ([\d.]+) q8 -6 16 0"', text)]
    rnd = random.Random(23)
    stenar = [(rnd.uniform(0, P), rnd.uniform(0.16, 0.26)) for _ in range(7)]
    skensaml = bpy.data.collections.new("sken"); sc.collection.children.link(skensaml)
    bergskam("l2", topp, mat, coll, djup=2.5, kam=0.8, steg=0.15, ojämn=0.05, frö=9, slät=True)
    for dx in (-P, 0, P):
        # gruvans ingång (SVG: x 1160-1260, botten y 352, takfot y 258, nock y 222)
        yb = djup_vid(topp, 12.1, bildz(352), 0.8) - 0.25
        x0, x1, zb, zt = 11.6 + dx, 12.6 + dx, bildz(352), bildz(258)
        låda("stolpeV", x0, x0 + 0.16, zb, zt, yb, yb + 0.3, trä, coll)
        låda("stolpeH", x1 - 0.16, x1, zb, zt, yb, yb + 0.3, trä, coll)
        låda("bjälke", x0 - 0.04, x1 + 0.04, zt - 0.12, zt + 0.02, yb - 0.02, yb + 0.32, trä, coll)
        låda("gång", x0 + 0.16, x1 - 0.16, zb, zt - 0.12, yb + 0.05, yb + 0.6, dörr, coll)
        # taket: ett prisma från takfot till nock
        tv = [(x0 - 0.12, yb - 0.1, zt), (x1 + 0.12, yb - 0.1, zt), (12.1 + dx, yb - 0.1, bildz(222)),
              (x0 - 0.12, yb + 0.5, zt), (x1 + 0.12, yb + 0.5, zt), (12.1 + dx, yb + 0.5, bildz(222))]
        mesh_obj("tak", tv, [(0, 1, 2), (3, 5, 4), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)], tak, coll, sluten=True)
        # skenet från gången: ett orange ljus som når stenarna runt om, och ett mjukt sken
        lys = bpy.data.lights.new("Lykta", "POINT")
        lys.energy = 40
        lys.color = (1.0, 0.55, 0.18)
        lys.shadow_soft_size = 0.3
        lys.use_shadow = False
        lys.use_custom_distance = True  # räckvidden längre än ljuset syns: annars en rak kant
        lys.cutoff_distance = 12.0
        lo = bpy.data.objects.new("Lykta", lys)
        lo.location = (12.1 + dx, yb - 0.5, zb + 0.5)
        coll.objects.link(lo)
        bpy.ops.mesh.primitive_circle_add(vertices=48, radius=1.2, fill_type="NGON",
                                          location=(12.1 + dx, yb + 0.7, bildz(320)), rotation=(math.radians(90), 0, 0))
        g = bpy.context.object
        g.name = "sken"
        g.data.materials.append(sken)
        for c in g.users_collection:
            c.objects.unlink(g)
        skensaml.objects.link(g)
        # stolpen med stenhatten (SVG: x 534-548, y 272-350)
        yp = djup_vid(topp, 5.41, bildz(350), 0.8) - 0.1
        sv = []
        sf = []
        for k in range(6):
            t = k / 5.0
            z = bildz(350) + (bildz(272) - bildz(350)) * t
            böj = math.sin(t * 3.0) * 0.03
            sv += [(5.36 + böj + dx, yp, z), (5.46 + böj + dx, yp, z)]
        for k in range(5):
            a = 2 * k
            sf.append((a, a + 1, a + 3, a + 2))
        mesh_obj("stolpe", sv, sf, stolpe, coll)
        sten("hatt", 5.41 + dx, yp - 0.02, bildz(268), 0.2, stenm, coll, 3)
        for k, (sx, sr) in enumerate(stenar):
            z = topp(sx) * 0.45
            sten(f"sten{k}", sx + dx, djup_vid(topp, sx, z, 0.8) - sr * 0.3, z + sr * 0.35, sr, stenm, coll, 40 + k)
        for k, (tx, ty) in enumerate(tuvor):
            x = (tx + 8) / 100.0
            z = bildz(ty)
            tuva(f"tuva{k}", x + dx, djup_vid(topp, x, z, 0.8) - 0.03, z - 0.02, tuvm, coll)
    return coll, lineart(sc, coll, 0.012)


BYGG = {"l0": bygg_l0, "l1": bygg_l1, "l2": bygg_l2}

for säsong in SÄSONGER:
    ut = os.path.join(BG, "berget" if säsong == "midsommar" else "berget_jul")
    for namn in LAGER:
        sc = ny_scen(säsong, SKALA)
        BYGG[namn](sc, säsong)
        sc.render.filepath = os.path.join(ut, namn + ".webp")
        bpy.ops.render.render(write_still=True)
        print("SKREV", sc.render.filepath, os.path.getsize(sc.render.filepath))
