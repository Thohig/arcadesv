# -*- coding: utf-8 -*-
"""Bygger och renderar Blender-scenerna till trailern "Papperteatern" (docs/planer/PLAN_TRAILER3.md).

    Blender -b -P tools/trailer/blender/papperteater.py -- <scen> <utmapp> <dockor> <fonder> [--snabb]

<dockor>: spelets figurer som PNG (tools/trailer/dockor.mjs): lasse.png, majken.png, stina.png, moss.png.
<fonder>: bilder ur trailerns spelklipp (make_papperteatern.sh tar ut dem): ridan.png är den platta
bilden som akt 2 börjar med, dockorna.png och mosslurven.png står som fond bakom dockorna.
Bilderna skrivs som <utmapp>/0001.png … i 25 bilder/s, 1920×1080. Inget sparas i någon .blend.

Scener:
  p1_teatern     4 s  leksaksteatern i ett mörkt rum, snö utanför fönstret; lyktan tänds
  p2_ridan       3 s  ridån går upp, och kameran åker in tills fonden fyller bilden (= spelets bild)
  p3_dockorna    4 s  Lasse, Majken och Stina som pappersdockor på pinnar
  p4_mosslurven  3 s  Mosslurven förs över scenen med speldosan, och en kuliss skjuts in
  p5_samtal      (klipp3.txt)  ridån går upp, Lasse, Majken och Stina kommer in och berättar om
                 den nya grafiken i pratbubblor, Mosslurven kommer förbi, och ridån går ner. Längden
                 och vem som pratar när läses ur tools/trailer/klipp3.txt (raderna "bubbla").
                 Dockornas huvuden skrivs per bild till <utmapp>/ankare.json, så att compose.swift
                 kan sätta pratbubblorna över dem.
  p6_attacker    8 s  ridån är uppe; Lasse svingar stålnyckeln (en gyllene båge), Majken blåser
                 maskrosfrön och Stina ringer i bjällran (ringar som vidgas), en i taget, och kameran
                 glider från den ena till den andra (2026-12-17)
  p7_jakten      7 s  Mosslurven springer över scenen med speldosan och de tre efter honom; kameran
                 följer med från sidan, drar sig sedan tillbaka och ridån går ner (för titeln)
  s1_julafton … s5_fest  sagan i fem scener, med spelets egna bakgrunder som kulisser i fem lager
                 (assets/backgrounds/<region>_jul/l0–l4.webp och sky.svg): julafton, när Mosslurven
                 smyger iväg med speldosan; spåret av mossa; resan genom de sex regionerna, där
                 kulisserna sjunker och stiger vid varje byte och ett ljud (en not) kommer tillbaka;
                 Kullen i gryningen, där han sätter sig; och festen, då ridån går ner (2026-12-17)
Alla scener med dockor skriver dockornas huvuden till <utmapp>/ankare.json.
"""

import math
import os
import random
import sys

import bpy
from mathutils import Vector

SCENER = {"p1_teatern": 100, "p2_ridan": 75, "p3_dockorna": 100, "p4_mosslurven": 75, "p5_samtal": 0,
          "p6_attacker": 200, "p7_jakten": 175,
          "s1_julafton": 225, "s2_sparet": 200, "s3_resan": 900, "s4_kullen": 300, "s5_fest": 250}
SAGA = ("s1_julafton", "s2_sparet", "s3_resan", "s4_kullen", "s5_fest")
KLIPP = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "klipp3.txt")


def läs_klipp():
    """p5_samtal: scenens start och längd i trailern, och pratbubblorna (från, till, docka) i scenens sekunder."""
    t, start, längd, bubblor = 0.0, None, None, []
    for rad in open(KLIPP, encoding="utf-8"):
        o = rad.split()
        if not o or o[0].startswith("#"):
            continue
        if o[0] in ("blender", "spel", "spel3d", "djup", "svep", "delad"):
            if o[0] == "blender" and o[1] == "p5_samtal":
                start, längd = t, float(o[2])
            t += float(o[2])
        elif o[0] == "svart":
            t += float(o[1])
        elif o[0] == "bubbla":
            bubblor.append((float(o[1]), float(o[2]), o[3]))
    if start is None:
        sys.exit("p5_samtal finns inte i " + KLIPP)
    return längd, [(a - start, b - start, d) for a, b, d in bubblor]


argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
SNABB = "--snabb" in argv
argv = [a for a in argv if a != "--snabb"]
# --bilder a-b: bara de bilderna (de andra i mappen står kvar), för att rätta en del av en lång scen
DEL = None
if "--bilder" in argv:
    i = argv.index("--bilder")
    DEL = tuple(int(x) for x in argv[i + 1].split("-"))
    del argv[i:i + 2]
if len(argv) != 4 or argv[0] not in SCENER:
    print("Användning: ... -P papperteater.py -- <scen> <utmapp> <dockor> <fonder> [--snabb]")
    print("Scener:", ", ".join(SCENER))
    sys.exit(2)
SCEN, UT, DOCKOR, FONDER = argv[0], os.path.abspath(argv[1]), os.path.abspath(argv[2]), os.path.abspath(argv[3])
BILDER = SCENER[SCEN]
BUBBLOR = []
if SCEN == "p5_samtal":
    längd, BUBBLOR = läs_klipp()
    BILDER = int(round(längd * 25))
random.seed(7)

# Teaterns mått (meter): scenöppningen är 16:9, 1,6 × 0,9, med underkanten vid z = 0.
OW, OH = 1.6, 0.9
FOND_Y = 0.62  # fonden, längst bak på scenen
LINS = 50.0  # mm, sensorn 36 mm bred
FYLL_AVST = (OW / 2) / math.tan(math.atan(18 / LINS))  # där fonden precis fyller bilden


def klamra(x, a=0.0, b=1.0):
    return max(a, min(b, x))


def mjuk(t):
    t = klamra(t)
    return t * t * (3 - 2 * t)


def spann(f, a, b):
    return klamra((f - a) / (b - a)) if b != a else (1.0 if f >= b else 0.0)


# ---------------------------------------------------------------------------
# Scenen och materialen
# ---------------------------------------------------------------------------

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.engine = "BLENDER_EEVEE"
sc.render.resolution_x, sc.render.resolution_y = 1920, 1080
sc.render.resolution_percentage = 50 if SNABB else 100
sc.render.fps = 25
sc.frame_start, sc.frame_end = 1, BILDER
sc.render.image_settings.file_format = "PNG"
sc.render.image_settings.color_mode = "RGB"
sc.view_settings.view_transform = "Standard"  # fonden ska ha spelets egna färger
sc.eevee.taa_render_samples = 8 if SNABB else 48
try:
    sc.eevee.use_shadows = True
    sc.eevee.use_raytracing = not SNABB
except AttributeError:
    pass
world = bpy.data.worlds.new("Rummet")
sc.world = world
world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.006, 0.007, 0.012, 1)
world.node_tree.nodes["Background"].inputs[1].default_value = 1.0


def material(namn, färg, rough=0.6, emission=None, styrka=0.0, metall=0.0):
    m = bpy.data.materials.new(namn)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*färg, 1)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metall
    if emission:
        b.inputs["Emission Color"].default_value = (*emission, 1)
        b.inputs["Emission Strength"].default_value = styrka
    return m


def bildmaterial(namn, fil, lyser=False, alfa=False):
    """En bild som material: lyser=True ger bildens egna färger oavsett ljuset (fonden)."""
    m = bpy.data.materials.new(namn)
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    ut = nt.nodes.new("ShaderNodeOutputMaterial")
    tex = nt.nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(fil)
    tex.interpolation = "Cubic"
    if lyser:
        em = nt.nodes.new("ShaderNodeEmission")
        nt.links.new(tex.outputs["Color"], em.inputs["Color"])
        nt.links.new(em.outputs[0], ut.inputs["Surface"])
    else:
        b = nt.nodes.new("ShaderNodeBsdfPrincipled")
        b.inputs["Roughness"].default_value = 0.85
        nt.links.new(tex.outputs["Color"], b.inputs["Base Color"])
        if alfa:
            nt.links.new(tex.outputs["Alpha"], b.inputs["Alpha"])
        nt.links.new(b.outputs[0], ut.inputs["Surface"])
    return m, tex.image


def kub(namn, mitt, mått, mat, parent=None):
    bpy.ops.mesh.primitive_cube_add(size=1, location=mitt)
    o = bpy.context.object
    o.name = namn
    o.scale = mått
    bpy.ops.object.transform_apply(scale=True)
    o.data.materials.append(mat)
    if parent:
        o.parent = parent
    return o


def platta(namn, mitt, b, h, mat, rot=(math.pi / 2, 0, 0)):
    """En platta b × h som står upprätt och vänder sig mot kameran (−y)."""
    bpy.ops.mesh.primitive_plane_add(size=1, location=mitt, rotation=rot)
    o = bpy.context.object
    o.name = namn
    o.scale = (b, h, 1)
    bpy.ops.object.transform_apply(scale=True)
    o.data.materials.append(mat)
    return o


def form(namn, punkter, mitt, mat, tjocklek=0.004):
    """En platt utklippt form (papper eller kartong) av punkter (x, z), med tjocklek."""
    me = bpy.data.meshes.new(namn)
    me.from_pydata([(x, 0, z) for x, z in punkter], [], [list(range(len(punkter)))])
    o = bpy.data.objects.new(namn, me)
    bpy.context.collection.objects.link(o)
    o.location = mitt
    o.data.materials.append(mat)
    s = o.modifiers.new("tjocklek", "SOLIDIFY")
    s.thickness = tjocklek
    return o


TRÄ = material("Trä", (0.23, 0.11, 0.05), 0.45)
TRÄ_LJUS = material("Ljust trä", (0.42, 0.24, 0.12), 0.5)
BORD = material("Bordet", (0.12, 0.06, 0.03), 0.35)
RÖD = material("Rött", (0.42, 0.04, 0.05), 0.55)
SAMMET = material("Ridån", (0.36, 0.02, 0.04), 0.9)
GULD = material("Guld", (0.85, 0.6, 0.25), 0.3, metall=0.9)
VÄGG = material("Väggen", (0.05, 0.055, 0.075), 0.9)
GRAN = material("Granen", (0.035, 0.12, 0.075), 0.8)
SNÖ = material("Snö", (0.92, 0.94, 0.97), 0.7)
SCENGOLV = material("Scengolvet", (0.33, 0.2, 0.11), 0.6)
SVART = material("Springan", (0.01, 0.01, 0.01), 1.0)
NATT = material("Natten", (0.0, 0.0, 0.0), 1.0, emission=(0.05, 0.09, 0.2), styrka=1.0)
FLINGA = material("Flingan", (1, 1, 1), 0.5, emission=(0.85, 0.9, 1.0), styrka=1.2)
LÅGA = material("Lågan", (1, 0.7, 0.3), 0.5, emission=(1.0, 0.62, 0.22), styrka=0.0)
GLAS = material("Glaset", (1, 0.85, 0.6), 0.2, emission=(1.0, 0.7, 0.35), styrka=0.0)
PINNE = material("Pinnen", (0.5, 0.36, 0.2), 0.6)

# ---------------------------------------------------------------------------
# Rummet: bordet, väggen och fönstret med snö
# ---------------------------------------------------------------------------

kub("Bordet", (0, 0.6, -0.04), (9, 5, 0.08), BORD)
kub("Väggen", (0, 3.2, 1.5), (12, 0.1, 6), VÄGG)
# fönstret: en öppning i väggen (en natthimmel bakom) med spröjs
FX, FZ, FB, FH = 1.75, 1.55, 1.1, 1.25
platta("Natthimlen", (FX, 3.6, FZ), FB + 0.4, FH + 0.4, NATT)
for i, (x, z, b, h) in enumerate([(FX, FZ + FH / 2, FB + 0.12, 0.08), (FX, FZ - FH / 2, FB + 0.12, 0.1),
                                  (FX - FB / 2, FZ, 0.08, FH), (FX + FB / 2, FZ, 0.08, FH),
                                  (FX, FZ, 0.035, FH), (FX, FZ + 0.12, FB, 0.035)]):
    kub(f"Fönsterkarm{i}", (x, 3.12, z), (b, 0.08, h), TRÄ_LJUS)
# väggen runt fönstret: väggen har inget hål, så natthimlen sitts framför den i fönstret
platta("Fönsterrutan", (FX, 3.14, FZ), FB, FH, NATT)
# snön utanför: flingor mellan rutan och kameran syns inte; de faller strax framför rutan
flingor = []
bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=0.008, location=(0, 0, -5))
flinga = bpy.context.object
flinga.data.materials.append(FLINGA)
for i in range(140):
    o = flinga.copy()
    bpy.context.collection.objects.link(o)
    x0 = FX + random.uniform(-FB / 2, FB / 2)
    z0 = random.uniform(FZ - FH / 2, FZ + FH / 2)
    v = random.uniform(0.18, 0.32)  # m/s
    s = random.uniform(0.6, 1.4)
    o.scale = (s, s, s)
    flingor.append((o, x0, z0, v, random.uniform(0, 6.28)))
TOPP, BOTTEN = FZ + FH / 2, FZ - FH / 2
for f in range(1, BILDER + 1):
    t = f / 25.0
    for o, x0, z0, v, fas in flingor:
        z = TOPP - ((TOPP - z0) + v * t) % (TOPP - BOTTEN)
        o.location = (x0 + 0.03 * math.sin(t * 1.3 + fas), 3.11, z)
        o.keyframe_insert("location", frame=f)
# månljuset genom fönstret
bpy.ops.object.light_add(type="AREA", location=(FX, 3.0, FZ))
mån = bpy.context.object
mån.data.energy = 60
mån.data.color = (0.55, 0.65, 1.0)
mån.data.size = 1.0
mån.rotation_euler = (math.radians(-80), 0, math.radians(15))

# ---------------------------------------------------------------------------
# Teatern
# ---------------------------------------------------------------------------

teater = bpy.data.objects.new("Teatern", None)
bpy.context.collection.objects.link(teater)
BW = OW + 0.5  # hela fronten
kub("Scengolvet", (0, (FOND_Y - 0.25) / 2, -0.03), (BW, FOND_Y + 0.25, 0.06), SCENGOLV, teater)
kub("Lådan", (0, (FOND_Y + 0.25) / 2, -0.25), (BW, FOND_Y + 0.4, 0.4), TRÄ, teater)
# fronten runt öppningen
Y0 = -0.12
kub("Pelare vänster", (-(OW / 2 + 0.125), Y0, OH / 2 + 0.05), (0.25, 0.06, OH + 0.1), RÖD, teater)
kub("Pelare höger", (OW / 2 + 0.125, Y0, OH / 2 + 0.05), (0.25, 0.06, OH + 0.1), RÖD, teater)
kub("Överstycket", (0, Y0, OH + 0.2), (BW, 0.06, 0.4), RÖD, teater)
kub("Kanten", (0, Y0 - 0.02, -0.06), (BW + 0.04, 0.1, 0.12), TRÄ_LJUS, teater)
for x in (-(OW / 2 + 0.02), OW / 2 + 0.02):
    kub("Guldlist", (x, Y0 - 0.035, OH / 2), (0.03, 0.02, OH), GULD, teater)
kub("Guldlist över", (0, Y0 - 0.035, OH + 0.01), (OW + 0.07, 0.02, 0.03), GULD, teater)
# gaveln: en båge av guld överst, och namnet
gavel = [(-BW / 2, 0)] + [(-BW / 2 * math.cos(a), 0.22 * math.sin(a)) for a in [i * math.pi / 16 for i in range(1, 16)]] + [(BW / 2, 0)]
form("Gaveln", gavel, (0, Y0 - 0.02, OH + 0.4), RÖD, 0.05)
bpy.ops.object.text_add(location=(0, Y0 - 0.06, OH + 0.22), rotation=(math.pi / 2, 0, 0))
namn = bpy.context.object
namn.data.body = "Midsommarnattens tjuv"
namn.data.align_x, namn.data.align_y = "CENTER", "CENTER"
namn.data.size = 0.13
for typsnitt in ("/System/Library/Fonts/Supplemental/Georgia Bold Italic.ttf", "/System/Library/Fonts/Supplemental/Georgia Italic.ttf"):
    if os.path.exists(typsnitt):
        namn.data.font = bpy.data.fonts.load(typsnitt)
        break
namn.data.extrude = 0.004
namn.data.materials.append(GULD)


def gran(namn, x, y, h, spegel=1):
    """En kuliss: en granklippt kartong med snö på grenarna."""
    p = [(0, h)]
    for i in range(1, 5):
        z = h - i * h / 4.6
        w = 0.06 + i * 0.075
        p += [(w * spegel, z), (w * 0.45 * spegel, z + 0.03)]
    p += [(0.03 * spegel, 0.05), (0.03 * spegel, 0), (-0.03 * spegel, 0), (-0.03 * spegel, 0.05)]
    q = []
    for i in range(4, 0, -1):
        z = h - i * h / 4.6
        w = 0.06 + i * 0.075
        q += [(-w * 0.45 * spegel, z + 0.03), (-w * spegel, z)]
    o = form(namn, p + q, (x, y, 0), GRAN, 0.006)
    for i in range(1, 5):
        z = h - i * h / 4.6
        w = 0.06 + i * 0.075
        form(f"{namn} snö{i}", [(-w * 0.9, z + 0.005), (w * 0.9, z + 0.005), (w * 0.4, z + 0.045), (-w * 0.4, z + 0.045)], (0, -0.005, 0), SNÖ, 0.004).parent = o
    return o


# (dockorna går framför kulisserna, i springan vid y = 0,27)
kulisser = [gran("Kuliss vänster fram", -0.8, 0.34, 0.62), gran("Kuliss höger fram", 0.8, 0.36, 0.7, -1),
            gran("Kuliss vänster bak", -0.64, 0.5, 0.5), gran("Kuliss höger bak", 0.62, 0.52, 0.45, -1)]

# fonden: spelets bild, platt, med sina egna färger
fondfil = {"p1_teatern": "dockorna.png", "p2_ridan": "ridan.png", "p3_dockorna": "dockorna.png", "p4_mosslurven": "mosslurven.png",
           "p5_samtal": "dockorna.png", "p6_attacker": "dockorna.png", "p7_jakten": "mosslurven.png"}.get(SCEN, "dockorna.png")
fondmat, _ = bildmaterial("Fonden", os.path.join(FONDER, fondfil), lyser=True)
# i samtalet syns scenen snett och nära: fonden görs större än öppningen, så att ingen kant syns
FS = 1.35 if SCEN in ("p5_samtal", "p6_attacker", "p7_jakten") else 1.0
platta("Fonden", (0, FOND_Y, OH / 2), OW * FS, OH * FS, fondmat)

# ridån: veckad sammet, uppfäst i överkanten, som rullas upp (skalas mot överkanten)
VECK = 28
me = bpy.data.meshes.new("Ridån")
verts, faces = [], []
for i in range(VECK * 4 + 1):
    x = -OW / 2 - 0.02 + (OW + 0.04) * i / (VECK * 4)
    y = 0.018 * math.sin(i * math.pi / 2)
    verts += [(x, y, 0), (x, y, -OH - 0.02)]
for i in range(VECK * 4):
    faces.append([2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1])
me.from_pydata(verts, [], faces)
ridå = bpy.data.objects.new("Ridån", me)
bpy.context.collection.objects.link(ridå)
ridå.location = (0, -0.05, OH + 0.01)
ridå.data.materials.append(SAMMET)
for p in ridå.data.polygons:
    p.use_smooth = True

# ---------------------------------------------------------------------------
# Lyktan (Stinas) på bordet bredvid teatern
# ---------------------------------------------------------------------------

LX, LY = -1.2, -0.45
lykta = bpy.data.objects.new("Lyktan", None)
bpy.context.collection.objects.link(lykta)
L = 1.8  # lyktans storlek
kub("Lyktans fot", (LX, LY, 0.015 * L), (0.16 * L, 0.16 * L, 0.03 * L), TRÄ, lykta)
kub("Lyktans tak", (LX, LY, 0.27 * L), (0.18 * L, 0.18 * L, 0.03 * L), TRÄ, lykta)
for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
    kub("Lyktans stolpe", (LX + dx * 0.07 * L, LY + dy * 0.07 * L, 0.14 * L), (0.015 * L, 0.015 * L, 0.24 * L), TRÄ, lykta)
kub("Lyktans glas", (LX, LY, 0.14 * L), (0.13 * L, 0.13 * L, 0.22 * L), GLAS, lykta)
bpy.ops.mesh.primitive_cylinder_add(radius=0.02 * L, depth=0.08 * L, location=(LX, LY, 0.07 * L))
bpy.context.object.data.materials.append(SNÖ)
bpy.ops.mesh.primitive_uv_sphere_add(radius=0.014 * L, location=(LX, LY, 0.13 * L))
låga = bpy.context.object
låga.scale = (1, 1, 1.8)
låga.data.materials.append(LÅGA)
bpy.ops.object.light_add(type="POINT", location=(LX, LY, 0.15 * L))
ljus = bpy.context.object.data
ljus.color = (1.0, 0.68, 0.36)
ljus.shadow_soft_size = 0.02
# ett svagt ljus på scenen (rampen), så dockorna syns
bpy.ops.object.light_add(type="AREA", location=(0, -0.5, 0.05), rotation=(math.radians(78), 0, 0))
ramp = bpy.context.object.data
ramp.color = (1.0, 0.8, 0.55)
ramp.size = 1.4
# och ett mjukt ljus uppifrån, som från en taklampa långt bort
bpy.ops.object.light_add(type="AREA", location=(-0.4, -1.6, 2.4), rotation=(math.radians(35), 0, math.radians(-10)))
tak = bpy.context.object.data
tak.color = (1.0, 0.86, 0.7)
tak.size = 2.5


def lyktan(f, tänd):
    """Lyktans styrka vid bild f: 0 innan den tänds, sedan med ett svagt fladder."""
    k = mjuk(spann(f, tänd, tänd + 12)) if tänd is not None else 1.0
    fl = 1 + 0.05 * math.sin(f * 0.9) + 0.03 * math.sin(f * 2.3)
    return k * fl


# ---------------------------------------------------------------------------
# Dockorna: spelets figurer på tunn kartong med en pinne under
# ---------------------------------------------------------------------------


def docka(namn, höjd, plats):
    fil = os.path.join(DOCKOR, namn + ".png")
    mat, bild = bildmaterial("Docka " + namn, fil, alfa=True)
    w, h = bild.size
    b = höjd * w / h
    o = platta("Docka " + namn, (0, 0, 0), b, höjd, mat)
    # nederkanten vid origo: dockan står på sin pinne (platta har lagt in vridningen i nätet)
    for v in o.data.vertices:
        v.co.z += höjd / 2
    o.location = plats
    s = o.modifiers.new("kartong", "SOLIDIFY")
    s.thickness = 0.003
    bpy.ops.mesh.primitive_cylinder_add(radius=0.006, depth=0.5, location=(0, 0, -0.22))
    pinne = bpy.context.object
    pinne.data.materials.append(PINNE)
    pinne.parent = o
    return o


# springan i scengolvet, där pinnarna går
kub("Springan", (0, 0.27, 0.001), (OW + 0.3, 0.015, 0.002), SVART)

# ---------------------------------------------------------------------------
# Kameran och rörelserna
# ---------------------------------------------------------------------------

bpy.ops.object.camera_add()
kam = bpy.context.object
sc.camera = kam
kam.data.lens = LINS
kam.data.sensor_width = 36
kam.data.dof.use_dof = not SNABB
mål = bpy.data.objects.new("Kamerans mål", None)
bpy.context.collection.objects.link(mål)
spår = kam.constraints.new("TRACK_TO")
spår.target = mål
spår.track_axis, spår.up_axis = "TRACK_NEGATIVE_Z", "UP_Y"
kam.data.dof.focus_object = mål
kam.data.dof.aperture_fstop = 4.0

gran_x = [o.location.x for o in kulisser]
ridå_upp = None  # bilderna då ridån går upp
tänd = None  # bilden då lyktan tänds
dockor = {}

if SCEN == "p1_teatern":
    tänd = 28
    ramp.energy = 0
    tak.energy = 25
elif SCEN == "p2_ridan":
    ridå_upp = (6, 40)
    ramp.energy = 12
    tak.energy = 18
elif SCEN == "p5_samtal":
    ridå_upp = (6, 40)
    HÖJD = {"lasse": 0.42, "majken": 0.34, "stina": 0.33, "moss": 0.44}
    PLATS = {"majken": -0.42, "lasse": -0.15, "stina": 0.18, "moss": 0.5}
    for d in HÖJD:
        dockor[d] = docka(d, HÖJD[d], (-3, 0.27, 0))
elif SCEN in SAGA:
    # Sagan (s1–s5): spelets egna bakgrunder som kulisser på teatern, fem lager på olika djup,
    # med regionens himmel längst bak. Lagren står på scengolvet och glider åt vänster när
    # dockorna vandrar; vid ett regionbyte sjunker de gamla kulisserna ner genom golvet och de
    # nya stiger upp.
    ridå_upp = (6, 40) if SCEN == "s1_julafton" else None
    if SCEN != "s1_julafton":
        ridå.hide_render = SCEN != "s5_fest"
    fonden_obj = bpy.data.objects["Fonden"]
    fonden_obj.hide_render = True
    ramp.energy = 55
    tak.energy = 45
    BAKGRUNDER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "assets", "backgrounds")
    REGIONER = ["tradgarden_jul", "skogen_jul", "tjarnen_jul", "myren_jul", "berget_jul", "kullen_jul"]
    LAGER_Y = [0.66, 0.58, 0.5, 0.42, 0.34]  # l0 längst bak … l4 närmast
    LAGER_H = 1.25  # lagrets höjd (bilden är 3600 × 920)

    def kulissmaterial(namn, fil):
        m = bpy.data.materials.new(namn)
        m.use_nodes = True
        nt = m.node_tree
        for n in list(nt.nodes):
            nt.nodes.remove(n)
        ut_ = nt.nodes.new("ShaderNodeOutputMaterial")
        tex = nt.nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.load(fil)
        tex.interpolation = "Cubic"
        em = nt.nodes.new("ShaderNodeEmission")
        genom = nt.nodes.new("ShaderNodeBsdfTransparent")
        mix = nt.nodes.new("ShaderNodeMixShader")
        nt.links.new(tex.outputs["Color"], em.inputs["Color"])
        nt.links.new(tex.outputs["Alpha"], mix.inputs[0])
        nt.links.new(genom.outputs[0], mix.inputs[1])
        nt.links.new(em.outputs[0], mix.inputs[2])
        nt.links.new(mix.outputs[0], ut_.inputs["Surface"])
        return m, tex.image

    def himmelsfärger(region):
        import re
        txt = open(os.path.join(BAKGRUNDER, region, "sky.svg"), encoding="utf-8").read()
        stopp = re.findall(r'<stop offset="([\d.]+)" stop-color="#([0-9a-fA-F]{6})"', txt)
        return [(float(o), tuple(int(c[i:i + 2], 16) / 255 for i in (0, 2, 4))) for o, c in stopp] or [(0, (0.03, 0.06, 0.15)), (1, (0.2, 0.3, 0.5))]

    def himmel(region, gry=0.0):
        """En himmel som bild: regionens toning uppifrån och ner; gry > 0 värmer den mot gryningen."""
        stopp = himmelsfärger(region)
        H = 128
        bild = bpy.data.images.new("Himmel " + region, 2, H)
        px = []
        for j in range(H):
            o = 1 - j / (H - 1)  # 0 överst
            for k in range(len(stopp) - 1):
                if stopp[k][0] <= o <= stopp[k + 1][0]:
                    a, b = stopp[k], stopp[k + 1]
                    s = (o - a[0]) / max(1e-6, b[0] - a[0])
                    c = [a[1][i] + (b[1][i] - a[1][i]) * s for i in range(3)]
                    break
            else:
                c = list(stopp[-1][1] if o > stopp[-1][0] else stopp[0][1])
            if gry:
                varm = (0.98, 0.62, 0.42) if o > 0.5 else (0.45, 0.42, 0.62)
                w = gry * (o ** 1.5)
                c = [c[i] * (1 - w) + varm[i] * w for i in range(3)]
            px += list(c) + [1.0] + list(c) + [1.0]  # (bilden är i sRGB, som svg-filens färger)
        bild.pixels = px
        m = bpy.data.materials.new("Himmel " + region)
        m.use_nodes = True
        nt = m.node_tree
        for n in list(nt.nodes):
            nt.nodes.remove(n)
        ut_ = nt.nodes.new("ShaderNodeOutputMaterial")
        tex = nt.nodes.new("ShaderNodeTexImage")
        tex.image = bild
        em = nt.nodes.new("ShaderNodeEmission")
        nt.links.new(tex.outputs["Color"], em.inputs["Color"])
        nt.links.new(em.outputs[0], ut_.inputs["Surface"])
        return m

    def kulissset(region, gry=0.0):
        """Regionens fem lager och himmel, som en grupp att flytta (x: glid, z: upp och ner)."""
        rot = bpy.data.objects.new("Kulisser " + region, None)
        bpy.context.collection.objects.link(rot)
        h = platta("Himmel " + region, (0, 0.74, OH / 2 + 0.05), OW * 2.6, OH * 1.8, himmel(region, gry))
        h.parent = rot
        lager = []
        for i in range(5):
            fil = os.path.join(BAKGRUNDER, region, "l%d.webp" % i)
            mat, bild = kulissmaterial("Kuliss %s l%d" % (region, i), fil)
            w, hh = bild.size
            o = platta("Kuliss %s l%d" % (region, i), (0, LAGER_Y[i], LAGER_H / 2 - 0.03), LAGER_H * w / hh, LAGER_H, mat)
            o.parent = rot
            lager.append(o)
        return rot, h, lager

    # vilka kulisser scenen har
    if SCEN in ("s1_julafton", "s2_sparet"):
        SET = [kulissset("tradgarden_jul")]
    elif SCEN == "s3_resan":
        SET = [kulissset(r) for r in REGIONER]
    else:
        SET = [kulissset("kullen_jul", gry=0.55 if SCEN == "s4_kullen" else 0.8)]
    # de närmaste kulisserna (granarna vid sidorna) står kvar, de bakre tas bort
    for o in kulisser[2:]:
        o.hide_render = True
        for g in o.children:
            g.hide_render = True

    HÖJD = {"lasse": 0.42, "majken": 0.34, "stina": 0.33, "moss": 0.44}
    for d in HÖJD:
        dockor[d] = docka(d, HÖJD[d], (-3, 0.27, 0))

    # mossan i snön: gröna tussar som leder åt höger (spåret)
    MOSSA = material("Mossan", (0.18, 0.32, 0.1), 0.9)
    tussar = []
    if SCEN in ("s2_sparet", "s3_resan"):
        for i in range(14):
            bpy.ops.mesh.primitive_uv_sphere_add(radius=0.018, location=(0, 0.22, 0.004))
            o = bpy.context.object
            o.scale = (1.4, 1.0, 0.35)
            o.data.materials.append(MOSSA)
            tussar.append((o, i * 0.22 + random.uniform(-0.03, 0.03)))

    # ljuden som kommer tillbaka: lysande noter (ett huvud och en hals med flagga)
    NOT = material("Noten", (0.95, 0.75, 0.3), 0.3, emission=(1.0, 0.68, 0.22), styrka=1.2)
    noter = []
    def not_figur(namn):
        rot = bpy.data.objects.new(namn, None)
        bpy.context.collection.objects.link(rot)
        bpy.ops.mesh.primitive_uv_sphere_add(radius=0.022, location=(0, 0, 0))
        hu = bpy.context.object
        hu.scale = (1.3, 0.5, 0.95)
        hu.rotation_euler = (0, math.radians(-25), 0)
        hu.data.materials.append(NOT)
        hu.parent = rot
        k = kub(namn + " hals", (0.026, 0, 0.065), (0.006, 0.006, 0.13), NOT, rot)
        form(namn + " flagga", [(0, 0), (0.035, -0.03), (0.03, -0.055), (0, -0.03)], (0.026, 0, 0.13), NOT, 0.005).parent = rot
        rot.location = (0, 0, -5)
        return rot
    if SCEN in ("s3_resan", "s5_fest"):
        for i in range(6 if SCEN == "s3_resan" else 10):
            noter.append(not_figur("Not %d" % i))

    # festens ljusslinga
    slinga = []
    if SCEN == "s5_fest":
        for i in range(15):
            x = -0.75 + 1.5 * i / 14
            färg = [(1.0, 0.3, 0.2), (1.0, 0.8, 0.3), (0.4, 0.8, 1.0)][i % 3]
            m = material("Lampa %d" % i, färg, 0.3, emission=färg, styrka=3.0)
            bpy.ops.mesh.primitive_uv_sphere_add(radius=0.011, location=(x, 0.31, 0.6 - 0.08 * (1 - ((x / 0.75) ** 2))))
            bpy.context.object.data.materials.append(m)
            slinga.append(bpy.context.object)

    def ställ_set(i, x, z):
        rot = SET[i][0]
        rot.location = (x, 0, z)
        rot.keyframe_insert("location", frame=f)
        # himlen står still (den följer inte kulisserna) och byts när de nya kulisserna är halvvägs uppe
        SET[i][1].location = (-x, 0.74, OH / 2 + 0.05 - z)
        SET[i][1].keyframe_insert("location", frame=f)
        SET[i][1].hide_render = z < -0.68
        SET[i][1].keyframe_insert("hide_render", frame=f)
        for o in SET[i][2]:
            o.hide_render = z <= -1.2
            o.keyframe_insert("hide_render", frame=f)

    def saga_kamera(f, t, u):
        nära = Vector((0.03 * math.sin(t * 0.21), -1.45 + 0.04 * math.sin(t * 0.13), 0.3))
        if SCEN == "s1_julafton":
            inne = mjuk(spann(f, 30, 95))
            kam.location = Vector((0.18, -3.3, 0.85)).lerp(nära, inne)
            mål.location = Vector((0.05, 0.3, 0.55)).lerp(Vector((0.0, 0.3, 0.3)), inne)
            ramp.energy = 12 + 43 * mjuk(spann(f, 20, 60))
            tak.energy = 18 + 27 * mjuk(spann(f, 20, 60))
            ramp.keyframe_insert("energy", frame=f)
            tak.keyframe_insert("energy", frame=f)
        elif SCEN == "s5_fest":
            ute = mjuk(spann(f, BILDER - 90, BILDER - 30))
            kam.location = nära.lerp(Vector((0.1, -3.0, 0.8)), ute)
            mål.location = Vector((0.0, 0.3, 0.3)).lerp(Vector((0.05, 0.3, 0.55)), ute)
            r = mjuk(spann(f, BILDER - 70, BILDER - 25))
            ridå.scale = (1, 1, max(0.03, r))
            ridå.keyframe_insert("scale", frame=f)
            ramp.energy = 55 - 40 * ute
            tak.energy = 45 - 30 * ute
            ramp.keyframe_insert("energy", frame=f)
            tak.keyframe_insert("energy", frame=f)
        else:
            kam.location = nära
            mål.location = Vector((0.0, 0.3, 0.3))
        # kulisserna
        if SCEN == "s3_resan":
            for i in range(len(SET)):
                tr = t - 6 * i
                upp = 1.0 if i == 0 else mjuk(spann(tr, -0.2, 0.7))
                ner = 0.0 if i == len(SET) - 1 else mjuk(spann(tr, 5.6, 6.4))
                z = -1.35 * (1 - upp) - 1.35 * ner
                ställ_set(i, 0.9 - 0.3 * max(-0.5, min(6.5, tr)), z)
        elif SCEN in ("s1_julafton", "s2_sparet"):
            ställ_set(0, 0.6 - 0.04 * t - (0.0 if SCEN == "s1_julafton" else 0.36), 0)
        else:
            ställ_set(0, 0.2, 0)

    def saga_dockor(f, t):
        x = {"majken": -3.0, "lasse": -3.0, "stina": -3.0, "moss": -3.0}
        z = {d: 0.0 for d in x}
        vänd = {d: 1 for d in x}
        rot = {d: 0.0 for d in x}
        steg = lambda fas, på=1: 0.012 * abs(math.sin(t * 7 + fas)) * på
        if SCEN == "s1_julafton":
            # Mosslurven smyger över scenen med speldosan, åt höger
            s = spann(t, 3.2, 8.4)
            x["moss"] = -1.15 + 2.3 * s
            z["moss"] = 0.02 * abs(math.sin(t * 6)) if 0 < s < 1 else 0
            vänd["moss"] = -1
        elif SCEN == "s2_sparet":
            in_ = mjuk(spann(t, 0.2, 1.8))
            for d, mål_x, fas in (("majken", -0.42, 1.3), ("lasse", -0.15, 0.0), ("stina", 0.12, 2.1)):
                x[d] = -1.3 + (mål_x + 1.3) * in_
                z[d] = steg(fas, 1 if 0 < in_ < 1 else 0)
            # de går efter spåret åt höger på slutet
            ut_ = mjuk(spann(t, BILDER / 25 - 1.6, BILDER / 25))
            for d in ("majken", "lasse", "stina"):
                x[d] += 1.6 * ut_
                z[d] += steg(1.0, 1 if 0 < ut_ < 1 else 0)
        elif SCEN == "s3_resan":
            for d, xx, fas in (("majken", -0.42, 1.3), ("lasse", -0.17, 0.0), ("stina", 0.08, 2.1)):
                x[d] = xx + 0.015 * math.sin(t * 0.7 + fas)
                z[d] = steg(fas)
            # noterna: en per region, upp ur kulisserna till höger och iväg uppåt
            for i, n in enumerate(noter):
                tr = t - 6 * i - 2.4
                if 0 < tr < 3.2:
                    n.location = (0.55 - 0.25 * tr, 0.24, 0.18 + 0.22 * tr)
                    n.rotation_euler = (0, 0.25 * math.sin(tr * 4), 0)
                    s = min(1, tr / 0.4, (3.2 - tr) / 0.5)
                    n.scale = (s, s, s)
                else:
                    n.location = (0, 0, -5)
                n.keyframe_insert("location", frame=f)
                n.keyframe_insert("rotation_euler", frame=f)
                n.keyframe_insert("scale", frame=f)
        elif SCEN == "s4_kullen":
            # Mosslurven står med speldosan; familjen kommer, och han sätter sig
            x["moss"] = 0.42
            vänd["moss"] = 1
            in_ = mjuk(spann(t, 0.3, 2.6))
            for d, mål_x, fas in (("majken", -0.4, 1.3), ("lasse", -0.15, 0.0), ("stina", 0.12, 2.1)):
                x[d] = -1.3 + (mål_x + 1.3) * in_
                z[d] = steg(fas, 1 if 0 < in_ < 1 else 0)
            sätt = mjuk(spann(t, 3.4, 4.4))
            z["moss"] = -0.07 * sätt
            rot["moss"] = math.radians(-6) * sätt
        else:
            # festen: alla fyra dansar på stället
            for d, xx, fas in (("majken", -0.45, 1.3), ("lasse", -0.2, 0.0), ("stina", 0.05, 2.1), ("moss", 0.32, 0.7)):
                x[d] = xx + 0.03 * math.sin(t * 2.2 + fas)
                z[d] = 0.035 * abs(math.sin(t * 5 + fas))
                rot[d] = math.radians(6) * math.sin(t * 5 + fas)
            vänd["moss"] = 1
            vänd["stina"] = -1 if math.sin(t * 1.3) > 0 else 1
            for i, n in enumerate(noter):
                a = t * 0.9 + i * 2 * math.pi / len(noter)
                n.location = (0.68 * math.cos(a), 0.33, 0.5 + 0.07 * math.sin(a * 1.3))
                n.rotation_euler = (0, 0.3 * math.sin(a * 3), 0)
                n.scale = (0.6, 0.6, 0.6)
                n.keyframe_insert("location", frame=f)
                n.keyframe_insert("scale", frame=f)
                n.keyframe_insert("rotation_euler", frame=f)
        for d, o in dockor.items():
            o.location = (x[d], 0.27, z[d])
            o.scale = (vänd[d], 1, 1)
            o.rotation_euler = (0, rot[d], 0)
            o.keyframe_insert("location", frame=f)
            o.keyframe_insert("scale", frame=f)
            o.keyframe_insert("rotation_euler", frame=f)
            for g in [o] + list(o.children):
                g.hide_render = abs(x[d]) > 1.0
                g.keyframe_insert("hide_render", frame=f)
        # mosstussarna glider med kulisserna i resan
        for o, x0 in tussar:
            xx = 0.0 + x0 - (0.3 * t if SCEN == "s3_resan" else 0.0)
            xx = (xx + 0.3) % 3.1 - 0.3 if SCEN == "s3_resan" else xx
            o.location = (xx, 0.22, 0.004)
            o.keyframe_insert("location", frame=f)
elif SCEN == "p6_attacker":
    ridå.hide_render = True
    ramp.energy = 55
    tak.energy = 45
    HÖJD = {"lasse": 0.42, "majken": 0.34, "stina": 0.33}
    PLATS = {"lasse": -0.38, "majken": 0.0, "stina": 0.36}
    for d in HÖJD:
        dockor[d] = docka(d, HÖJD[d], (PLATS[d], 0.27, 0))
    dockor["stina"].scale = (-1, 1, 1)  # hon står till höger och ser åt vänster, mot de andra
    # när var och en gör sin sak (sekunder)
    TUR = {"lasse": (0.6, 2.4), "majken": (3.0, 5.0), "stina": (5.4, 7.6)}
    # Lasses nyckel: en gyllene båge framför honom, som sveper och bleknar
    SVEP = material("Svepet", (0.9, 0.6, 0.15), 0.3, emission=(1.0, 0.55, 0.12), styrka=0.8)
    båge = []
    for i in range(13):
        a = math.radians(-60 + i * 10)
        båge.append((0.2 * math.cos(a), 0.2 * math.sin(a) + 0.2))
    for i in range(12, -1, -1):
        a = math.radians(-60 + i * 10)
        båge.append((0.17 * math.cos(a), 0.17 * math.sin(a) + 0.2))
    svep = form("Svepet", båge, (PLATS["lasse"] + 0.04, 0.24, -0.02), SVEP, 0.003)
    # Majkens maskrosfrön: små lysande prickar som driver åt höger och uppåt
    FRÖ = material("Fröet", (1, 1, 1), 0.5, emission=(1.0, 0.97, 0.82), styrka=1.6)
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=0.011, location=(0, 0, -5))
    fröform = bpy.context.object
    fröform.data.materials.append(FRÖ)
    frön = []
    for i in range(48):
        o = fröform.copy()
        bpy.context.collection.objects.link(o)
        frön.append((o, random.uniform(0.25, 0.75), random.uniform(-0.12, 0.35), random.uniform(-0.03, 0.03),
                     random.uniform(0, 0.5), random.uniform(0, 6.28)))
    # Stinas bjällra: tre gyllene ringar som vidgas och bleknar
    VÅG = material("Vågen", (0.9, 0.6, 0.15), 0.3, emission=(1.0, 0.55, 0.12), styrka=0.7)
    ringar = []
    for i in range(3):
        bpy.ops.mesh.primitive_torus_add(major_radius=0.05, minor_radius=0.0025, location=(PLATS["stina"], 0.25, 0.24),
                                         rotation=(math.pi / 2, 0, 0))
        r = bpy.context.object
        r.data.materials.append(VÅG)
        ringar.append(r)
elif SCEN == "p7_jakten":
    ridå_upp = None
    ramp.energy = 55
    tak.energy = 45
    HÖJD = {"lasse": 0.42, "majken": 0.34, "stina": 0.33, "moss": 0.44}
    for d in HÖJD:
        dockor[d] = docka(d, HÖJD[d], (-3, 0.27, 0))
    JSTART = {"moss": 0.2, "majken": 1.0, "lasse": 1.4, "stina": 1.8}
    JFART = {"moss": 0.5, "majken": 0.47, "lasse": 0.45, "stina": 0.43}
else:
    ridå.hide_render = True
    ramp.energy = 55
    tak.energy = 45
    if SCEN == "p3_dockorna":
        dockor["lasse"] = docka("lasse", 0.42, (-1.0, 0.27, 0))
        dockor["majken"] = docka("majken", 0.34, (-1.2, 0.27, 0))
        dockor["stina"] = docka("stina", 0.33, (1.0, 0.27, 0))
    else:
        dockor["moss"] = docka("moss", 0.44, (0.8, 0.27, 0))
        kulisser[0].location.x = -1.4  # skjuts in mot slutet

for f in range(1, BILDER + 1):
    t = f / 25.0
    u = (f - 1) / (BILDER - 1)
    # kameran
    if SCEN == "p1_teatern":
        kam.location = Vector((0.7, -6.6, 1.7)).lerp(Vector((0.35, -5.4, 1.3)), mjuk(u))
        mål.location = Vector((0.1, 0.6, 0.75))
    elif SCEN == "p2_ridan":
        a = mjuk(spann(f, 26, BILDER - 6))  # och står still de sista bilderna: fonden = spelets bild
        # kulisserna dras ut åt sidorna, så att bara fonden syns när kameran är framme
        for i, o in enumerate(kulisser):
            o.location.x = gran_x[i] + (1 if gran_x[i] > 0 else -1) * 1.2 * mjuk(spann(f, 24, 60))
            o.keyframe_insert("location", frame=f)
        kam.location = Vector((0.18, -3.3, 0.85)).lerp(Vector((0, FOND_Y - FYLL_AVST, OH / 2)), a)
        mål.location = Vector((0.05, 0.3, 0.55)).lerp(Vector((0, FOND_Y, OH / 2)), a)
    elif SCEN == "p5_samtal":
        # från salongen in till scenen medan ridån går upp, sedan nära; mot slutet ut igen när ridån går ner
        inne = mjuk(spann(f, 30, 95))
        ute = mjuk(spann(f, BILDER - 170, BILDER - 60))  # medan ridån går ner, och titeln kommer
        nära_kam = Vector((0.04 + 0.03 * math.sin(t * 0.21), -1.5 + 0.04 * math.sin(t * 0.13), 0.36))
        kam.location = Vector((0.18, -3.3, 0.85)).lerp(nära_kam, inne).lerp(Vector((0.1, -3.0, 0.8)), ute)
        # målet vänder sig lite mot den som pratar (ett vägt medel, så att det glider mellan dem)
        vikt = vx = 0.0
        for a, b, d in BUBBLOR:
            k = mjuk(spann(t, a - 0.6, a + 0.3)) * (1 - mjuk(spann(t, b, b + 0.8)))
            vikt += k
            vx += k * PLATS[d]
        mål_x = 0.2 * vx / max(1.0, vikt)
        mål.location = Vector((0.05, 0.3, 0.55)).lerp(Vector((mål_x, 0.3, 0.3)), inne).lerp(Vector((0.05, 0.3, 0.55)), ute)
        # ljuset på scenen tänds medan ridån går upp
        ramp.energy = 12 + 43 * mjuk(spann(f, 20, 60))
        tak.energy = 18 + 27 * mjuk(spann(f, 20, 60))
        ramp.keyframe_insert("energy", frame=f)
        tak.keyframe_insert("energy", frame=f)
    elif SCEN in SAGA:
        saga_kamera(f, t, u)
    elif SCEN == "p6_attacker":
        # från den ena till den andra, i takt med vems tur det är
        vikt = vx = 0.0
        for d, (a, b) in TUR.items():
            k = mjuk(spann(t, a - 0.9, a)) * (1 - mjuk(spann(t, b - 0.1, b + 0.8)))
            vikt += k
            vx += k * PLATS[d]
        cx = vx / max(1e-6, vikt) if vikt > 0.01 else (PLATS["lasse"] if t < 1 else PLATS["stina"])
        kam.location = Vector((cx * 0.85 - 0.06, -1.0 + 0.05 * mjuk(u), 0.27))
        mål.location = Vector((cx, 0.3, 0.21))
    elif SCEN == "p7_jakten":
        # följer jakten från sidan, sedan ut medan ridån går ner
        ut_ = mjuk(spann(f, BILDER - 80, BILDER - 25))
        # mitt i jakten: medel av dem som är på scenen
        xs = [-1.15 + JFART[d] * max(0.0, t - JSTART[d]) for d in JSTART]
        på = [x for x in xs if -0.9 < x < 0.9]
        cx = klamra(sum(på) / len(på) if på else -0.6, -0.6, 0.6)
        ramp.energy = 55 - 40 * ut_
        tak.energy = 45 - 30 * ut_
        ramp.keyframe_insert("energy", frame=f)
        tak.keyframe_insert("energy", frame=f)
        kam.location = Vector((cx, -1.4, 0.3)).lerp(Vector((0.1, -3.0, 0.8)), ut_)  # (plats för Mosslurvens pratbubbla)
        mål.location = Vector((cx + 0.1, 0.3, 0.2)).lerp(Vector((0.05, 0.3, 0.55)), ut_)
        r = mjuk(spann(f, BILDER - 60, BILDER - 15))
        ridå.scale = (1, 1, max(0.03, r))
        ridå.keyframe_insert("scale", frame=f)
    elif SCEN == "p3_dockorna":
        kam.location = Vector((-0.3, -1.05, 0.26)).lerp(Vector((-0.12, -0.9, 0.24)), mjuk(u))
        mål.location = Vector((-0.02, 0.3, 0.2))
    else:
        kam.location = Vector((0.25, -1.1, 0.26)).lerp(Vector((0.05, -0.95, 0.24)), mjuk(u))
        mål.location = Vector((0.0, 0.3, 0.2))
    kam.keyframe_insert("location", frame=f)
    mål.keyframe_insert("location", frame=f)
    # lyktan
    k = lyktan(f, tänd)
    ljus.energy = 45 * k
    ljus.keyframe_insert("energy", frame=f)
    LÅGA.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = 12 * k
    LÅGA.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].keyframe_insert("default_value", frame=f)
    GLAS.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = 1.2 * k
    GLAS.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].keyframe_insert("default_value", frame=f)
    # ridån
    if ridå_upp:
        r = mjuk(spann(f, *ridå_upp))
        if SCEN == "p5_samtal":  # och ner igen mot slutet
            r *= 1 - mjuk(spann(f, BILDER - 160, BILDER - 115))
        ridå.scale = (1, 1, max(0.03, 1 - r))
        ridå.keyframe_insert("scale", frame=f)
    # dockorna: in från sidorna, med ett litet gung som när man för dem på pinnen
    gung = lambda fas: 0.012 * abs(math.sin(t * 7 + fas))
    if SCEN == "p3_dockorna":
        a = mjuk(spann(f, 1, 55))
        dockor["lasse"].location = (-1.0 + 0.88 * a, 0.27, gung(0) * (1 - spann(f, 55, 70)))
        dockor["majken"].location = (-1.2 + 0.86 * a, 0.27, gung(1.3) * (1 - spann(f, 55, 70)))
        b = mjuk(spann(f, 10, 65))
        dockor["stina"].location = (1.0 - 0.8 * b, 0.27, gung(2.1) * (1 - spann(f, 65, 80)))
        # Stina vänder sig mot de andra (dockan ser åt höger i bilden: speglas)
        dockor["stina"].scale = (-1, 1, 1)
        for o in dockor.values():
            o.keyframe_insert("location", frame=f)
            o.keyframe_insert("scale", frame=f)
    elif SCEN == "p5_samtal":
        # Majken och pappa in från vänster, Stina från höger; den som pratar gungar lite på sin pinne
        def talar(d):
            return max([mjuk(spann(t, a, a + 0.2)) * (1 - mjuk(spann(t, b - 0.2, b))) for a, b, dd in BUBBLOR if dd == d] + [0.0])
        in_v = mjuk(spann(f, 55, 110))
        in_h = mjuk(spann(f, 65, 115))
        gå = lambda k, fas: 0.012 * abs(math.sin(t * 7 + fas)) * (1 if 0 < k < 1 else 0)
        prat = lambda d, fas: 0.007 * abs(math.sin(t * 11 + fas)) * talar(d)
        x = {"majken": -1.35 + (PLATS["majken"] + 1.35) * in_v, "lasse": -1.1 + (PLATS["lasse"] + 1.1) * in_v,
             "stina": 1.2 + (PLATS["stina"] - 1.2) * in_h}
        # Majken och pappa springer efter Mosslurven ut åt höger på slutet
        jakt = mjuk(spann(t, BUBBLOR[-1][0] + 0.6, BUBBLOR[-1][0] + 2.6)) if BUBBLOR else 0
        x["majken"] += 2.0 * jakt
        x["lasse"] += 2.0 * jakt
        x["stina"] += 1.6 * mjuk(spann(t, BUBBLOR[-1][0] + 1.0, BUBBLOR[-1][0] + 3.0)) if BUBBLOR else 0
        # Mosslurven in från höger strax före sin replik, och ut igen åt höger
        mossa = [b for b in BUBBLOR if b[2] == "moss"]
        if mossa:
            ma, mb = mossa[0][0], mossa[0][1]
            mi = mjuk(spann(t, ma - 2.0, ma - 0.2))
            mu = mjuk(spann(t, mb + 0.1, mb + 1.4))
            x["moss"] = 1.3 + (PLATS["moss"] - 1.3) * mi + 1.0 * mu
            mk = mi * (1 - mu)
        else:
            x["moss"], mk = -3, 0
        for d, o in dockor.items():
            fas = {"majken": 1.3, "lasse": 0, "stina": 2.1, "moss": 0.7}[d]
            rör = in_v if d in ("majken", "lasse") else in_h if d == "stina" else mk
            o.location = (x[d], 0.27, gå(rör, fas) + gå(jakt, fas) + prat(d, fas))
            # Stina vänder sig mot de andra; Mosslurven ser åt vänster mot dem, och vänder när han går
            vänd = d == "stina" or (d == "moss" and t < (mossa[0][1] + 0.1 if mossa else 0))
            if d == "stina" and jakt > 0.3:
                vänd = False
            o.scale = (-1 if vänd else 1, 1, 1)
            o.rotation_euler = (0, math.radians(2.5) * math.sin(t * 5 + fas) * talar(d), 0)
            o.keyframe_insert("location", frame=f)
            o.keyframe_insert("scale", frame=f)
            o.keyframe_insert("rotation_euler", frame=f)
            # utanför scenen syns den inte (annars står den bredvid teatern när kameran är långt borta)
            for g in [o] + list(o.children):
                g.hide_render = abs(x[d]) > 1.0
                g.keyframe_insert("hide_render", frame=f)
    elif SCEN in SAGA:
        saga_dockor(f, t)
    elif SCEN == "p6_attacker":
        for d, o in dockor.items():
            a, b = TUR[d]
            k = spann(t, a, b)
            på = 0 < k < 1
            fas = {"lasse": 0, "majken": 1.3, "stina": 2.1}[d]
            if d == "lasse":
                # tar sats bakåt och svingar framåt
                v = -8 * mjuk(spann(t, a, a + 0.35)) + 22 * mjuk(spann(t, a + 0.35, a + 0.6)) - 14 * mjuk(spann(t, a + 0.9, b))
                o.rotation_euler = (0, math.radians(v), 0)
                o.location = (PLATS[d], 0.27, 0.0)
            elif d == "majken":
                # lutar sig fram och blåser
                o.rotation_euler = (0, math.radians(7 * math.sin(math.pi * k) if på else 0), 0)
                o.location = (PLATS[d], 0.27, 0.0)
            else:
                # skakar bjällran: små hopp
                o.rotation_euler = (0, math.radians(4 * math.sin(t * 30) * (1 if på else 0)), 0)
                o.location = (PLATS[d], 0.27, 0.015 * abs(math.sin(t * 15)) * (1 if på else 0))
            o.keyframe_insert("location", frame=f)
            o.keyframe_insert("rotation_euler", frame=f)
        # svepet: syns när han svingar, sveper uppifrån och ner och bleknar (skalas bort)
        a, b = TUR["lasse"]
        s = spann(t, a + 0.35, a + 0.75)
        syns = 0 < s < 1 or 0 < spann(t, a + 0.75, a + 1.0) < 1
        svep.rotation_euler = (0, math.radians(-50 + 80 * s), 0)
        k = 1.0 - mjuk(spann(t, a + 0.75, a + 1.0))
        svep.scale = (max(0.01, k), 1, max(0.01, k))
        svep.hide_render = not syns
        svep.keyframe_insert("rotation_euler", frame=f)
        svep.keyframe_insert("scale", frame=f)
        svep.keyframe_insert("hide_render", frame=f)
        # fröna
        a, b = TUR["majken"]
        for o, fart, lyft, dy, start, fas in frön:
            s = t - (a + 0.3 + start)
            if s < 0 or s > 2.6:
                o.location = (0, 0, -5)
            else:
                o.location = (PLATS["majken"] + 0.1 + fart * s, 0.24 + dy, 0.24 + lyft * s * 0.5 + 0.02 * math.sin(s * 4 + fas))
            o.keyframe_insert("location", frame=f)
        # ringarna
        a, b = TUR["stina"]
        for i, r in enumerate(ringar):
            s = spann(t, a + 0.2 + i * 0.45, a + 1.4 + i * 0.45)
            r.scale = (1 + 5 * s, 1 + 5 * s, 1)
            r.hide_render = not (0 < s < 1)
            r.keyframe_insert("scale", frame=f)
            r.keyframe_insert("hide_render", frame=f)
    elif SCEN == "p7_jakten":
        # Mosslurven först, sedan Majken, pappa och Stina; alla åt höger, med gungande steg
        for d, o in dockor.items():
            s = max(0.0, t - JSTART[d])
            x = -1.15 + JFART[d] * s
            fas = {"majken": 1.3, "lasse": 0, "stina": 2.1, "moss": 0.7}[d]
            o.location = (x, 0.27, 0.02 * abs(math.sin(t * 9 + fas)) if -1.0 < x < 1.0 else 0)
            # barnen och pappa ser åt höger i bilden, åt det håll de springer; Mosslurven åt vänster
            o.scale = (-1, 1, 1) if d == "moss" else (1, 1, 1)
            o.keyframe_insert("location", frame=f)
            o.keyframe_insert("scale", frame=f)
            for g in [o] + list(o.children):
                g.hide_render = abs(x) > 1.0
                g.keyframe_insert("hide_render", frame=f)
    elif SCEN == "p4_mosslurven":
        a = spann(f, 1, BILDER)
        m = dockor["moss"]
        m.location = (0.8 - 1.5 * a, 0.27, 0.02 * abs(math.sin(t * 9)))
        m.scale = (-1, 1, 1)  # han går åt vänster
        m.keyframe_insert("location", frame=f)
        m.keyframe_insert("scale", frame=f)
        kulisser[0].location.x = -1.4 + 0.6 * mjuk(spann(f, 40, 70))
        kulisser[0].keyframe_insert("location", frame=f)

for o in bpy.data.objects:
    if o.animation_data and o.animation_data.action:
        try:
            for fc in o.animation_data.action.fcurves:
                for kp in fc.keyframe_points:
                    kp.interpolation = "LINEAR"
        except AttributeError:
            pass

os.makedirs(UT, exist_ok=True)
if SCEN in ("p5_samtal", "p6_attacker", "p7_jakten") + SAGA:
    # dockornas huvuden i bilden (0–1, nerifrån), bild för bild, för pratbubblorna (compose.swift)
    import json
    from bpy_extras.object_utils import world_to_camera_view
    ankare = {d: [] for d in dockor}
    for f in range(1, BILDER + 1):
        sc.frame_set(f)
        for d, o in dockor.items():
            p = world_to_camera_view(sc, kam, o.matrix_world @ Vector((0, 0, HÖJD[d])))
            ankare[d].append([round(p.x, 4), round(p.y, 4)])
    with open(os.path.join(UT, "ankare.json"), "w") as fil:
        json.dump({"fps": 25, "dockor": ankare}, fil)
sc.render.filepath = os.path.join(UT, "")
if DEL:
    sc.frame_start, sc.frame_end = DEL
bpy.ops.render.render(animation=True)
print("klart:", SCEN, BILDER, "bilder i", UT)
