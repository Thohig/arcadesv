# -*- coding: utf-8 -*-
"""Färdbanorna bakifrån i Blender, bara för webben: Bäcken (3-2), Båten över tjärnen (3-3) och
Skottkärran (1-2). Gruvvagnen (5-3) har sitt eget skript, gruvan.py, med samma kamera.

Kameran är spelets (rideProj i platform/web/index.html, se gruvan.py): brännvidd 408
bildenheter, 143,5 enheter över marken, horisonten på rad 226. Det som löper längs banan
(vattnet, stränderna, stigen och hjulspåren) ser likadant ut hela vägen och blir en stillbild,
mark.webp, genomskinlig ovanför horisonten där regionens bakgrund syns. Det som ska glida förbi
(vass, stenar, träd, näckrosor, stackar, stolpar) blir en bild var, som spelet placerar och
skalar med k*SIDE. Krusningarna på vattnet ritar spelet själv.

Ut, i assets/backgrounds/fard_<bana>{,_jul}/:
    mark.webp     marken, 1400x460 enheter (x från CX - 700), 2x
    <sak>.webp    en sak snett framifrån, foten (0, 0) i rutan SAKER[sak] (enheter vid k*SIDE = 1)

Banorna: backen (bäcken), tjarnen (båten), karran (skottkärran).

Körs så här (Blender 5.3, ändrar ingen .blend-fil):

    /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P tools/bilder/bg_blender/farder.py -- [backen,tjarnen,karran] [midsommar|jul|båda] [--bild mark,vass,...] [--skala 2]
"""

import math
import os
import random
import sys

import bmesh
import bpy
from mathutils import Vector

ROT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
BG = os.path.join(ROT, "assets", "backgrounds")
INK = "#2a2420"

HORIZON, BOTTOM, F, BACK, SIDE = 226.0, 470.0, 240.0, 150.0, 1.7
FOKUS = SIDE * F
KAMH = (BOTTOM - HORIZON) * F / FOKUS / 100.0
BILD_W, BILD_H = 1400.0, 460.0
LUT = 12.0  # sakerna ses lite uppifrån, som från vagnen

# sakernas rutor: x0, x1, y0, y1 i enheter (y nedåt, foten i 0, 0); samma i index.html (RIDE_SAKER)
SAKER = {
    "vass": (-60, 60, -150, 12),
    "sten": (-80, 80, -80, 16),
    "ormbunke": (-80, 80, -90, 12),
    "al": (-170, 170, -600, 16),
    "nackros": (-120, 120, -40, 24),
    "stack": (-80, 80, -190, 14),
    "stolpe": (-50, 50, -110, 12),
    "tuva": (-45, 45, -50, 10),
    "bjork": (-150, 150, -640, 16),
}
BANOR = {
    "backen": ["mark", "vass", "sten", "ormbunke", "al"],
    "tjarnen": ["mark", "vass", "nackros", "sten", "al"],
    "karran": ["mark", "stack", "stolpe", "tuva", "bjork"],
}

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
VALDA = list(BANOR)
SÄSONGER = ["midsommar", "jul"]
BILDER = None
SKALA = 2.0
i = 0
while i < len(argv):
    a = argv[i]
    if a in ("midsommar", "jul"):
        SÄSONGER = [a]
    elif a == "båda":
        SÄSONGER = ["midsommar", "jul"]
    elif all(b in BANOR for b in a.split(",")):
        VALDA = a.split(",")
    elif a == "--bild":
        i += 1
        BILDER = argv[i].split(",")
    elif a == "--skala":
        i += 1
        SKALA = float(argv[i])
    else:
        sys.exit(f"okänt argument: {a}")
    i += 1

# ---------------------------------------------------------------------------- material


def lin(h):
    def f(c):
        c /= 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return (f(int(h[1:3], 16)), f(int(h[3:5], 16)), f(int(h[5:7], 16)), 1.0)


def toon(namn, steg, rim=None, rand=0.0, randskala=3.0, glitter=None):
    """Platt tecknat: ljusstyrkan väljer färg ur steg [(gräns, '#rrggbb')], mörkast först.
    rim: snö eller frost på ytor som vetter uppåt. rand: band längs banan (brus efter x),
    så mycket mörkare. glitter: (x/y, bredd, '#rrggbb'): månens väg i vattnet, en smal
    kil från kameran mot horisonten (den följer med kameran, som månens spegling gör)."""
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
    bw = N("ShaderNodeRGBToBW")
    L(s2r.outputs["Color"], bw.inputs[0])
    r = N("ShaderNodeValToRGB")
    r.color_ramp.interpolation = "CONSTANT"
    els = r.color_ramp.elements
    els[0].position = 0.0
    els[0].color = lin(steg[0][1])
    if len(steg) > 1:
        els[1].position = steg[1][0]
        els[1].color = lin(steg[1][1])
    else:
        els[1].position = 1.0
        els[1].color = lin(steg[0][1])
    for pos, hx in steg[2:]:
        e = els.new(pos)
        e.color = lin(hx)
    L(bw.outputs[0], r.inputs[0])
    färg = r.outputs[0]
    geo = N("ShaderNodeNewGeometry")
    sepp = N("ShaderNodeSeparateXYZ")
    L(geo.outputs["Position"], sepp.inputs[0])
    if rand:
        brus = N("ShaderNodeTexNoise")
        brus.noise_dimensions = "1D"
        brus.inputs["Scale"].default_value = randskala
        brus.inputs["Detail"].default_value = 1.0
        L(sepp.outputs[0], brus.inputs["W"])
        band = N("ShaderNodeMath"); band.operation = "GREATER_THAN"
        L(brus.outputs[0], band.inputs[0]); band.inputs[1].default_value = 0.55
        fakt = N("ShaderNodeMapRange")
        fakt.inputs["To Min"].default_value = 1.0
        fakt.inputs["To Max"].default_value = 1.0 - rand
        L(band.outputs[0], fakt.inputs[0])
        mul = N("ShaderNodeMix"); mul.data_type = "RGBA"; mul.blend_type = "MULTIPLY"
        mul.inputs[0].default_value = 1.0
        L(färg, mul.inputs[6])
        kom = N("ShaderNodeCombineColor")
        for k in range(3):
            L(fakt.outputs[0], kom.inputs[k])
        L(kom.outputs[0], mul.inputs[7])
        färg = mul.outputs[2]
    if glitter:
        mitt, bredd, hx = glitter
        kvot = N("ShaderNodeMath"); kvot.operation = "DIVIDE"
        L(sepp.outputs[0], kvot.inputs[0]); L(sepp.outputs[1], kvot.inputs[1])
        av = N("ShaderNodeMath"); av.operation = "SUBTRACT"
        L(kvot.outputs[0], av.inputs[0]); av.inputs[1].default_value = mitt
        ab = N("ShaderNodeMath"); ab.operation = "ABSOLUTE"
        L(av.outputs[0], ab.inputs[0])
        # smalare mot horisonten (i bilden), bruten i streck på tvären
        brus = N("ShaderNodeTexNoise")
        brus.noise_dimensions = "1D"
        brus.inputs["Scale"].default_value = 4.0
        brus.inputs["Detail"].default_value = 2.0
        L(sepp.outputs[1], brus.inputs["W"])
        vidd = N("ShaderNodeMapRange")
        vidd.inputs["From Min"].default_value = 0.5
        vidd.inputs["From Max"].default_value = 0.75
        vidd.inputs["To Min"].default_value = 0.0
        vidd.inputs["To Max"].default_value = bredd
        L(brus.outputs[0], vidd.inputs[0])
        inne = N("ShaderNodeMath"); inne.operation = "LESS_THAN"
        L(ab.outputs[0], inne.inputs[0]); L(vidd.outputs[0], inne.inputs[1])
        mix = N("ShaderNodeMix"); mix.data_type = "RGBA"
        L(inne.outputs[0], mix.inputs[0]); L(färg, mix.inputs[6])
        mix.inputs[7].default_value = lin(hx)
        färg = mix.outputs[2]
    if rim:
        sepn = N("ShaderNodeSeparateXYZ")
        L(geo.outputs["Normal"], sepn.inputs[0])
        upp = N("ShaderNodeMath"); upp.operation = "GREATER_THAN"
        L(sepn.outputs[2], upp.inputs[0]); upp.inputs[1].default_value = 0.55
        mix = N("ShaderNodeMix"); mix.data_type = "RGBA"
        L(upp.outputs[0], mix.inputs[0]); L(färg, mix.inputs[6])
        mix.inputs[7].default_value = lin(rim)
        färg = mix.outputs[2]
    em = N("ShaderNodeEmission")
    L(färg, em.inputs[0])
    L(em.outputs[0], ut.inputs[0])
    return m


# ---------------------------------------------------------------------------- geometri

def mesh_obj(namn, verts, faces, mat, coll, sluten=False, slät=False):
    me = bpy.data.meshes.new(namn)
    me.from_pydata(verts, [], faces)
    if sluten:
        bm = bmesh.new()
        bm.from_mesh(me)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.to_mesh(me)
        bm.free()
    me.update()
    if slät:
        for p in me.polygons:
            p.use_smooth = True
    me.materials.append(mat)
    ob = bpy.data.objects.new(namn, me)
    coll.objects.link(ob)
    return ob


def längs(namn, profil, y0, y1, mat, coll):
    """Profilen [(x, z)] rakt längs banan från y0 till y1 (meter)."""
    n = len(profil)
    v = [(x, y0, z) for x, z in profil] + [(x, y1, z) for x, z in profil]
    f = [(k, k + 1, n + k + 1, n + k) for k in range(n - 1)]
    return mesh_obj(namn, v, f, mat, coll)


def flytta(ob, coll):
    for c in ob.users_collection:
        c.objects.unlink(ob)
    coll.objects.link(ob)
    return ob


def kon(namn, x, y, z, r, h, mat, coll, n=7):
    bpy.ops.mesh.primitive_cone_add(vertices=n, radius1=r, radius2=0, depth=h, location=(x, y, z + h / 2))
    ob = bpy.context.object
    ob.name = namn
    ob.data.materials.append(mat)
    return flytta(ob, coll)


def cyl(namn, a, b, r, mat, coll, n=6):
    a, b = Vector(a), Vector(b)
    d = b - a
    bpy.ops.mesh.primitive_cylinder_add(vertices=n, radius=r, depth=d.length, location=(a + b) / 2)
    ob = bpy.context.object
    ob.name = namn
    ob.rotation_mode = "QUATERNION"
    ob.rotation_quaternion = d.to_track_quat("Z", "Y")
    ob.data.materials.append(mat)
    return flytta(ob, coll)


def klot(namn, x, y, z, r, mat, coll, frö, sx=1.0, sy=1.0, sz=1.0, sub=1, slät=False):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=sub, radius=r, location=(x, y, z))
    ob = bpy.context.object
    ob.name = namn
    rnd = random.Random(frö)
    for v in ob.data.vertices:
        v.co.x *= sx * rnd.uniform(0.85, 1.15)
        v.co.y *= sy * rnd.uniform(0.85, 1.15)
        v.co.z *= sz * rnd.uniform(0.85, 1.15)
    if slät:
        for p in ob.data.polygons:
            p.use_smooth = True
    ob.data.materials.append(mat)
    return flytta(ob, coll)


def blad(namn, x, y, z, h, lut, bredd, mat, coll, sida=0.0):
    """Ett smalt blad (vass, gräs) som en böjd remsa."""
    v, f = [], []
    n = 4
    for k in range(n + 1):
        t = k / n
        w = bredd * (1 - t * 0.9)
        dx = lut * t * t
        dy = sida * t * t
        v += [(x + dx - w / 2, y + dy, z + h * t), (x + dx + w / 2, y + dy, z + h * t)]
    for k in range(n):
        a = 2 * k
        f.append((a, a + 1, a + 3, a + 2))
    return mesh_obj(namn, v, f, mat, coll)


# ---------------------------------------------------------------------------- scenen

def ny_scen(w, h, skala):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_EEVEE"
    sc.render.resolution_x = int(round(w * skala))
    sc.render.resolution_y = int(round(h * skala))
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = True
    sc.render.filter_size = 1.0
    sc.view_settings.view_transform = "Standard"
    sc.view_settings.look = "None"
    sc.eevee.taa_render_samples = 16
    sc.render.image_settings.file_format = "WEBP"
    sc.render.image_settings.color_mode = "RGBA"
    sc.render.image_settings.quality = 88
    world = bpy.data.worlds.new("Natt")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.0
    sc.world = world
    return sc


def spelkamera(sc):
    cam = bpy.data.cameras.new("Kamera")
    cam.sensor_fit = "HORIZONTAL"
    cam.sensor_width = 36.0
    cam.lens = 36.0 * FOKUS / BILD_W
    cam.shift_y = -(BILD_H / 2 - HORIZON) / BILD_W
    cam.clip_start = 0.05
    cam.clip_end = 6000
    co = bpy.data.objects.new("Kamera", cam)
    co.location = (0.0, 0.0, KAMH)
    co.rotation_euler = (math.radians(90), 0, 0)
    sc.collection.objects.link(co)
    sc.camera = co


def sakkamera(sc, ruta):
    """Ortografiskt, LUT grader uppifrån; foten (0, 0, 0) hamnar i rutans (0, 0)."""
    x0, x1, y0, y1 = ruta
    cam = bpy.data.cameras.new("Kamera")
    cam.type = "ORTHO"
    cam.sensor_fit = "HORIZONTAL"
    cam.ortho_scale = (x1 - x0) / 100.0
    cam.clip_start = 0.05
    cam.clip_end = 60
    co = bpy.data.objects.new("Kamera", cam)
    co.rotation_euler = (math.radians(90 - LUT), 0, 0)
    sc.collection.objects.link(co)
    bpy.context.view_layer.update()
    m = co.rotation_euler.to_matrix()
    höger, upp, fram = m @ Vector((1, 0, 0)), m @ Vector((0, 1, 0)), m @ Vector((0, 0, -1))
    ux, uy = -(x0 + x1) / 200.0, (y0 + y1) / 200.0
    co.location = -ux * höger - uy * upp - 20.0 * fram
    sc.camera = co


def ljus(sc, riktning, energi, färg):
    """Ett solljus (månen eller kvällssolen) som lyser i riktningen (x, y, z)."""
    lj = bpy.data.lights.new("Ljus", "SUN")
    lj.energy = energi
    lj.color = färg
    lj.angle = math.radians(2)
    lo = bpy.data.objects.new("Ljus", lj)
    lo.rotation_mode = "QUATERNION"
    lo.rotation_quaternion = Vector(riktning).normalized().to_track_quat("-Z", "Y")
    sc.collection.objects.link(lo)


def lineart(coll, radie):
    bpy.ops.object.grease_pencil_add(type="LINEART_SCENE")
    gp = bpy.context.object
    gp.name = "Bläck"
    mod = gp.modifiers[0]
    mod.source_type = "COLLECTION"
    mod.source_collection = coll
    mod.radius = radie
    mod.use_crease = True
    mod.crease_threshold = math.radians(120)
    mod.use_intersection = True
    mod.overscan = 0.2
    mat = mod.target_material or gp.active_material
    if mat and mat.grease_pencil:
        mat.grease_pencil.color = lin(INK)
    return gp


# ---------------------------------------------------------------------------- färger

def färger(bana, jul):
    """Tonsteg per material. Ljuset på plan mark ger ungefär 0,6; sluttningar mot ljuset mer."""
    if bana in ("backen", "tjarnen"):
        if not jul:
            return {
                "gräs": [(0, "#14241c"), (0.3, "#1f3427"), (0.55, "#2a4432"), (0.85, "#36543c")],
                "strand": [(0, "#141814"), (0.3, "#1e231c"), (0.55, "#2a3024"), (0.85, "#3a3e2c")],
                "vatten": [(0, "#102638"), (0.5, "#173248")],
                "glitter": "#3c6480",
                "vass": [(0, "#20361f"), (0.3, "#335430"), (0.7, "#4f7d4a")],
                "vippa": [(0, "#2e2218"), (0.4, "#5a4430")],
                "sten": [(0, "#3a3e44"), (0.3, "#5a6068"), (0.7, "#7d838c")],
                "mossa": [(0, "#2c4426"), (0.4, "#4a6e3a")],
                "lövverk": [(0, "#142618"), (0.3, "#1f3a24"), (0.7, "#2f5232")],
                "stam": [(0, "#2a2420"), (0.3, "#3e342c"), (0.7, "#54483c")],
                "blad": [(0, "#1e3a26"), (0.3, "#2f5a36"), (0.7, "#447a48")],
                "blomma": [(0, "#c8c0a8"), (0.3, "#f4efe2")],
                "rim": None,
            }
        return {
            "gräs": [(0, "#6a7a96"), (0.3, "#8c9cb8"), (0.55, "#b4c2da"), (0.85, "#d4def0")],
            "strand": [(0, "#4a5468"), (0.3, "#5e6a80"), (0.55, "#7a8aa2"), (0.85, "#98a8c0")],
            "vatten": [(0, "#0e1c2a"), (0.5, "#14283a")],
            "glitter": "#4a6a88",
            "vass": [(0, "#4a4636"), (0.3, "#6a6248"), (0.7, "#8a7e5c")],
            "vippa": [(0, "#3a3028"), (0.4, "#5e5040")],
            "sten": [(0, "#3e4450"), (0.3, "#5a6270"), (0.7, "#7a8290")],
            "mossa": [(0, "#8494b0"), (0.4, "#cdd8ea")],
            "lövverk": [(0, "#26302e"), (0.3, "#34403c"), (0.7, "#46524e")],
            "stam": [(0, "#2a2826"), (0.3, "#3c3834"), (0.7, "#524c46")],
            "blad": [(0, "#24302e"), (0.3, "#34403e"), (0.7, "#485654")],
            "blomma": [(0, "#c8c0a8"), (0.3, "#f4efe2")],
            "rim": "#dfe7f4",
        }
    if not jul:
        return {
            "gräs": [(0, "#3a5e36"), (0.3, "#467040"), (0.55, "#4f7d4a"), (0.85, "#5e8c54")],
            "stig": [(0, "#7a6648"), (0.3, "#8c7654"), (0.55, "#a08a62"), (0.85, "#b09a70")],
            "spår": [(0, "#6a5a40"), (0.55, "#84704e")],
            "mitt": [(0, "#4a6a3a"), (0.55, "#5f8048")],
            "hö": [(0, "#8a7036"), (0.3, "#b0904a"), (0.7, "#c8a85a")],
            "stör": [(0, "#4a3420"), (0.3, "#6a4a2e"), (0.7, "#8a6a44")],
            "tuva": [(0, "#2f5228"), (0.3, "#3f6a35"), (0.7, "#5a8a46")],
            "lövverk": [(0, "#3a5a2e"), (0.3, "#4f7a3c"), (0.7, "#6e9a4e")],
            "näver": [(0, "#a8a296"), (0.3, "#d8d4c8"), (0.7, "#f4f0e6")],
            "fläck": [(0, "#2a2420")],
            "rim": None,
        }
    return {
        "gräs": [(0, "#8c9cb8"), (0.3, "#a8b6ce"), (0.55, "#c4d0e4"), (0.85, "#dce4f2")],
        "stig": [(0, "#8890a0"), (0.3, "#9aa2b2"), (0.55, "#b0b8c8"), (0.85, "#c2cad8")],
        "spår": [(0, "#7a8292"), (0.55, "#949cac")],
        "mitt": [(0, "#a8b6ce"), (0.55, "#c4d0e4")],
        "hö": [(0, "#7a6a46"), (0.3, "#94805a"), (0.7, "#ac9670")],
        "stör": [(0, "#3e3028"), (0.3, "#5a4636"), (0.7, "#76604c")],
        "tuva": [(0, "#5a6450"), (0.3, "#747c66"), (0.7, "#8e967e")],
        "lövverk": [(0, "#3a3e3c"), (0.3, "#4c524e")],
        "näver": [(0, "#a8a296"), (0.3, "#d8d4c8"), (0.7, "#f4f0e6")],
        "fläck": [(0, "#2a2420")],
        "rim": "#e6edf7",
    }


def belysning(sc, bana, jul, sak=False):
    """Månen framifrån till höger över vattnet; kvällssolen bakom till vänster över ängen.
    Sakerna ses framifrån och får ljuset lite framifrån, så att de inte blir siluetter."""
    if bana in ("backen", "tjarnen"):
        färg = (0.86, 0.92, 1.0) if not jul else (0.84, 0.9, 1.0)
        rikt = (-0.45, 0.6 if sak else -0.5, -0.6)
        ljus(sc, rikt, 2.6, färg)
    else:
        färg = (1.0, 0.9, 0.78) if not jul else (0.92, 0.94, 1.0)
        rikt = (0.5, 0.7, -0.55)
        ljus(sc, rikt, 2.4, färg)


Y0, Y1 = 0.3, 4000.0  # marken ända ut till horisonten


def mark_backen(sc, jul):
    fg = färger("backen", jul)
    coll = bpy.data.collections.new("Mark"); sc.collection.children.link(coll)
    gräs = toon("Gräs", fg["gräs"], rand=0.12, randskala=0.6)
    strand = toon("Strand", fg["strand"])
    vatten = toon("Vatten", fg["vatten"], rand=0.1, randskala=1.4, glitter=(0.3, 0.022, fg["glitter"]))
    B = 2.05  # vattnets halva bredd (RIDE.BANK)
    # vattnet en bit under strandkanten, stränderna sluttar ner till det
    längs("vatten", [(-B - 0.1, -0.12), (B + 0.1, -0.12)], Y0, Y1, vatten, coll)
    for s in (-1, 1):
        p = [(s * (B - 0.08), -0.14), (s * (B + 0.02), -0.02), (s * (B + 0.16), 0.05), (s * (B + 0.3), 0.08)]
        längs(f"strand{s}", p if s > 0 else p[::-1], Y0, Y1, strand, coll)
        g = [(s * (B + 0.3), 0.08), (s * (B + 1.2), 0.1), (s * (B + 3.0), 0.16), (s * 40.0, 0.25), (s * 3000.0, 0.25)]
        längs(f"gräs{s}", g if s > 0 else g[::-1], Y0, Y1, gräs, coll)
    belysning(sc, "backen", jul)
    lineart(coll, 0.004)


def mark_tjarnen(sc, jul):
    fg = färger("tjarnen", jul)
    coll = bpy.data.collections.new("Mark"); sc.collection.children.link(coll)
    gräs = toon("Gräs", fg["gräs"], rand=0.12, randskala=0.4)
    strand = toon("Strand", fg["strand"])
    vatten = toon("Vatten", fg["vatten"], rand=0.08, randskala=0.5, glitter=(0.36, 0.03, fg["glitter"]))
    B = 5.2  # en vid tjärn: stränderna långt ut på sidorna
    längs("vatten", [(-B - 0.2, -0.12), (B + 0.2, -0.12)], Y0, Y1, vatten, coll)
    for s in (-1, 1):
        p = [(s * (B - 0.1), -0.14), (s * B, -0.02), (s * (B + 0.25), 0.06), (s * (B + 0.5), 0.1)]
        längs(f"strand{s}", p if s > 0 else p[::-1], Y0, Y1, strand, coll)
        g = [(s * (B + 0.5), 0.1), (s * (B + 3.0), 0.2), (s * 60.0, 0.3), (s * 3000.0, 0.3)]
        längs(f"gräs{s}", g if s > 0 else g[::-1], Y0, Y1, gräs, coll)
    belysning(sc, "tjarnen", jul)
    lineart(coll, 0.004)


def mark_karran(sc, jul):
    fg = färger("karran", jul)
    coll = bpy.data.collections.new("Mark"); sc.collection.children.link(coll)
    gräs = toon("Gräs", fg["gräs"], rand=0.08, randskala=0.5)
    stig = toon("Stig", fg["stig"][1:3])
    spår = toon("Spår", fg["spår"][1:])
    mitt = toon("Mitt", fg["mitt"][1:])
    W = 1.9  # stigens halva bredd (190 i barrowHill)
    # stigen: två hjulspår, en grässträng i mitten, kanterna lite upphöjda
    längs("stig", [(-W, 0.0), (-1.32, 0.0)], Y0, Y1, stig, coll)
    längs("spårV", [(-1.32, 0.0), (-1.27, -0.02), (-0.93, -0.02), (-0.88, 0.0)], Y0, Y1, spår, coll)
    längs("stigM1", [(-0.88, 0.0), (-0.3, 0.0)], Y0, Y1, stig, coll)
    längs("mitt", [(-0.3, 0.0), (-0.22, 0.01), (0.22, 0.01), (0.3, 0.0)], Y0, Y1, mitt, coll)
    längs("stigM2", [(0.3, 0.0), (0.88, 0.0)], Y0, Y1, stig, coll)
    längs("spårH", [(0.88, 0.0), (0.93, -0.02), (1.27, -0.02), (1.32, 0.0)], Y0, Y1, spår, coll)
    längs("stigH", [(1.32, 0.0), (W, 0.0)], Y0, Y1, stig, coll)
    for s in (-1, 1):
        g = [(s * W, 0.0), (s * (W + 0.15), 0.05), (s * (W + 2.0), 0.1), (s * 60.0, 0.3), (s * 3000.0, 0.3)]
        längs(f"gräs{s}", g if s > 0 else g[::-1], Y0, Y1, gräs, coll)
    belysning(sc, "karran", jul)
    lineart(coll, 0.004)


# ---------------------------------------------------------------------------- sakerna

def sak_vass(coll, fg, rnd):
    vass = toon("Vass", fg["vass"], rim=fg["rim"])
    vippa = toon("Vippa", fg["vippa"], rim=fg["rim"])
    for k in range(9):
        x = rnd.uniform(-0.3, 0.3)
        h = rnd.uniform(0.8, 1.35)
        blad(f"strå{k}", x, rnd.uniform(-0.1, 0.1), 0, h, rnd.uniform(-0.15, 0.15), 0.035, vass, coll, sida=rnd.uniform(-0.05, 0.05))
        if k % 3 == 0:
            klot(f"kolv{k}", x + 0.0, 0, h * 0.82, 0.03, vippa, coll, k, sz=3.0)


def sak_sten(coll, fg, rnd):
    sten = toon("Sten", fg["sten"], rim=fg["rim"])
    mossa = toon("Mossa", fg["mossa"], rim=fg["rim"])
    klot("sten", 0, 0, 0.12, 0.42, sten, coll, 3, sx=1.2, sy=0.9, sz=0.55)
    klot("liten", 0.46, -0.1, 0.05, 0.16, sten, coll, 4, sz=0.7)
    klot("mossa", -0.1, -0.02, 0.32, 0.2, mossa, coll, 5, sx=1.4, sz=0.35)


def sak_ormbunke(coll, fg, rnd):
    bl = toon("Ormbunke", fg["blad"], rim=fg["rim"])
    for k in range(7):
        a = -1.1 + k * 0.37
        l = rnd.uniform(0.55, 0.8)
        blad(f"blad{k}", 0, 0, 0, l * math.cos(a * 0.6) + 0.1, l * math.sin(a), 0.12, bl, coll, sida=-0.1)


def sak_al(coll, fg, rnd):
    stam = toon("Stam", fg["stam"], rim=fg["rim"])
    löv = toon("Lövverk", fg["lövverk"], rim=fg["rim"])
    cyl("stam", (0, 0, 0), (0.05, 0, 3.6), 0.13, stam, coll)
    cyl("gren1", (0.02, 0, 2.2), (-0.7, 0, 3.0), 0.05, stam, coll)
    cyl("gren2", (0.04, 0, 2.7), (0.8, 0, 3.4), 0.05, stam, coll)
    for k, (x, z, r) in enumerate([(0, 4.4, 1.0), (-0.8, 3.6, 0.75), (0.85, 3.8, 0.8), (-0.3, 5.1, 0.7), (0.4, 5.0, 0.65)]):
        klot(f"krona{k}", x, -0.1, z, r, löv, coll, 10 + k, sy=0.7, sub=2, slät=True)


def sak_nackros(coll, fg, rnd):
    bl = toon("Näckrosblad", fg["blad"], rim=fg["rim"])
    bl2 = toon("Blomma", fg["blomma"])
    for k, (x, y, r) in enumerate([(-0.5, 0.1, 0.28), (0.1, -0.1, 0.34), (0.6, 0.2, 0.24), (-0.1, 0.45, 0.2)]):
        bpy.ops.mesh.primitive_circle_add(vertices=20, radius=r, fill_type="NGON", location=(x, y, 0.0))
        ob = bpy.context.object
        ob.name = f"blad{k}"
        # en kil ur bladet
        bm = bmesh.new(); bm.from_mesh(ob.data)
        v0 = bm.verts[:][k * 3 % 20]
        v0.co *= 0.15
        bm.to_mesh(ob.data); bm.free()
        ob.data.materials.append(bl)
        flytta(ob, coll)
    if fg["rim"] is None:
        for k in range(6):
            a = k * math.pi / 3
            blad(f"kronblad{k}", 0.1 + 0.06 * math.cos(a), -0.1 + 0.06 * math.sin(a), 0.0, 0.12, 0.08 * math.cos(a), 0.07, bl2, coll, sida=0.08 * math.sin(a))


def sak_stack(coll, fg, rnd):
    hö = toon("Hö", fg["hö"], rim=fg["rim"])
    stör = toon("Stör", fg["stör"], rim=fg["rim"])
    kon("stack", 0, 0, 0, 0.62, 1.55, hö, coll, n=9)
    cyl("stör", (0, 0, 1.3), (0.02, 0, 1.82), 0.035, stör, coll)
    # några strån som sticker ut
    for k in range(10):
        a = rnd.uniform(0, math.pi)
        z = rnd.uniform(0.1, 1.2)
        r = 0.62 * (1 - z / 1.55)
        blad(f"strå{k}", r * math.cos(a), -r * math.sin(a), z, 0.12, rnd.uniform(-0.1, 0.1), 0.02, hö, coll)


def sak_stolpe(coll, fg, rnd):
    stör = toon("Stolpe", fg["stör"], rim=fg["rim"])
    tuva = toon("Tuva", fg["tuva"], rim=fg["rim"])
    cyl("stolpe", (0, 0, 0), (0.01, 0, 0.95), 0.06, stör, coll)
    kon("topp", 0.01, 0, 0.95, 0.06, 0.06, stör, coll, n=6)
    for k in range(8):
        blad(f"strå{k}", rnd.uniform(-0.3, 0.3), rnd.uniform(-0.15, 0.05), 0, rnd.uniform(0.18, 0.32), rnd.uniform(-0.12, 0.12), 0.03, tuva, coll)


def sak_tuva(coll, fg, rnd):
    tuva = toon("Tuva", fg["tuva"], rim=fg["rim"])
    for k in range(9):
        blad(f"strå{k}", rnd.uniform(-0.2, 0.2), rnd.uniform(-0.1, 0.1), 0, rnd.uniform(0.2, 0.38), rnd.uniform(-0.14, 0.14), 0.03, tuva, coll)


def sak_bjork(coll, fg, rnd):
    näver = toon("Näver", fg["näver"], rim=fg["rim"])
    fläck = toon("Fläck", fg["fläck"])
    löv = toon("Lövverk", fg["lövverk"], rim=fg["rim"])
    cyl("stam", (0, 0, 0), (0.06, 0, 5.2), 0.1, näver, coll)
    for k in range(9):
        z = rnd.uniform(0.3, 4.6)
        bpy.ops.mesh.primitive_plane_add(size=1, location=(rnd.uniform(-0.04, 0.04), -0.105, z), rotation=(math.radians(90), 0, 0))
        ob = bpy.context.object
        ob.scale = (rnd.uniform(0.06, 0.12), 0.025, 1)
        ob.data.materials.append(fläck)
        flytta(ob, coll)
    if fg["rim"] is None:
        for k, (x, z, r) in enumerate([(0, 5.2, 0.85), (-0.6, 4.5, 0.6), (0.6, 4.7, 0.65), (0.1, 5.9, 0.55), (-0.3, 3.9, 0.45)]):
            klot(f"krona{k}", x, -0.1, z, r, löv, coll, 20 + k, sy=0.7, sub=2, slät=True)
    else:
        # vinterbjörken: kala grenar
        for k in range(8):
            z = 2.6 + k * 0.35
            s = 1 if k % 2 else -1
            cyl(f"gren{k}", (0.03, 0, z), (s * rnd.uniform(0.5, 0.9), 0, z + rnd.uniform(0.4, 0.8)), 0.025, näver, coll, n=4)


SAK_BYGG = {"vass": sak_vass, "sten": sak_sten, "ormbunke": sak_ormbunke, "al": sak_al, "nackros": sak_nackros,
            "stack": sak_stack, "stolpe": sak_stolpe, "tuva": sak_tuva, "bjork": sak_bjork}
MARK_BYGG = {"backen": mark_backen, "tjarnen": mark_tjarnen, "karran": mark_karran}

for bana in VALDA:
    for säsong in SÄSONGER:
        jul = säsong == "jul"
        ut = os.path.join(BG, f"fard_{bana}" + ("_jul" if jul else ""))
        os.makedirs(ut, exist_ok=True)
        for namn in BANOR[bana]:
            if BILDER and namn not in BILDER:
                continue
            if namn == "mark":
                sc = ny_scen(BILD_W, BILD_H, SKALA)
                spelkamera(sc)
                MARK_BYGG[bana](sc, jul)
            else:
                ruta = SAKER[namn]
                sc = ny_scen(ruta[1] - ruta[0], ruta[3] - ruta[2], SKALA * 1.25)
                coll = bpy.data.collections.new("Sak"); sc.collection.children.link(coll)
                SAK_BYGG[namn](coll, färger(bana, jul), random.Random(len(namn) * 7))
                sakkamera(sc, ruta)
                belysning(sc, bana, jul, sak=True)
                lineart(coll, 0.003 if namn in ("vass", "tuva", "stolpe", "ormbunke") else 0.006)
            sc.render.filepath = os.path.join(ut, namn + ".webp")
            bpy.ops.render.render(write_still=True)
            print("SKREV", sc.render.filepath, os.path.getsize(sc.render.filepath))
