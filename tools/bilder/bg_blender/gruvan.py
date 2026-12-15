# -*- coding: utf-8 -*-
"""Gruvgången i Berget 5-3 (gruvvagnen) renderad i Blender, bara för webben.

Webben ritar färdbanan bakifrån med rideProj() i platform/web/index.html: en punkt d enheter
framför vagnen och lx enheter åt sidan hamnar på x = CX + lx*k*SIDE, y = HORIZON +
(BOTTOM - HORIZON)*k, med k = F / (F + BACK + d). Det är en hålkamera: brännvidd SIDE*F = 408
bildenheter, kamerans höjd (BOTTOM - HORIZON)*F / (SIDE*F) = 143,5 enheter över rälsen, och en
punkt d framför vagnen ligger F + BACK + d = 390 + d enheter från kameran. Samma kamera här
(en spelenhet är 1 cm) gör att Blenders gång och spelets hinder hamnar på samma ställen.

Kameran åker bara rakt fram, så det som löper längs gången (väggarnas skikt, rälsen, rännan,
linan) ser likadant ut hela vägen och kan vara en stillbild. Ljuset kommer från vagnens lykta och
följer med den. Det som ska glida förbi (stolparna med lyktorna) blir en egen bild som spelet
placerar och skalar som förut; syllarna ritar spelet själv.

Ut, i assets/backgrounds/gruvan{,_jul}/:
    gang.webp    gången: väggar, tak, golv och ränna, 1400x460 enheter (x från CX - 700), 2x
    skenor.webp  de tre spåren, samma bild, genomskinlig utanför rälsen
    stolpe.webp  en stolpe med tak och lykta rakt framifrån, x -260..260 och y -300..10
                 enheter vid k*SIDE = 1, foten mitt på rälsen i (0, 0)

Julnatten får rimfrost på timret och kallare sten.

Körs så här (Blender 5.3, ändrar ingen .blend-fil):

    /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P tools/bilder/bg_blender/gruvan.py -- [midsommar|jul|båda] [--bild gang,skenor,stolpe] [--skala 2]
"""

import math
import os
import random
import sys

import bmesh
import bpy

ROT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
BG = os.path.join(ROT, "assets", "backgrounds")
INK = "#2a2420"

# spelets färdbana (RIDE i index.html)
HORIZON, BOTTOM, F, BACK, SIDE = 226.0, 470.0, 240.0, 150.0, 1.7
FOKUS = SIDE * F                                  # brännvidden i bildenheter
KAMH = (BOTTOM - HORIZON) * F / FOKUS / 100.0     # kamerans höjd i meter (1,435)
BILD_W, BILD_H = 1400.0, 460.0                    # gångens bild i bildenheter
STOLPE = (-260.0, 260.0, -300.0, 10.0)            # stolpbildens x0, x1, y0, y1 i enheter

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
SÄSONGER = ["midsommar", "jul"]
BILDER = ["gang", "skenor", "stolpe"]
SKALA = 2.0
i = 0
while i < len(argv):
    a = argv[i]
    if a in ("midsommar", "jul"):
        SÄSONGER = [a]
    elif a == "båda":
        SÄSONGER = ["midsommar", "jul"]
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
    """#rrggbb (sRGB) till linjär RGBA, som färgrampen vill ha."""
    def f(c):
        c /= 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return (f(int(h[1:3], 16)), f(int(h[3:5], 16)), f(int(h[5:7], 16)), 1.0)


def toon(namn, steg, skikt=0.0, rim=None):
    """Platt tecknat material i flera tonsteg: lyktljuset (dess ljusstyrka) väljer färg ur steg,
    en lista [(gräns, '#rrggbb')] från mörkast. skikt: hur mycket mörkare vartannat
    bergskikt är (band längs gången, efter höjden). rim: '#rrggbb' på ytor som vetter uppåt."""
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
    els[1].position = steg[1][0]
    els[1].color = lin(steg[1][1])
    for pos, hx in steg[2:]:
        e = els.new(pos)
        e.color = lin(hx)
    L(bw.outputs[0], r.inputs[0])
    färg = r.outputs[0]
    geo = N("ShaderNodeNewGeometry")
    if skikt:
        # bergets skikt: band efter höjden, som löper längs hela gången
        sepp = N("ShaderNodeSeparateXYZ")
        L(geo.outputs["Position"], sepp.inputs[0])
        brus = N("ShaderNodeTexNoise")
        brus.noise_dimensions = "1D"
        brus.inputs["Scale"].default_value = 2.2
        brus.inputs["Detail"].default_value = 0.0
        L(sepp.outputs[2], brus.inputs["W"])
        band = N("ShaderNodeMath"); band.operation = "GREATER_THAN"
        L(brus.outputs[0], band.inputs[0]); band.inputs[1].default_value = 0.52
        fakt = N("ShaderNodeMapRange")
        fakt.inputs["To Min"].default_value = 1.0
        fakt.inputs["To Max"].default_value = 1.0 - skikt
        L(band.outputs[0], fakt.inputs[0])
        mul = N("ShaderNodeMix"); mul.data_type = "RGBA"; mul.blend_type = "MULTIPLY"
        mul.inputs[0].default_value = 1.0
        L(färg, mul.inputs[6])
        kom = N("ShaderNodeCombineColor")
        for k in range(3):
            L(fakt.outputs[0], kom.inputs[k])
        L(kom.outputs[0], mul.inputs[7])
        färg = mul.outputs[2]
    if rim:
        sepn = N("ShaderNodeSeparateXYZ")
        L(geo.outputs["Normal"], sepn.inputs[0])
        upp = N("ShaderNodeMath"); upp.operation = "GREATER_THAN"
        L(sepn.outputs[2], upp.inputs[0]); upp.inputs[1].default_value = 0.6
        # bara där lyktan når: i mörkret syns ingen frost
        ljus = N("ShaderNodeMath"); ljus.operation = "GREATER_THAN"
        L(bw.outputs[0], ljus.inputs[0]); ljus.inputs[1].default_value = steg[1][0]
        båda = N("ShaderNodeMath"); båda.operation = "MULTIPLY"
        L(upp.outputs[0], båda.inputs[0]); L(ljus.outputs[0], båda.inputs[1])
        mix = N("ShaderNodeMix"); mix.data_type = "RGBA"
        L(båda.outputs[0], mix.inputs[0]); L(färg, mix.inputs[6])
        mix.inputs[7].default_value = lin(rim)
        färg = mix.outputs[2]
    em = N("ShaderNodeEmission")
    L(färg, em.inputs[0])
    L(em.outputs[0], ut.inputs[0])
    return m


def platt(namn, hexf, styrka=1.0):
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


def låda(namn, x0, x1, y0, y1, z0, z1, mat, coll):
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
         (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    f = [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 6, 7), (0, 3, 2, 1)]
    return mesh_obj(namn, v, f, mat, coll, sluten=True)


def balk(namn, a, b, tj, mat, coll):
    """Ett fyrkantigt timmer från a till b (x, z) i planet y = 0, tj meter tjockt."""
    dx, dz = b[0] - a[0], b[1] - a[1]
    n = math.hypot(dx, dz)
    px, pz = -dz / n * tj / 2, dx / n * tj / 2
    h = tj / 2
    v = []
    for y in (-h, h):
        v += [(a[0] + px, y, a[1] + pz), (b[0] + px, y, b[1] + pz), (b[0] - px, y, b[1] - pz), (a[0] - px, y, a[1] - pz)]
    f = [(0, 1, 2, 3), (4, 7, 6, 5), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)]
    return mesh_obj(namn, v, f, mat, coll, sluten=True)


def längs(namn, profil, y0, y1, mat, coll, sluten_ring=False, slät=False):
    """Profilen [(x, z)] dragen rakt längs gången från y0 till y1 (meter)."""
    n = len(profil)
    v = [(x, y0, z) for x, z in profil] + [(x, y1, z) for x, z in profil]
    m = n if sluten_ring else n - 1
    f = [(k, (k + 1) % n, n + (k + 1) % n, n + k) for k in range(m)]
    return mesh_obj(namn, v, f, mat, coll, slät=slät)


# ---------------------------------------------------------------------------- färger

def färger(jul):
    if not jul:
        return {
            "berg": [(0, "#0c0b0e"), (0.018, "#1c1817"), (0.06, "#2c2522"), (0.2, "#433832"), (0.7, "#5e4c40")],
            "golv": [(0, "#0c0b0e"), (0.018, "#1e1915"), (0.06, "#2e2620"), (0.2, "#463a2e"), (0.7, "#614e3a")],
            "vatten": [(0, "#08090c"), (0.03, "#0f1a1e"), (0.15, "#1c3038"), (0.6, "#3a5a62")],
            "stål": [(0, "#141416"), (0.03, "#3a3836"), (0.15, "#6e6a64"), (0.6, "#b8aa94")],
            "trä": [(0, "#1a120c"), (0.05, "#3a2818"), (0.25, "#5a3e26"), (0.9, "#7e5a36")],
            "lina": [(0, "#0c0b0e"), (0.05, "#3a3020"), (0.3, "#5e4e34")],
            "rim": None,
        }
    return {
        "berg": [(0, "#0b0c10"), (0.018, "#181a20"), (0.06, "#262a32"), (0.2, "#3a3f4a"), (0.7, "#545a66")],
        "golv": [(0, "#0b0c10"), (0.018, "#1a1a1e"), (0.06, "#29292c"), (0.2, "#3f3e40"), (0.7, "#5a5856")],
        "vatten": [(0, "#08090c"), (0.03, "#101a22"), (0.15, "#24384a"), (0.6, "#6a8aa0")],
        "stål": [(0, "#141418"), (0.03, "#3a3a40"), (0.15, "#6e7078"), (0.6, "#c4c6cc")],
        "trä": [(0, "#16110e"), (0.05, "#34261c"), (0.25, "#4f3a2a"), (0.9, "#6e5440")],
        "lina": [(0, "#0b0c10"), (0.05, "#34302a"), (0.3, "#56504a")],
        "rim": "#d4def0",
    }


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
    world = bpy.data.worlds.new("Mörker")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.0
    sc.world = world
    return sc


def spelkamera(sc):
    """Spelets hålkamera (se överst): bilden 1400 enheter bred, horisonten på rad 226 av 460."""
    cam = bpy.data.cameras.new("Kamera")
    cam.sensor_fit = "HORIZONTAL"
    cam.sensor_width = 36.0
    cam.lens = 36.0 * FOKUS / BILD_W
    cam.shift_y = -(BILD_H / 2 - HORIZON) / BILD_W
    cam.clip_start = 0.05
    cam.clip_end = 80
    co = bpy.data.objects.new("Kamera", cam)
    co.location = (0.0, 0.0, KAMH)
    co.rotation_euler = (math.radians(90), 0, 0)
    sc.collection.objects.link(co)
    sc.camera = co


def lykta(sc, jul, styrka=150.0):
    """Vagnens lykta: följer med vagnen, så ljuset på väggarna står still i bilden."""
    lj = bpy.data.lights.new("Lykta", "POINT")
    lj.energy = styrka
    lj.color = (1.0, 0.72, 0.42) if not jul else (1.0, 0.8, 0.6)
    lj.shadow_soft_size = 0.15
    lj.use_shadow = True
    lj.use_custom_distance = True
    lj.cutoff_distance = 60.0
    lo = bpy.data.objects.new("Lykta", lj)
    lo.location = (0.0, 0.6, 1.3)  # vid vagnen, bakom bildens nedre kant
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
    mod.crease_threshold = math.radians(130)
    mod.use_intersection = True
    mod.overscan = 0.2
    mat = mod.target_material or gp.active_material
    if mat and mat.grease_pencil:
        mat.grease_pencil.color = lin(INK)
    return gp


Y0, Y1 = 0.3, 45.0   # gången från strax framför kameran till långt in i mörkret
HALV = 2.3           # golvets halva bredd (stolparna står vid lx = ±230)


def gångprofil():
    """Väggarnas och takets tvärsnitt [(x, z)], från golvet till vänster över taket till golvet
    till höger. Ojämnt men samma hela vägen: det blir skikt längs gången, inte knölar som står
    still när vagnen åker."""
    rnd = random.Random(53)
    pts = []
    n = 26
    for k in range(n + 1):
        t = k / n                      # 0 vänster golv, 1 höger golv
        a = math.pi * (1 - t)          # en välvd båge
        x = math.cos(a) * (HALV + 0.25)
        z = math.sin(a) * 1.0 + 0.0
        # väggarna raka upp till 2,2 m, sedan valvet till 3,1 m
        if t < 0.5:
            u = t / 0.5
        else:
            u = (1 - t) / 0.5
        zz = 2.2 * min(1.0, u * 2.2) + 0.9 * max(0.0, (u - 0.45) / 0.55) ** 0.7
        xx = (HALV + 0.25) * (1 - max(0.0, (u - 0.45) / 0.55) ** 1.6) * (1 if t > 0.5 else -1)
        if 0 < k < n:
            xx += rnd.uniform(-0.12, 0.12) * (1 if t > 0.5 else -1)
            zz += rnd.uniform(-0.06, 0.06)
        pts.append((xx, max(0.0, zz)))
    pts[0] = (-HALV - 0.25, -0.02)
    pts[-1] = (HALV + 0.25, -0.02)
    return pts


def bygg_gang(sc, jul):
    fg = färger(jul)
    coll = bpy.data.collections.new("Gång"); sc.collection.children.link(coll)
    berg = toon("Berg", fg["berg"], skikt=0.18)
    golv = toon("Golv", fg["golv"])
    vatten = toon("Vatten", fg["vatten"])
    lina = toon("Lina", fg["lina"])
    längs("valv", gångprofil(), Y0, Y1, berg, coll, slät=False)
    # golvet: grus, något lägre vid kanterna; rännan till höger
    g = [(-HALV - 0.3, -0.02), (-1.5, 0.0), (1.5, 0.0), (1.75, -0.01)]
    längs("golv", g, Y0, Y1, golv, coll)
    längs("kant", [(1.75, -0.01), (1.78, -0.1), (2.02, -0.1), (2.05, -0.01), (HALV + 0.3, -0.02)], Y0, Y1, golv, coll)
    längs("rännan", [(1.78, -0.07), (2.02, -0.07)], Y0, Y1, vatten, coll)
    # en lina längs vänster vägg, på knappar
    r = 0.018
    ring = [(-HALV + 0.05 + r * math.cos(a), 1.85 + r * math.sin(a)) for a in [k * math.pi / 3 for k in range(6)]]
    längs("lina", ring, Y0, Y1, lina, coll, sluten_ring=True)
    # mörkret längst in: en svart vägg, så att gången slutar i svart och inte i genomskinligt
    mörk = platt("Mörker", "#050507")
    låda("slut", -6, 6, Y1, Y1 + 0.5, -1, 6, mörk, coll)
    lykta(sc, jul)
    lineart(coll, 0.004)


def bygg_skenor(sc, jul):
    fg = färger(jul)
    coll = bpy.data.collections.new("Skenor"); sc.collection.children.link(coll)
    stål = toon("Stål", fg["stål"])
    # rälsprofilen: fot, liv och huvud, 6 cm hög
    prof = [(-0.03, 0.0), (-0.03, 0.012), (-0.008, 0.016), (-0.008, 0.045), (-0.02, 0.05), (-0.02, 0.065),
            (0.02, 0.065), (0.02, 0.05), (0.008, 0.045), (0.008, 0.016), (0.03, 0.012), (0.03, 0.0)]
    for lane in (-1, 0, 1):
        for sida in (-0.22, 0.22):
            x0 = lane * 1.0 + sida
            längs(f"skena{lane}{sida}", [(x0 + x, z) for x, z in prof], Y0, Y1, stål, coll)
    lykta(sc, jul)


def bygg_stolpe(sc, jul):
    """En stolpe rakt framifrån (ortografiskt): två stolpar, ett tak, två snedstöd, lyktan till
    vänster. Ljuset framifrån-nedifrån, från vagnens lykta, och lyktans eget."""
    fg = färger(jul)
    coll = bpy.data.collections.new("Stolpe"); sc.collection.children.link(coll)
    trä = toon("Trä", fg["trä"], rim=fg["rim"])
    mörk = toon("Järn", [(0, "#0c0b0e"), (0.05, "#2a2624"), (0.3, "#4a4440")])
    glas = platt("Glas", "#ffd77a", 1.0)
    tj = 0.17
    balk("vänster", (-HALV, -0.02), (-HALV + 0.06, 2.6), tj, trä, coll)
    balk("höger", (HALV, -0.02), (HALV - 0.06, 2.6), tj, trä, coll)
    balk("tak", (-HALV - 0.2, 2.68), (HALV + 0.2, 2.68), 0.2, trä, coll)
    balk("stödV", (-HALV + 0.06, 2.05), (-HALV + 0.6, 2.62), 0.1, trä, coll)
    balk("stödH", (HALV - 0.06, 2.05), (HALV - 0.6, 2.62), 0.1, trä, coll)
    # lyktan på vänster stolpe (spelet ritar skenet runt den, vid lx -206 och 0,7 av höjden)
    lx, lz = -HALV + 0.24, 1.82
    balk("krok", (-HALV + 0.08, lz + 0.2), (lx, lz + 0.2), 0.03, mörk, coll)
    balk("bygel", (lx, lz + 0.2), (lx, lz + 0.1), 0.02, mörk, coll)
    låda("lock", lx - 0.06, lx + 0.06, -0.06, 0.06, lz + 0.06, lz + 0.1, mörk, coll)
    låda("glas", lx - 0.045, lx + 0.045, -0.045, 0.045, lz - 0.06, lz + 0.06, glas, coll)
    låda("fot", lx - 0.06, lx + 0.06, -0.06, 0.06, lz - 0.1, lz - 0.06, mörk, coll)
    if jul:
        # istappar under taket
        rnd = random.Random(7)
        for k in range(14):
            x = rnd.uniform(-HALV + 0.3, HALV - 0.3)
            l = rnd.uniform(0.06, 0.16)
            mesh_obj(f"istapp{k}", [(x - 0.018, -0.02, 2.58), (x + 0.018, -0.02, 2.58), (x, -0.02, 2.58 - l)],
                     [(0, 1, 2)], platt(f"is{k}", "#cfe0ee", 1.0), coll)
    # kameran rakt framifrån
    x0, x1, y0, y1 = STOLPE
    cam = bpy.data.cameras.new("Kamera")
    cam.type = "ORTHO"
    cam.sensor_fit = "HORIZONTAL"
    cam.ortho_scale = (x1 - x0) / 100.0
    co = bpy.data.objects.new("Kamera", cam)
    co.location = ((x0 + x1) / 200.0, -8.0, -(y0 + y1) / 200.0)
    co.rotation_euler = (math.radians(90), 0, 0)
    sc.collection.objects.link(co)
    sc.camera = co
    # vagnens lykta, några meter framför och lite nedanför, och lyktans eget varma sken
    lj = bpy.data.lights.new("Vagnen", "SUN")
    lj.energy = 2.2
    lj.color = (1.0, 0.72, 0.42) if not jul else (1.0, 0.8, 0.6)
    lj.use_shadow = False
    lo = bpy.data.objects.new("Vagnen", lj)
    lo.rotation_euler = (math.radians(105), 0, math.radians(-12))  # framifrån, lite nedifrån
    sc.collection.objects.link(lo)
    lj2 = bpy.data.lights.new("Lyktan", "POINT")
    lj2.energy = 6
    lj2.color = (1.0, 0.7, 0.3)
    lj2.use_shadow = False
    lo2 = bpy.data.objects.new("Lyktan", lj2)
    lo2.location = (lx, -0.25, lz)
    sc.collection.objects.link(lo2)
    lineart(coll, 0.008)


for säsong in SÄSONGER:
    jul = säsong == "jul"
    ut = os.path.join(BG, "gruvan_jul" if jul else "gruvan")
    os.makedirs(ut, exist_ok=True)
    for namn in BILDER:
        if namn == "stolpe":
            sc = ny_scen((STOLPE[1] - STOLPE[0]), (STOLPE[3] - STOLPE[2]), SKALA * 1.25)
            bygg_stolpe(sc, jul)
        else:
            sc = ny_scen(BILD_W, BILD_H, SKALA)
            spelkamera(sc)
            (bygg_gang if namn == "gang" else bygg_skenor)(sc, jul)
        sc.render.filepath = os.path.join(ut, namn + ".webp")
        bpy.ops.render.render(write_still=True)
        print("SKREV", sc.render.filepath, os.path.getsize(sc.render.filepath))
