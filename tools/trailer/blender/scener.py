# -*- coding: utf-8 -*-
"""Bygger och renderar 3D-scenerna till trailern för Midsommarnattens tjuv.

Körs så här (en scen åt gången):

    Blender -b "<figurfil>" -P tools/trailer/blender/scener.py -- <scen> <utmapp> [--snabb] [--bilder 1,40,75]

Figurfilen ändras aldrig: skriptet bygger allt i minnet och sparar inget.
Bilderna skrivs som <utmapp>/0001.png, 0002.png … i 25 bilder/s, 1920×1080, PNG RGB.

--snabb   halv upplösning, få samples och varannan bild, för att titta på resultatet.
--bilder  renderar bara de angivna bilderna (för provtittning).
"""

import math
import os
import random
import sys
import time

import bmesh
import bpy
from mathutils import Euler, Matrix, Quaternion, Vector

# ---------------------------------------------------------------------------
# Argument
# ---------------------------------------------------------------------------


def läs_argument():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    snabb = False
    bilder = None
    rest = []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == "--snabb":
            snabb = True
        elif a == "--bilder":
            i += 1
            bilder = [int(x) for x in argv[i].split(",") if x]
        else:
            rest.append(a)
        i += 1
    if len(rest) != 2:
        print("Användning: ... -P scener.py -- <scen> <utmapp> [--snabb] [--bilder 1,2,3]")
        print("Scener:", ", ".join(SCENER))
        sys.exit(2)
    return rest[0], os.path.abspath(rest[1]), snabb, bilder


# ---------------------------------------------------------------------------
# Små hjälpfunktioner för rörelse
# ---------------------------------------------------------------------------


def klamra(x, a=0.0, b=1.0):
    return max(a, min(b, x))


def mjuk(t):
    """Mjuk övergång 0→1 (smoothstep)."""
    t = klamra(t)
    return t * t * (3 - 2 * t)


def mjukare(t):
    t = klamra(t)
    return t * t * t * (t * (t * 6 - 15) + 10)


def spann(f, a, b):
    """Var i intervallet [a, b] bild f ligger, som 0..1."""
    if b == a:
        return 1.0 if f >= b else 0.0
    return klamra((f - a) / (b - a))


def blanda(a, b, t):
    return a + (b - a) * t


def studs(t):
    """Går 0→1 med en liten översväng, som när något hoppar upp."""
    t = klamra(t)
    s = 1.70158
    t -= 1
    return t * t * ((s + 1) * t + s) + 1


def nyckla(ob, f, loc=True, rot=True, skala=False):
    if loc:
        ob.keyframe_insert("location", frame=f)
    if rot:
        if ob.rotation_mode == "QUATERNION":
            ob.keyframe_insert("rotation_quaternion", frame=f)
        else:
            ob.keyframe_insert("rotation_euler", frame=f)
    if skala:
        ob.keyframe_insert("scale", frame=f)


def matris(loc, rot):
    return Matrix.LocRotScale(Vector(loc), Euler(rot, "XYZ"), None)


# ---------------------------------------------------------------------------
# Scen, samling och material
# ---------------------------------------------------------------------------

KULISSER = None
KONTUR = None


def samling():
    global KULISSER
    if KULISSER is None:
        KULISSER = bpy.data.collections.new("Kulisser")
        bpy.context.scene.collection.children.link(KULISSER)
    return KULISSER


def länka(ob):
    samling().objects.link(ob)
    return ob


def principled(m):
    for n in m.node_tree.nodes:
        if n.type == "BSDF_PRINCIPLED":
            return n
    raise RuntimeError("Ingen Principled BSDF i " + m.name)


def nytt_material(namn):
    m = bpy.data.materials.new(namn)
    if m.node_tree is None:
        m.use_nodes = True
    return m


def mat_enkel(namn, färg, rå=0.8, glöd=None, glödstyrka=0.0, metall=0.0):
    m = nytt_material(namn)
    b = principled(m)
    b.inputs["Base Color"].default_value = (*färg, 1.0)
    b.inputs["Roughness"].default_value = rå
    b.inputs["Metallic"].default_value = metall
    if glöd is not None:
        b.inputs["Emission Color"].default_value = (*glöd, 1.0)
        b.inputs["Emission Strength"].default_value = glödstyrka
    m.diffuse_color = (*färg, 1.0)
    return m


def _ramp(nt, färger):
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    el = ramp.color_ramp.elements
    while len(el) > len(färger):
        el.remove(el[-1])
    while len(el) < len(färger):
        el.new(0.5)
    for i, (pos, f) in enumerate(färger):
        el[i].position = pos
        el[i].color = (*f, 1.0)
    return ramp


def mat_brus(namn, f1, f2, skala=4.0, rå=0.85, detalj=4.0, bula=0.0, glöd=None, glödstyrka=0.0):
    """Procedurellt material: brus som blandar två färger (gräs, sten, bark, mossa)."""
    m = nytt_material(namn)
    nt = m.node_tree
    b = principled(m)
    tk = nt.nodes.new("ShaderNodeTexCoord")
    br = nt.nodes.new("ShaderNodeTexNoise")
    br.inputs["Scale"].default_value = skala
    br.inputs["Detail"].default_value = detalj
    ramp = _ramp(nt, [(0.3, f1), (0.7, f2)])
    nt.links.new(tk.outputs["Object"], br.inputs["Vector"])
    nt.links.new(br.outputs["Fac"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
    b.inputs["Roughness"].default_value = rå
    if bula > 0:
        bu = nt.nodes.new("ShaderNodeBump")
        bu.inputs["Strength"].default_value = bula
        nt.links.new(br.outputs["Fac"], bu.inputs["Height"])
        nt.links.new(bu.outputs["Normal"], b.inputs["Normal"])
    if glöd is not None:
        b.inputs["Emission Color"].default_value = (*glöd, 1.0)
        b.inputs["Emission Strength"].default_value = glödstyrka
    m.diffuse_color = (*f1, 1.0)
    return m


def mat_bräder(namn, f1, f2, skala=6.0, rå=0.75, riktning="X"):
    """Procedurella bräder: ränder (lockpanel, golv, bordsskiva) med lite brus."""
    m = nytt_material(namn)
    nt = m.node_tree
    b = principled(m)
    tk = nt.nodes.new("ShaderNodeTexCoord")
    våg = nt.nodes.new("ShaderNodeTexWave")
    våg.wave_type = "BANDS"
    våg.bands_direction = riktning
    våg.wave_profile = "SAW"
    våg.inputs["Scale"].default_value = skala
    våg.inputs["Distortion"].default_value = 0.6
    våg.inputs["Detail"].default_value = 1.5
    br = nt.nodes.new("ShaderNodeTexNoise")
    br.inputs["Scale"].default_value = 18.0
    mix = nt.nodes.new("ShaderNodeMath")
    mix.operation = "MULTIPLY_ADD"
    mix.inputs[1].default_value = 0.7
    nt.links.new(tk.outputs["Object"], våg.inputs["Vector"])
    nt.links.new(tk.outputs["Object"], br.inputs["Vector"])
    nt.links.new(våg.outputs["Fac"], mix.inputs[0])
    nt.links.new(br.outputs["Fac"], mix.inputs[2])
    ramp = _ramp(nt, [(0.35, f1), (0.95, f2)])
    nt.links.new(mix.outputs["Value"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
    b.inputs["Roughness"].default_value = rå
    m.diffuse_color = (*f1, 1.0)
    return m


def mat_vatten(namn):
    m = nytt_material(namn)
    nt = m.node_tree
    b = principled(m)
    b.inputs["Base Color"].default_value = (0.03, 0.07, 0.14, 1.0)
    b.inputs["Roughness"].default_value = 0.06
    tk = nt.nodes.new("ShaderNodeTexCoord")
    br = nt.nodes.new("ShaderNodeTexNoise")
    br.inputs["Scale"].default_value = 3.0
    br.inputs["Detail"].default_value = 2.0
    bu = nt.nodes.new("ShaderNodeBump")
    bu.inputs["Strength"].default_value = 0.08
    nt.links.new(tk.outputs["Object"], br.inputs["Vector"])
    nt.links.new(br.outputs["Fac"], bu.inputs["Height"])
    nt.links.new(bu.outputs["Normal"], b.inputs["Normal"])
    m.diffuse_color = (0.03, 0.07, 0.14, 1.0)
    return m


def mat_skärm(namn, färger, styrka=3.0, rutor=True):
    """En lysande skärm: en lodrät färgskala (himmel och mark) med lite pixelrutor."""
    m = nytt_material(namn)
    nt = m.node_tree
    b = principled(m)
    tk = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tk.outputs["Generated"], sep.inputs["Vector"])
    ramp = _ramp(nt, färger)
    # Plattan är byggd i sitt eget XY-plan, så höjdled på skärmen är Y.
    nt.links.new(sep.outputs["Y"], ramp.inputs["Fac"])
    färg = ramp.outputs["Color"]
    if rutor:
        tegel = nt.nodes.new("ShaderNodeTexBrick")
        tegel.inputs["Scale"].default_value = 9.0
        tegel.inputs["Mortar Size"].default_value = 0.0
        tegel.inputs["Color1"].default_value = (1.0, 1.0, 1.0, 1.0)
        tegel.inputs["Color2"].default_value = (0.82, 0.86, 0.9, 1.0)
        nt.links.new(tk.outputs["Generated"], tegel.inputs["Vector"])
        mult = nt.nodes.new("ShaderNodeMix")
        mult.data_type = "RGBA"
        mult.blend_type = "MULTIPLY"
        mult.inputs["Factor"].default_value = 0.35
        nt.links.new(ramp.outputs["Color"], mult.inputs["A"])
        nt.links.new(tegel.outputs["Color"], mult.inputs["B"])
        färg = mult.outputs["Result"]
    # Skärmen lyser själv; grundfärgen är svart så att rumsljuset inte bleker den.
    b.inputs["Base Color"].default_value = (0.0, 0.0, 0.0, 1.0)
    nt.links.new(färg, b.inputs["Emission Color"])
    b.inputs["Emission Strength"].default_value = styrka
    b.inputs["Roughness"].default_value = 0.6
    m.diffuse_color = (*färger[-1][1], 1.0)
    return m


# ---------------------------------------------------------------------------
# Former (alla byggs med skala 1, så att konturen blir jämn)
# ---------------------------------------------------------------------------


def _till_objekt(namn, bm, mat, kontur, plats, rot, mjukt=False):
    me = bpy.data.meshes.new(namn)
    bm.to_mesh(me)
    bm.free()
    if mjukt:
        for p in me.polygons:
            p.use_smooth = True
    ob = länka(bpy.data.objects.new(namn, me))
    ob.location = plats
    ob.rotation_euler = rot
    me.materials.append(mat)
    if kontur:
        sätt_kontur(ob, kontur)
    return ob


def sätt_kontur(ob, tjocklek):
    """Samma tecknade kontur som figurerna: ett utåtvänt skal med materialet Kontur."""
    if KONTUR.name not in [m.name for m in ob.data.materials if m]:
        ob.data.materials.append(KONTUR)
    mod = ob.modifiers.new("Kontur", "SOLIDIFY")
    mod.thickness = -tjocklek
    mod.offset = -1.0
    mod.use_flip_normals = True
    mod.material_offset = 1
    mod.use_even_offset = False


def låda(namn, mått, plats, mat, rot=(0, 0, 0), kontur=0.02):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector((v.co.x * mått[0], v.co.y * mått[1], v.co.z * mått[2]))
    return _till_objekt(namn, bm, mat, kontur, plats, rot)


def låda_hörn(namn, minsta, största, mat, kontur=0.02):
    """Låda från två hörn i världen."""
    mn, mx = Vector(minsta), Vector(största)
    return låda(namn, mx - mn, (mn + mx) / 2, mat, kontur=kontur)


def cylinder(namn, r, h, plats, mat, r2=None, seg=24, rot=(0, 0, 0), kontur=0.02):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=seg,
                          radius1=r, radius2=r if r2 is None else r2, depth=h)
    return _till_objekt(namn, bm, mat, kontur, plats, rot, mjukt=True)


def klot(namn, r, plats, mat, skala=(1, 1, 1), kontur=0.02, seg=20):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=max(8, seg // 2), radius=r)
    for v in bm.verts:
        v.co = Vector((v.co.x * skala[0], v.co.y * skala[1], v.co.z * skala[2]))
    return _till_objekt(namn, bm, mat, kontur, plats, (0, 0, 0), mjukt=True)


def platta(namn, bredd, höjd, plats, mat, rot=(math.pi / 2, 0, 0), kontur=0.0):
    """En platt rektangel (skärm, fönsterruta). Står upprätt och vetter mot −Y som standard."""
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=0.5)
    for v in bm.verts:
        v.co = Vector((v.co.x * bredd, v.co.y * höjd, 0))
    bmesh.ops.reverse_faces(bm, faces=bm.faces)
    return _till_objekt(namn, bm, mat, kontur, plats, rot)


def prisma(namn, längd, bredd, höjd, plats, mat, kontur=0.03):
    """Ett sadeltak: ett liggande trekantsprisma längs X."""
    bm = bmesh.new()
    l2, b2 = längd / 2, bredd / 2
    p = [(-l2, -b2, 0), (-l2, b2, 0), (-l2, 0, höjd), (l2, -b2, 0), (l2, b2, 0), (l2, 0, höjd)]
    v = [bm.verts.new(x) for x in p]
    bm.faces.new((v[0], v[2], v[1]))
    bm.faces.new((v[3], v[4], v[5]))
    bm.faces.new((v[0], v[3], v[5], v[2]))
    bm.faces.new((v[1], v[2], v[5], v[4]))
    bm.faces.new((v[0], v[1], v[4], v[3]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return _till_objekt(namn, bm, mat, kontur, plats, (0, 0, 0))


def ring(namn, r_stor, r_liten, plats, mat, rot=(0, 0, 0), kontur=0.015):
    bm = bmesh.new()
    seg, sseg = 32, 10
    rader = []
    for i in range(seg):
        a = 2 * math.pi * i / seg
        rad = []
        for j in range(sseg):
            b = 2 * math.pi * j / sseg
            r = r_stor + r_liten * math.cos(b)
            rad.append(bm.verts.new((r * math.cos(a), r * math.sin(a), r_liten * math.sin(b))))
        rader.append(rad)
    for i in range(seg):
        for j in range(sseg):
            a, b = rader[i][j], rader[(i + 1) % seg][j]
            c, d = rader[(i + 1) % seg][(j + 1) % sseg], rader[i][(j + 1) % sseg]
            bm.faces.new((a, b, c, d))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return _till_objekt(namn, bm, mat, kontur, plats, rot, mjukt=True)


def ljus(namn, typ, plats, energi, färg=(1, 1, 1), storlek=0.1, mot=None, skugga=True):
    """Ett ljus. Ytljus riktas mot punkten mot."""
    d = bpy.data.lights.new(namn, typ)
    d.energy = energi
    d.color = färg
    if typ == "AREA":
        d.size = storlek
    elif typ in ("POINT", "SPOT"):
        d.shadow_soft_size = storlek
    d.use_shadow = skugga
    ob = länka(bpy.data.objects.new(namn, d))
    ob.location = plats
    if mot is not None:
        ob.rotation_euler = (Vector(mot) - Vector(plats)).to_track_quat("-Z", "Y").to_euler()
    return ob


def ny_tom(namn, plats=(0, 0, 0)):
    ob = länka(bpy.data.objects.new(namn, None))
    ob.location = plats
    ob.empty_display_size = 0.1
    return ob


def koppla(barn, förälder):
    """Gör barn till barn av förälder utan att barnet flyttar sig i världen."""
    bpy.context.view_layer.update()
    mv = barn.matrix_world.copy()
    barn.parent = förälder
    barn.matrix_parent_inverse = förälder.matrix_world.inverted()
    barn.matrix_basis = mv


# ---------------------------------------------------------------------------
# Kamera, himmel och ljus
# ---------------------------------------------------------------------------


def ny_kamera(lins=38.0):
    d = bpy.data.cameras.new("Trailerkamera")
    d.lens = lins
    d.clip_start = 0.05
    d.clip_end = 300
    kam = länka(bpy.data.objects.new("Trailerkamera", d))
    sikte = ny_tom("Kamerasikte")
    c = kam.constraints.new("TRACK_TO")
    c.target = sikte
    c.track_axis = "TRACK_NEGATIVE_Z"
    c.up_axis = "UP_Y"
    bpy.context.scene.camera = kam
    return kam, sikte


def kamera_bild(kam, sikte, f, pos, mål):
    kam.location = pos
    sikte.location = mål
    nyckla(kam, f, rot=False)
    nyckla(sikte, f, rot=False)


def himmel(färger, styrka=1.0):
    """Världen som en färgskala från horisonten (0) och uppåt (1)."""
    w = bpy.data.worlds.new("Trailerhimmel")
    if w.node_tree is None:
        w.use_nodes = True
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    ut = nt.nodes.new("ShaderNodeOutputWorld")
    bg = nt.nodes.new("ShaderNodeBackground")
    tk = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    ramp = _ramp(nt, färger)
    nt.links.new(tk.outputs["Generated"], sep.inputs["Vector"])
    nt.links.new(sep.outputs["Z"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], bg.inputs["Color"])
    bg.inputs["Strength"].default_value = styrka
    nt.links.new(bg.outputs["Background"], ut.inputs["Surface"])
    bpy.context.scene.world = w
    return w


def natthimmel(styrka=1.0):
    # Ljus midsommarnatt: rosa skimmer vid horisonten, blått uppåt.
    return himmel([(0.00, (0.75, 0.50, 0.55)),
                   (0.04, (0.40, 0.42, 0.75)),
                   (0.25, (0.16, 0.24, 0.60)),
                   (1.00, (0.04, 0.07, 0.25))], styrka)


def dagshimmel(styrka=1.0):
    # Ljus, neutral bakgrund för scenerna där figurerna visas upp.
    return himmel([(0.00, (0.92, 0.86, 0.80)),
                   (0.15, (0.72, 0.80, 0.92)),
                   (1.00, (0.45, 0.60, 0.85))], styrka)


def måne(energi=1.0, rot=(0.95, 0.0, -0.5), färg=(0.40, 0.55, 1.0)):
    """Återanvänder filens sol som blått nattljus."""
    s = bpy.data.objects["Light"]
    s.data.energy = energi
    s.data.color = färg
    s.rotation_euler = rot
    s.hide_render = False
    return s


# ---------------------------------------------------------------------------
# Figurerna
# ---------------------------------------------------------------------------

# Figurens tomma objekt och var figuren står i x-led i filen (alla tittar mot −Y).
FIGURER = {
    "lasse": ("Pappa Lasse", -2.0),
    "majken": ("Majken", -0.75),
    "stina": ("Stina", 0.35),
    "lurven": ("Mosslurven", 1.95),
}


def figurdelar(nyckel):
    tom = bpy.data.objects[FIGURER[nyckel][0]]
    return [tom] + list(tom.children_recursive)


def dölj_allt():
    """Döljer filens egna saker: figurerna, ängen, lyktljuset och den gamla kameran."""
    for k in FIGURER:
        for o in figurdelar(k):
            o.hide_render = True
    for n in ("Äng", "Cube", "Lyktljus", "Camera"):
        o = bpy.data.objects.get(n)
        if o:
            o.hide_render = True


def ta_fram(nyckel):
    """Visar en figur och sätter den på en bärare i figurens mitt, vid fötterna.
    Bärarens läge och vridning styr sedan hela figuren."""
    namn, cx = FIGURER[nyckel]
    tom = bpy.data.objects[namn]
    bär = ny_tom(namn + " bärare", (cx, 0, 0))
    koppla(tom, bär)
    for o in figurdelar(nyckel):
        o.hide_render = False
    if nyckel == "stina":
        lj = bpy.data.objects["Lyktljus"]
        koppla(lj, tom)
        lj.hide_render = False
    return bär


def led(namn, tom, punkt, delar):
    """En led (tom) i världspunkten punkt, med delarna som barn. Vrid leden för att röra delarna."""
    e = ny_tom(namn, punkt)
    koppla(e, tom)
    for d in delar:
        koppla(bpy.data.objects[d], e)
    return e


def namn_som_börjar(tom, prefix):
    return [c.name for c in tom.children if c.name.startswith(prefix)]


# Mosslurvens viloläge för speldosan (mitten av dosan, i filen).
DOSA_VILA = Vector((1.95, -0.66, 1.0))
GÅNGJÄRN = Vector((1.95, -0.594, 1.125))
LOCK_STÄNGT = 1.92  # radianer runt gångjärnet


class Lurv:
    """Mosslurven med leder: huvud, armar, ben, svans, och speldosan på en egen bärare."""

    def __init__(self, med_mun=False):
        self.bär = ta_fram("lurven")
        tom = bpy.data.objects["Mosslurven"]
        self.tom = tom
        bpy.context.view_layer.update()
        huvud = ["Huvud.003", "Mössmossa", "Näsa.001", "Näsborre", "Näsborre.001", "Näsknöl",
                 "Näsrygg", "Pupill.006", "Pupill.007", "Öga.006", "Öga.007", "Ögonbryn",
                 "Ögonbryn.001", "Öra", "Öra.001"] + namn_som_börjar(tom, "Svamp")
        # Speldosan lossas från figuren och får en egen bärare, så att den kan stå på trappan.
        self.dosa = ny_tom("Dosbärare", DOSA_VILA)
        self.dosa.rotation_mode = "QUATERNION"
        for d in ("Speldosa", "Beslag", "Beslag.001", "Ring"):
            koppla(bpy.data.objects[d], self.dosa)
        self.gångjärn = ny_tom("Gångjärn", GÅNGJÄRN)
        koppla(self.gångjärn, self.dosa)
        koppla(bpy.data.objects["Lock"], self.gångjärn)
        # Ett varmt sken ur den öppna dosan (musiken).
        self.dosglöd = ljus("Dosglöd", "POINT", DOSA_VILA + Vector((0, 0, 0.16)), 0.0,
                            (1.0, 0.75, 0.4), 0.05, skugga=False)
        koppla(self.dosglöd, self.dosa)

        self.huvud = led("Lurv huvud", tom, (1.95, -0.15, 1.5), huvud)
        self.arm_v = led("Lurv arm v", tom, (1.60, -0.15, 1.42), ["Arm.006", "Hand.006"])
        self.arm_h = led("Lurv arm h", tom, (2.30, -0.15, 1.42), ["Arm.007", "Hand.007"])
        self.ben_v = led("Lurv ben v", tom, (1.75, 0.0, 0.48), ["Ben.006", "Fot"])
        self.ben_h = led("Lurv ben h", tom, (2.15, 0.0, 0.48), ["Ben.007", "Fot.001"])
        self.svans = led("Lurv svans", tom, (1.36, 0.30, 0.58), namn_som_börjar(tom, "Svans"))
        for e in (self.arm_v, self.arm_h):
            e.rotation_mode = "QUATERNION"
        self.bryn = [bpy.data.objects["Ögonbryn"], bpy.data.objects["Ögonbryn.001"]]
        self.pupiller = [bpy.data.objects["Pupill.006"], bpy.data.objects["Pupill.007"]]
        self.vila = {o.name: (o.location.copy(), o.rotation_euler.copy())
                     for o in self.bryn + self.pupiller}
        self.mun = None
        if med_mun:
            self.mun = self._gör_mun()
        bpy.context.view_layer.update()
        # Armens vektor från axeln till handen i viloläge (i figurens riktning).
        self.hand_v = Vector((1.71, -0.71, 0.96)) - Vector((1.60, -0.15, 1.42))

    def _gör_mun(self):
        cu = bpy.data.curves.new("Mun", "CURVE")
        cu.dimensions = "3D"
        cu.bevel_depth = 0.008
        cu.bevel_resolution = 3
        sp = cu.splines.new("BEZIER")
        sp.bezier_points.add(2)
        for p, co in zip(sp.bezier_points, [(-0.075, 0, 0.012), (0.0, 0, -0.012), (0.075, 0, 0.012)]):
            p.co = co
            p.handle_left_type = p.handle_right_type = "AUTO"
        ob = länka(bpy.data.objects.new("Mun", cu))
        cu.materials.append(bpy.data.materials["Pupill"])
        ob.location = (1.95, -0.665, 1.512)
        koppla(ob, self.huvud)
        return ob

    def synlig(self, f, på):
        """Visar eller döljer figuren (inte dosan) från bild f."""
        for o in figurdelar("lurven"):
            if o.type in ("MESH", "CURVE") and o.parent is not None and o.parent.name not in ("Dosbärare", "Gångjärn"):
                o.hide_render = not på
                o.keyframe_insert("hide_render", frame=f)

    def bärarmatris(self):
        return matris(self.bär.location, self.bär.rotation_euler)

    def hållen_dosa(self, armlyft=0.0):
        """Var dosan sitter när han håller den med båda händerna (världsmatris).
        Dosan följer händerna när armarna lyfts, men står kvar upprätt."""
        axel = Vector((1.95, -0.15, 1.42))
        rel = Matrix.Rotation(armlyft, 3, "X") @ (DOSA_VILA - axel)
        return self.bärarmatris() @ Matrix.Translation(axel + rel - Vector((1.95, 0, 0)))

    def vänsterhand(self):
        """Världsläget för handen på arm_v (hans högra hand, till vänster i bild)."""
        m = self.bärarmatris() @ Matrix.Translation(Vector((-1.95, 0, 0)) + Vector((1.60, -0.15, 1.42)))
        q = self.arm_v.rotation_quaternion
        return m @ (q @ self.hand_v)

    def sätt_dosa(self, f, mat):
        loc, rot, _ = mat.decompose()
        self.dosa.location = loc
        self.dosa.rotation_quaternion = rot
        nyckla(self.dosa, f)

    def lock(self, f, stängt):
        self.gångjärn.rotation_euler = (LOCK_STÄNGT * stängt, 0, 0)
        nyckla(self.gångjärn, f, loc=False)
        self.dosglöd.data.energy = 4.0 * (1 - stängt)
        self.dosglöd.data.keyframe_insert("energy", frame=f)

    def pose(self, f, pos, riktning, luta=0.0, gång=None, armlyft=0.0, huvud=(0, 0, 0),
             svans=0.0, bryn=(0, 0, 0, 0), blick=(0, 0), arm_v=None, sida=0.0):
        """Sätter hela figuren för bild f och lägger nyckelbilder.
        gång: (fas, lyfthöjd) eller None. armlyft: radianer (negativ = händerna upp)."""
        hopp = 0.0
        lyft = [0.0, 0.0]
        sväng = [0.0, 0.0]
        rulla = 0.0
        if gång is not None:
            fas, höjd = gång
            for i in range(2):
                s = math.sin(fas + i * math.pi)
                lyft[i] = max(0.0, s) * höjd
                sväng[i] = -0.55 * s
            hopp = 0.05 * abs(math.sin(fas)) * (höjd / 0.25)
            rulla = 0.05 * math.sin(fas)
        self.bär.location = (pos[0], pos[1], hopp)
        self.bär.rotation_euler = (luta, rulla + sida, riktning)
        nyckla(self.bär, f)
        for i, ben in enumerate((self.ben_v, self.ben_h)):
            bas = (1.75, 0.0, 0.48) if i == 0 else (2.15, 0.0, 0.48)
            ben.location = (bas[0], bas[1], bas[2] + lyft[i] - hopp)
            ben.rotation_euler = (sväng[i] * (1 if lyft[i] > 0 else 0.4), 0, 0)
            nyckla(ben, f)
        armar = [self.arm_v, self.arm_h]
        for i, arm in enumerate(armar):
            vipp = 0.12 * math.sin((gång[0] if gång else 0) + i * math.pi) if gång else 0.0
            arm.rotation_quaternion = Euler((armlyft + vipp, 0, 0)).to_quaternion()
        if arm_v is not None:
            self.arm_v.rotation_quaternion = arm_v
        for arm in armar:
            nyckla(arm, f, loc=False)
        self.huvud.rotation_euler = huvud
        nyckla(self.huvud, f, loc=False)
        self.svans.rotation_euler = (0, 0, svans)
        nyckla(self.svans, f, loc=False)
        # Ögonbrynen: (höjning vänster, vinkel vänster, höjning höger, vinkel höger)
        for i, b in enumerate(self.bryn):
            loc, rot = self.vila[b.name]
            b.location = loc + Vector((0, 0, bryn[2 * i]))
            b.rotation_euler = (rot[0], bryn[2 * i + 1], rot[2])
            nyckla(b, f)
        for p in self.pupiller:
            loc, rot = self.vila[p.name]
            p.location = loc + Vector((blick[0], 0, blick[1]))
            nyckla(p, f, rot=False)


# ---------------------------------------------------------------------------
# Kulisser
# ---------------------------------------------------------------------------


class Material:
    pass


def gör_material(natt=True):
    M = Material()
    if natt:
        M.gräs = mat_brus("Nattgräs", (0.10, 0.22, 0.07), (0.20, 0.36, 0.11), skala=0.6, rå=0.95)
    else:
        M.gräs = mat_brus("Ljust gräs", (0.30, 0.55, 0.18), (0.45, 0.68, 0.25), skala=0.5, rå=0.95)
    M.falu = mat_bräder("Faluröd", (0.30, 0.035, 0.025), (0.45, 0.055, 0.035), skala=9.0, riktning="X")
    M.vit = mat_enkel("Knutvit", (0.85, 0.84, 0.80), 0.6)
    M.tak = mat_brus("Tak", (0.06, 0.06, 0.07), (0.12, 0.11, 0.12), skala=6, rå=0.8)
    M.sockel = mat_brus("Sockelsten", (0.30, 0.30, 0.30), (0.48, 0.47, 0.45), skala=5, rå=0.9)
    M.trä = mat_bräder("Trappträ", (0.30, 0.25, 0.20), (0.45, 0.38, 0.30), skala=14, riktning="Y")
    M.dörr = mat_bräder("Dörr", (0.06, 0.18, 0.14), (0.09, 0.25, 0.19), skala=10, riktning="X")
    M.fönsterljus = mat_enkel("Fönsterljus", (1.0, 0.6, 0.25), 0.5, (1.0, 0.55, 0.2), 1.6)
    M.vatten = mat_vatten("Tjärnvatten")
    M.sten = mat_brus("Strandsten", (0.25, 0.26, 0.28), (0.42, 0.42, 0.42), skala=3, rå=0.9)
    M.bark = mat_brus("Bark", (0.18, 0.11, 0.06), (0.30, 0.20, 0.11), skala=8, rå=0.95)
    M.barr = mat_brus("Granbarr", (0.03, 0.12, 0.05), (0.06, 0.20, 0.07), skala=4, rå=0.9)
    M.björkstam = mat_brus("Björkstam", (0.08, 0.08, 0.08), (0.85, 0.84, 0.80), skala=6, rå=0.8)
    M.löv = mat_brus("Björklöv", (0.15, 0.35, 0.08), (0.30, 0.50, 0.12), skala=5, rå=0.9)
    M.vass = mat_enkel("Vass", (0.25, 0.32, 0.12), 0.9)
    M.stubbe = mat_bräder("Stubbe", (0.22, 0.13, 0.07), (0.35, 0.22, 0.12), skala=12, riktning="Z")
    M.årsring = mat_enkel("Stubbtopp", (0.65, 0.48, 0.30), 0.8)
    M.blommor = [mat_enkel("Blomma vit", (0.9, 0.9, 0.85), 0.7),
                 mat_enkel("Blomma gul", (0.95, 0.75, 0.15), 0.7),
                 mat_enkel("Blomma lila", (0.55, 0.30, 0.75), 0.7)]
    M.stång = mat_brus("Löv på stången", (0.08, 0.25, 0.06), (0.18, 0.40, 0.10), skala=20, rå=0.9)
    return M


def mark(M, storlek=120):
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=storlek / 2)
    return _till_objekt("Mark", bm, M.gräs, 0, (0, 0, 0), (0, 0, 0))


def blomsteräng(M, mitt, radie, antal, frö=1, undvik=None):
    rnd = random.Random(frö)
    for i in range(antal):
        a = rnd.uniform(0, 2 * math.pi)
        r = radie * math.sqrt(rnd.random())
        x, y = mitt[0] + r * math.cos(a), mitt[1] + r * math.sin(a)
        if undvik and undvik(x, y):
            continue
        klot("Blomma", rnd.uniform(0.035, 0.06), (x, y, 0.05), rnd.choice(M.blommor),
             skala=(1, 1, 0.6), kontur=0.006, seg=8)


def stubbe(M, namn, plats, r=0.45, h=0.4):
    cylinder(namn, r, h, (plats[0], plats[1], h / 2), M.stubbe, r2=r * 0.92, kontur=0.02)
    cylinder(namn + " topp", r * 0.92 - 0.01, 0.01, (plats[0], plats[1], h + 0.003), M.årsring, kontur=0)
    for i in range(5):
        a = i * 2 * math.pi / 5 + 0.4
        klot(namn + " rot", 0.12, (plats[0] + r * math.cos(a), plats[1] + r * math.sin(a), 0.03),
             M.stubbe, skala=(1.6, 1.0, 0.6), kontur=0.015, seg=10)


def gran(M, x, y, h=6.0):
    cylinder("Granstam", 0.15, h * 0.3, (x, y, h * 0.15), M.bark, kontur=0.03, seg=10)
    for i, (z0, r) in enumerate([(0.12, 0.38), (0.38, 0.30), (0.60, 0.21)]):
        hh = h * 0.42
        cylinder("Gran", r * h * 0.45, hh, (x, y, h * z0 + hh / 2), M.barr, r2=0.0, kontur=0.04, seg=14)


def björk(M, x, y, h=5.0):
    cylinder("Björkstam", 0.11, h * 0.75, (x, y, h * 0.375), M.björkstam, r2=0.08, kontur=0.025, seg=10)
    for dx, dy, dz, r in [(0, 0, 0.78, 0.30), (0.35, 0.1, 0.68, 0.22), (-0.3, -0.1, 0.66, 0.22)]:
        klot("Björkkrona", r * h, (x + dx * h * 0.4, y + dy, h * dz), M.löv, skala=(1, 1, 1.15), kontur=0.04)


def midsommarstång(M, x, y):
    cylinder("Stång", 0.08, 6.0, (x, y, 3.0), M.stång, kontur=0.025, seg=12)
    låda("Tvärslå", (2.2, 0.14, 0.14), (x, y, 4.6), M.stång, kontur=0.025)
    for s in (-1, 1):
        ring("Stångring", 0.45, 0.07, (x + s * 1.0, y, 4.0), M.stång, rot=(math.pi / 2, 0, 0), kontur=0.02)


# Stugans mått (framväggen vid y = 0, vetter mot −Y).
STUGA_X = (-3.0, 3.0)
STUGA_DJUP = 4.5
SOCKEL = 0.3
VÄGG_TOPP = 2.8
DÖRR_X = 0.8
STEG_H = 0.22
STEG_D = 0.32


def fönster(M, namn, mitt_x, sill_z, bredd, höjd, y=0.0, ljust=True, sida=False):
    """Ett fönster med vita karmar, mittpost och lysande (eller mörk) ruta."""
    t = 0.07  # karmens bredd
    djup = 0.08
    cz = sill_z + höjd / 2
    if not sida:
        låda(namn + " karm ö", (bredd + 2 * t, djup, t), (mitt_x, y - djup / 2, sill_z + höjd + t / 2), M.vit, kontur=0.012)
        låda(namn + " karm u", (bredd + 2 * t + 0.08, djup + 0.06, t), (mitt_x, y - djup / 2 - 0.03, sill_z - t / 2), M.vit, kontur=0.012)
        låda(namn + " karm v", (t, djup, höjd), (mitt_x - bredd / 2 - t / 2, y - djup / 2, cz), M.vit, kontur=0.012)
        låda(namn + " karm h", (t, djup, höjd), (mitt_x + bredd / 2 + t / 2, y - djup / 2, cz), M.vit, kontur=0.012)
        låda(namn + " post", (0.05, djup * 0.8, höjd), (mitt_x, y - djup / 2, cz), M.vit, kontur=0.01)
        låda(namn + " spröjs", (bredd, djup * 0.8, 0.04), (mitt_x, y - djup / 2, sill_z + höjd * 0.62), M.vit, kontur=0.01)
        ruta = platta(namn + " ruta", bredd, höjd, (mitt_x, y - 0.01, cz), M.fönsterljus if ljust else M.tak)
    else:
        # Fönster på högra gaveln (vetter mot +X).
        låda(namn + " karm ö", (djup, bredd + 2 * t, t), (y + djup / 2, mitt_x, sill_z + höjd + t / 2), M.vit, kontur=0.012)
        låda(namn + " karm u", (djup + 0.06, bredd + 2 * t + 0.08, t), (y + djup / 2 + 0.03, mitt_x, sill_z - t / 2), M.vit, kontur=0.012)
        låda(namn + " karm v", (djup, t, höjd), (y + djup / 2, mitt_x - bredd / 2 - t / 2, cz), M.vit, kontur=0.012)
        låda(namn + " karm h", (djup, t, höjd), (y + djup / 2, mitt_x + bredd / 2 + t / 2, cz), M.vit, kontur=0.012)
        låda(namn + " post", (djup * 0.8, 0.05, höjd), (y + djup / 2, mitt_x, cz), M.vit, kontur=0.01)
        låda(namn + " spröjs", (djup * 0.8, bredd, 0.04), (y + djup / 2, mitt_x, sill_z + höjd * 0.62), M.vit, kontur=0.01)
        ruta = platta(namn + " ruta", bredd, höjd, (y + 0.01, mitt_x, cz),
                      M.fönsterljus if ljust else M.tak, rot=(math.pi / 2, 0, math.pi / 2))
    return ruta


def stuga(M, fönsterljus=True):
    x0, x1 = STUGA_X
    låda_hörn("Sockel", (x0 - 0.05, -0.05, 0), (x1 + 0.05, STUGA_DJUP + 0.05, SOCKEL), M.sockel, kontur=0.025)
    låda_hörn("Stuga", (x0, 0, SOCKEL), (x1, STUGA_DJUP, VÄGG_TOPP), M.falu, kontur=0.03)
    # Taket: sadeltak med utsprång, och vita vindskivor på gavlarna.
    tak = prisma("Tak", (x1 - x0) + 0.6, STUGA_DJUP + 0.8, 1.6,
                 ((x0 + x1) / 2, STUGA_DJUP / 2, VÄGG_TOPP), M.tak, kontur=0.03)
    vinkel = math.atan2(1.6, STUGA_DJUP / 2 + 0.4)
    lutlängd = math.hypot(1.6, STUGA_DJUP / 2 + 0.4)
    for gx in (x0 - 0.31, x1 + 0.31):
        for s in (-1, 1):
            låda("Vindskiva", (0.05, lutlängd, 0.16),
                 (gx, STUGA_DJUP / 2 + s * (STUGA_DJUP / 2 + 0.4) / 2, VÄGG_TOPP + 0.8 - 0.02),
                 M.vit, rot=(s * vinkel, 0, 0), kontur=0.012)
    # Vita knutar i hörnen och en vit takfotslist.
    for kx in (x0, x1):
        for ky in (0, STUGA_DJUP):
            låda("Knut", (0.2, 0.2, VÄGG_TOPP - SOCKEL), (kx, ky, (SOCKEL + VÄGG_TOPP) / 2), M.vit, kontur=0.015)
    låda("Takfotslist", (x1 - x0 + 0.2, 0.08, 0.16), ((x0 + x1) / 2, -0.04, VÄGG_TOPP - 0.08), M.vit, kontur=0.012)
    låda("Skorsten", (0.5, 0.5, 1.4), (-1.2, STUGA_DJUP / 2 + 0.6, VÄGG_TOPP + 1.5), M.falu, kontur=0.025)
    låda("Skorstenskrona", (0.6, 0.6, 0.12), (-1.2, STUGA_DJUP / 2 + 0.6, VÄGG_TOPP + 2.25), M.vit, kontur=0.012)
    # Dörren med vit omfattning.
    dörr_z = 3 * STEG_H
    dörr_h = 1.85
    låda("Dörr", (0.9, 0.06, dörr_h), (DÖRR_X, -0.03, dörr_z + dörr_h / 2), M.dörr, kontur=0.015)
    låda("Dörrkarm v", (0.1, 0.1, dörr_h + 0.1), (DÖRR_X - 0.5, -0.05, dörr_z + dörr_h / 2 + 0.05), M.vit, kontur=0.012)
    låda("Dörrkarm h", (0.1, 0.1, dörr_h + 0.1), (DÖRR_X + 0.5, -0.05, dörr_z + dörr_h / 2 + 0.05), M.vit, kontur=0.012)
    låda("Dörrkarm ö", (1.2, 0.12, 0.12), (DÖRR_X, -0.06, dörr_z + dörr_h + 0.1), M.vit, kontur=0.012)
    klot("Dörrvred", 0.035, (DÖRR_X + 0.32, -0.08, dörr_z + 0.95), bpy.data.materials["Guld"], kontur=0.006)
    # Trappan: tre steg upp till dörren.
    for k in range(1, 4):
        låda_hörn("Trappsteg %d" % k, (DÖRR_X - 0.62, -STEG_D * (4 - k), 0),
                  (DÖRR_X + 0.62, 0, STEG_H * k), M.trä, kontur=0.015)
    # Fönster på framsidan och på högra gaveln.
    rutor = [fönster(M, "Fönster v", -1.7, 1.15, 0.9, 1.05, ljust=fönsterljus),
             fönster(M, "Fönster h", 2.25, 1.15, 0.7, 1.05, ljust=fönsterljus),
             fönster(M, "Gavelfönster", 2.25, 1.15, 0.8, 1.05, y=x1, ljust=fönsterljus, sida=True)]
    if fönsterljus:
        # Varmt ljus som faller ut genom fönstren.
        ljus("Fönsterglöd v", "AREA", (-1.7, -0.25, 1.7), 60, (1.0, 0.62, 0.3), 0.9, mot=(-1.7, -3.0, 0.2))
        ljus("Fönsterglöd h", "AREA", (2.25, -0.25, 1.7), 45, (1.0, 0.62, 0.3), 0.7, mot=(2.25, -3.0, 0.2))
        ljus("Gavelglöd", "AREA", (x1 + 0.25, 2.25, 1.7), 50, (1.0, 0.62, 0.3), 0.8, mot=(x1 + 3.0, 2.25, 0.2))
    return rutor


def tjärn(M, mitt=(-5.2, -6.0), rx=3.4, ry=2.3):
    bm = bmesh.new()
    bmesh.ops.create_circle(bm, cap_ends=True, segments=48, radius=1.0)
    for v in bm.verts:
        v.co = Vector((v.co.x * rx, v.co.y * ry, 0))
    _till_objekt("Tjärn", bm, M.vatten, 0, (mitt[0], mitt[1], 0.015), (0, 0, 0))
    rnd = random.Random(7)
    for i in range(26):
        a = 2 * math.pi * i / 26 + rnd.uniform(-0.1, 0.1)
        s = rnd.uniform(0.12, 0.3)
        klot("Strandsten", s, (mitt[0] + (rx + 0.05) * math.cos(a), mitt[1] + (ry + 0.05) * math.sin(a), 0.0),
             M.sten, skala=(1.3, 1.0, 0.55), kontur=0.015, seg=10)
    for i in range(40):
        a = rnd.uniform(math.pi * 0.55, math.pi * 1.25)
        r = rnd.uniform(0.85, 1.0)
        x, y = mitt[0] + rx * r * math.cos(a), mitt[1] + ry * r * math.sin(a)
        h = rnd.uniform(0.6, 1.2)
        cylinder("Vass", 0.015, h, (x, y, h / 2), M.vass, r2=0.004, kontur=0.006, seg=6,
                 rot=(rnd.uniform(-0.15, 0.15), rnd.uniform(-0.15, 0.15), 0))


def tjärnmiljö(M, fönsterljus=True):
    """Hela miljön vid tjärnen: mark, stuga, trappa, tjärn, träd och stubbar."""
    mark(M)
    rutor = stuga(M, fönsterljus)
    tjärn(M)
    for x, y, h in [(-7.5, 3.0, 7.0), (-9.5, 6.5, 8.0), (6.5, 6.0, 7.5), (9.0, 2.0, 6.5),
                    (-4.5, 8.0, 7.5), (3.5, 9.5, 8.5), (12.0, 7.0, 8.0), (-12.0, 1.0, 7.0),
                    (-11.0, -6.0, 6.0), (9.5, -5.0, 6.5), (0.0, 12.0, 9.0)]:
        gran(M, x, y, h)
    for x, y, h in [(-5.8, 0.5, 5.5), (5.0, 2.5, 5.0), (-9.0, -2.5, 4.8), (6.8, -2.0, 4.5)]:
        björk(M, x, y, h)
    midsommarstång(M, -2.0, 9.0)
    stubbe(M, "Vedstubbe", (-3.8, -1.6), r=0.35, h=0.45)
    stubbe(M, "Stubbe vid tjärnen", (-2.9, -3.9), r=0.3, h=0.35)
    blomsteräng(M, (0, -3), 8.0, 160, frö=3,
                undvik=lambda x, y: (-3.2 < x < 3.2 and -1.1 < y < 4.7)
                or ((x + 5.2) / 3.6) ** 2 + ((y + 6.0) / 2.5) ** 2 < 1)
    return rutor


# ---------------------------------------------------------------------------
# Grundinställningar
# ---------------------------------------------------------------------------


def grund(antal, utmapp, snabb):
    sc = bpy.context.scene
    sc.render.fps = 25
    sc.render.fps_base = 1.0
    sc.frame_start = 1
    sc.frame_end = antal
    sc.frame_step = 2 if snabb else 1
    sc.render.resolution_x = 1920
    sc.render.resolution_y = 1080
    sc.render.resolution_percentage = 50 if snabb else 100
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGB"
    sc.render.image_settings.color_depth = "8"
    sc.render.use_file_extension = True
    sc.render.use_motion_blur = False
    sc.render.filepath = os.path.join(utmapp, "####")
    sc.eevee.taa_render_samples = 8 if snabb else 48
    try:
        sc.eevee.use_raytracing = True
    except AttributeError:
        pass
    sc.view_settings.view_transform = "AgX"
    dölj_allt()


# ---------------------------------------------------------------------------
# Scenerna
# ---------------------------------------------------------------------------

# Speldosans plats på trappan (nedersta steget) och hur den är vriden.
DOSA_TRAPPA = Vector((DÖRR_X - 0.05, -0.80, STEG_H + 0.111))
DOSA_TRAPPA_VRID = math.pi - 0.45
# Hur mycket armarna lyfts (radianer) när han bär dosan framför sig.
HÅLL_LYFT = -0.35


def dosa_på_trappan():
    return matris(DOSA_TRAPPA, (0, 0, DOSA_TRAPPA_VRID))


def b1_tjarnen(antal):
    M = gör_material()
    natthimmel(0.6)
    måne()
    tjärnmiljö(M)
    lurv = Lurv()
    kam, sikte = ny_kamera(38)
    # Mosslurven skymtar vid husknuten till höger mot slutet.
    for f in range(1, antal + 1):
        t = mjuk(spann(f, 1, antal))
        kamera_bild(kam, sikte, f, (blanda(-2.6, 0.2, t), blanda(-12.5, -5.2, t), blanda(2.5, 1.35, t)),
                    (blanda(0.0, 0.75, t), blanda(-0.4, -0.7, t), blanda(1.1, 0.55, t)))
        kik = mjuk(spann(f, 112, 132)) - 0.4 * mjuk(spann(f, 140, 150))
        lurv.synlig(f, f >= 100)
        lurv.pose(f, (blanda(4.9, 3.75, kik), 0.55), -0.5, sida=-0.22 * kik,
                  luta=0.0, svans=0.3 * math.sin(f / 5), huvud=(0, -0.25 * kik, 0.4 * kik),
                  bryn=(0.03 * kik, 0, 0.03 * kik, 0), armlyft=-0.3)
        lurv.sätt_dosa(f, dosa_på_trappan())
        lurv.lock(f, 0.0)


def b2_stolden(antal):
    M = gör_material()
    natthimmel(0.6)
    måne()
    tjärnmiljö(M)
    lurv = Lurv()
    kam, sikte = ny_kamera(38)

    # Bana: kvadratisk Bézierkurva från vänster fram till trappan.
    P0 = Vector((5.4, -2.3))
    C = Vector((DÖRR_X, -2.75))
    P1 = Vector((DÖRR_X, -1.95))
    GÅNG_SLUT = 92
    HALVSTEG = 13  # bilder per steg
    lutning = math.radians(36)

    def bana(u):
        return (1 - u) ** 2 * P0 + 2 * u * (1 - u) * C + u * u * P1

    def tangent(u):
        return 2 * (1 - u) * (C - P0) + 2 * u * (P1 - C)

    for f in range(1, antal + 1):
        kt = mjuk(spann(f, 1, antal))
        # Först brett, när han kommer från höger; sedan i profil vid trappan.
        kt = mjuk(spann(f, 30, 100))
        kamera_bild(kam, sikte, f, (blanda(-1.5, -4.6, kt), blanda(-7.2, -2.6, kt), blanda(1.8, 1.5, kt)),
                    (blanda(2.4, 0.7, kt), blanda(-2.0, -1.4, kt), blanda(1.0, 1.0, kt)))
        svans = 0.35 * math.sin(2 * math.pi * f / 28)
        if f <= GÅNG_SLUT:
            h = (f - 1) / HALVSTEG
            nh = (GÅNG_SLUT - 1) / HALVSTEG
            u = (math.floor(h) + mjuk(h - math.floor(h))) / nh
            u = klamra(u)
            p = bana(u)
            d = tangent(max(u, 0.001))
            rikt = math.atan2(d.x, -d.y)
            fas = math.pi * h
            # Höga, smygande knäsvingande steg; ingen gång i sista halvsteget.
            lurv.pose(f, p, rikt, gång=(fas, 0.26), armlyft=-0.45, svans=svans,
                      huvud=(0.05, 0, 0.15 * math.sin(fas / 2)), bryn=(0.02, 0, 0.02, 0))
            lurv.sätt_dosa(f, dosa_på_trappan())
            lurv.lock(f, 0.0)
            continue
        # Framme vid trappan: böj sig fram, ta dosan, räta på sig, stäng locket.
        luta = lutning * (mjuk(spann(f, 96, 108)) - mjuk(spann(f, 114, 128)))
        # Efter greppet lyfter han fram dosan, så att den syns när locket stängs.
        arm = blanda(-0.45, 0.0, mjuk(spann(f, 92, 104))) + HÅLL_LYFT * mjuk(spann(f, 114, 126))
        vänd = mjuk(spann(f, 138, 150))
        lurv.pose(f, P1, math.pi, luta=luta, armlyft=arm, svans=svans * (1 + vänd),
                  huvud=(0, 0, 0.9 * vänd), bryn=(0.05 * vänd, -0.15 * vänd, -0.01 * vänd, 0.1 * vänd),
                  blick=(0.006 * vänd, 0))
        w = mjuk(spann(f, 104, 112))
        hand = lurv.hållen_dosa(arm)
        trappa = dosa_på_trappan()
        la, ra, _ = trappa.decompose()
        lb, rb, _ = hand.decompose()
        mx = Matrix.LocRotScale(la.lerp(lb, w), ra.slerp(rb, w), None)
        lurv.sätt_dosa(f, mx)
        lurv.lock(f, mjuk(spann(f, 126, 137)))


def b3_leendet(antal):
    M = gör_material()
    natthimmel(0.6)
    måne(energi=1.0, rot=(1.0, 0.0, 0.5))
    tjärnmiljö(M)
    lurv = Lurv(med_mun=True)
    kam, sikte = ny_kamera(45)
    kam.data.dof.use_dof = True
    kam.data.dof.focus_object = lurv.huvud
    kam.data.dof.aperture_fstop = 2.0
    # Ett mjukt, varmt släpljus på ansiktet från fönstren bakom kameran.
    ljus("Ansiktsljus", "AREA", (DÖRR_X - 1.8, -4.6, 2.2), 70, (1.0, 0.75, 0.5), 1.5,
         mot=(DÖRR_X, -2.6, 1.8))
    ljus("Kantljus", "AREA", (DÖRR_X + 1.5, -1.2, 2.8), 80, (0.6, 0.7, 1.0), 1.0,
         mot=(DÖRR_X, -2.6, 1.6))
    pos = Vector((DÖRR_X, -2.6))
    # Handen lyfts upp och ut, bredvid huvudet (till vänster i bild).
    upp = Vector((-0.34, -0.45, 0.42))
    q_upp = lurv.hand_v.rotation_difference(upp)
    for f in range(1, antal + 1):
        kt = mjuk(spann(f, 1, antal))
        kamera_bild(kam, sikte, f, (DÖRR_X + 0.15, blanda(-5.9, -5.6, kt), 1.55),
                    (DÖRR_X - 0.12, -2.6, 1.78))
        vänd = mjukare(spann(f, 1, 22))
        rikt = blanda(math.pi - 0.55, 0.0, vänd)
        lyft = mjuk(spann(f, 16, 32))
        q = Quaternion().slerp(q_upp, lyft)
        sned = mjuk(spann(f, 26, 40))
        vift = math.sin(2 * math.pi * spann(f, 48, 66) * 2) * 0.025 * (1 - spann(f, 62, 70))
        lurv.pose(f, pos, rikt, armlyft=HÅLL_LYFT * (1 - lyft), arm_v=q, svans=0.4 * math.sin(2 * math.pi * f / 22),
                  huvud=(0.0, 0.2 * sned, 0.1 * sned - 0.4 * (1 - vänd)),
                  bryn=(0.05 * sned + vift, 0.22 * sned, -0.025 * sned, 0.25 * sned),
                  blick=(-0.005 * sned, 0.002 * sned))
        # Dosan följer från båda händerna upp till handen bredvid huvudet.
        hand = lurv.hållen_dosa(HÅLL_LYFT)
        lb, rb, _ = hand.decompose()
        hp = lurv.vänsterhand() + Vector((0, 0, 0.17))
        mx = Matrix.LocRotScale(lb.lerp(hp, lyft), rb, None)
        lurv.sätt_dosa(f, mx)
        lurv.lock(f, 1.0)
        # Munnen: från rak till snett leende.
        lurv.mun.rotation_euler = (0, -0.35 * sned, 0)
        lurv.mun.scale = (1.0 + 0.15 * sned, 1, 1 + 0.6 * sned)
        nyckla(lurv.mun, f, loc=False, skala=True)


def b4_fonstret(antal):
    M = gör_material()
    natthimmel(0.5)
    måne(energi=0.8, rot=(1.1, 0.0, -0.6))
    mark(M)
    # En bit av stugans vägg med ett riktigt hål för fönstret.
    ox0, ox1, oz0, oz1 = -0.95, 0.95, 1.2, 2.5
    tj = 0.15
    låda_hörn("Vägg v", (-4, 0, 0), (ox0, tj, 3.2), M.falu, kontur=0.02)
    låda_hörn("Vägg h", (ox1, 0, 0), (4, tj, 3.2), M.falu, kontur=0.02)
    låda_hörn("Vägg u", (ox0, 0, 0), (ox1, tj, oz0), M.falu, kontur=0.02)
    låda_hörn("Vägg ö", (ox0, 0, oz1), (ox1, tj, 3.2), M.falu, kontur=0.02)
    låda_hörn("Sockel", (-4, -0.04, 0), (4, tj + 0.04, 0.3), M.sockel, kontur=0.02)
    låda("Knut", (0.2, 0.2, 3.2), (-2.9, 0.0, 1.6), M.vit, kontur=0.015)
    # Karmen, mittposten och fönsterbrädan.
    k = 0.08
    låda_hörn("Karm v", (ox0 - k, -0.05, oz0 - k), (ox0, tj, oz1 + k), M.vit, kontur=0.012)
    låda_hörn("Karm h", (ox1, -0.05, oz0 - k), (ox1 + k, tj, oz1 + k), M.vit, kontur=0.012)
    låda_hörn("Karm ö", (ox0 - k, -0.05, oz1), (ox1 + k, tj, oz1 + k), M.vit, kontur=0.012)
    låda_hörn("Fönsterbleck", (ox0 - k - 0.05, -0.14, oz0 - k), (ox1 + k + 0.05, tj, oz0), M.vit, kontur=0.012)
    låda_hörn("Mittpost", (-0.035, 0.03, oz0), (0.035, 0.08, oz1), M.vit, kontur=0.01)
    låda_hörn("Spröjs", (ox0, 0.03, 2.27), (ox1, 0.08, 2.31), M.vit, kontur=0.01)
    # Rummet innanför.
    tapet = mat_bräder("Tapet", (0.55, 0.38, 0.22), (0.70, 0.50, 0.30), skala=14, riktning="X")
    golv = mat_bräder("Golv", (0.30, 0.20, 0.12), (0.42, 0.30, 0.18), skala=10, riktning="Y")
    låda_hörn("Bakvägg", (-3, 3.0, 0), (3, 3.2, 3.2), tapet, kontur=0)
    låda_hörn("Sidovägg v", (-3.2, tj, 0), (-3.0, 3.2, 3.2), tapet, kontur=0)
    låda_hörn("Sidovägg h", (3.0, tj, 0), (3.2, 3.2, 3.2), tapet, kontur=0)
    låda_hörn("Innertak", (-3.2, tj, 3.2), (3.2, 3.2, 3.3), tapet, kontur=0)
    låda_hörn("Golvet", (-3.2, tj, 0), (3.2, 3.2, 0.02), golv, kontur=0)
    tavla = mat_enkel("Tavla", (0.25, 0.35, 0.55), 0.6)
    låda("Tavla", (0.6, 0.04, 0.45), (0.9, 2.98, 2.2), tavla, kontur=0.01)
    lampskärm = mat_enkel("Lampskärm", (1.0, 0.85, 0.6), 0.6, (1.0, 0.7, 0.35), 0.0)
    cylinder("Lampa", 0.25, 0.22, (-0.6, 1.9, 2.9), lampskärm, r2=0.12, kontur=0.01)
    rumsljus = ljus("Rumsljus", "POINT", (-0.4, 1.6, 2.6), 0.0, (1.0, 0.68, 0.35), 0.4)
    fyll = ljus("Fönsterfyll", "AREA", (0, 0.35, 2.6), 0.0, (1.0, 0.7, 0.4), 1.5, mot=(0, 1.0, 1.7))
    # Ett svagt blått månljus mot väggen, så att den aldrig blir svart.
    ljus("Månfyll", "AREA", (1.5, -3.5, 3.5), 30, (0.55, 0.65, 1.0), 4.0, mot=(0, 0, 1.5))
    # Figurerna innanför fönstret: bara huvudena syns.
    plats = {"lasse": (-0.50, 1.15, 0.30), "majken": (0.30, 0.95, 0.52), "stina": (0.78, 0.75, 0.43)}
    start = {"lasse": 26, "majken": 31, "stina": 36}
    bärare = {k: ta_fram(k) for k in plats}
    lyktljus = bpy.data.objects["Lyktljus"]
    kam, sikte = ny_kamera(38)
    pupiller = {"lasse": ["Pupill", "Pupill.001"], "majken": ["Pupill.002", "Pupill.003"],
                "stina": ["Pupill.004", "Pupill.005"]}
    pvila = {n: bpy.data.objects[n].location.copy() for v in pupiller.values() for n in v}
    for f in range(1, antal + 1):
        kt = mjuk(spann(f, 1, antal))
        kamera_bild(kam, sikte, f, (0.05, blanda(-3.4, -3.0, kt), 1.85), (0.05, 0.0, 1.85))
        # Ljuset tänds med ett litet flimmer vid bild 16–21.
        if f < 16:
            på = 0.0
        elif f < 22:
            på = [0.6, 0.1, 0.9, 0.3, 1.0, 0.9][f - 16]
        else:
            på = 1.0
        rumsljus.data.energy = 260 * på
        rumsljus.data.keyframe_insert("energy", frame=f)
        fyll.data.energy = 80 * på
        fyll.data.keyframe_insert("energy", frame=f)
        n = principled(lampskärm).inputs["Emission Strength"]
        n.default_value = 4.0 * på
        n.keyframe_insert("default_value", frame=f)
        lyktljus.data.energy = 15 * på
        lyktljus.data.keyframe_insert("energy", frame=f)
        for k, (x, y, z) in plats.items():
            cx = FIGURER[k][1]
            s = start[k]
            upp = studs(spann(f, s, s + 9))
            gung = 0.03 * math.sin(2 * math.pi * (f - s) / 40) * spann(f, s + 9, s + 20)
            b = bärare[k]
            b.location = (x, y, blanda(z - 1.35, z, upp))
            b.rotation_euler = (0, gung, 0)
            nyckla(b, f)
            # Ögonen tittar ut åt sidorna och sedan rakt fram.
            blick = 0.012 * math.sin(2 * math.pi * spann(f, s + 12, s + 40)) * (1 if k != "majken" else -1)
            for pn in pupiller[k]:
                p = bpy.data.objects[pn]
                p.location = pvila[pn] + Vector((blick, 0, 0))
                nyckla(p, f, rot=False)


def b5_snurr(antal, nyckel):
    M = gör_material(natt=False)
    dagshimmel(1.0)
    måne(energi=3.2, rot=(0.85, 0.0, -0.6), färg=(1.0, 0.96, 0.9))
    mark(M)
    stubbe(M, "Stubbe", (0, 0))
    blomsteräng(M, (0, 1), 7.0, 140, frö=5, undvik=lambda x, y: x * x + y * y < 0.7)
    for x, y, h in [(-6, 12, 7), (5, 14, 8), (-12, 18, 8), (11, 10, 6)]:
        gran(M, x, y, h)
    björk(M, -9, 6, 5)
    björk(M, 8.5, 5, 4.5)
    bär = ta_fram(nyckel)
    if nyckel == "stina":
        lj = bpy.data.objects["Lyktljus"]
        lj.data.energy = 10
    höjd = {"lasse": 2.4, "majken": 1.95, "stina": 2.1}[nyckel]
    avstånd = (höjd / 0.85) / 2 / math.tan(math.atan(10.125 / 38))
    kam, sikte = ny_kamera(38)
    for f in range(1, antal + 1):
        kamera_bild(kam, sikte, f, (0, -avstånd, höjd * 0.62), (0, 0, höjd * 0.5))
        v = mjukare(spann(f, 4, antal - 4))
        bär.location = (0, 0, 0.4)
        bär.rotation_euler = (0, 0, 2 * math.pi * v)
        nyckla(bär, f)


def b5_lasse(antal):
    b5_snurr(antal, "lasse")


def b5_majken(antal):
    b5_snurr(antal, "majken")


def b5_stina(antal):
    b5_snurr(antal, "stina")


def b6_tre(antal):
    M = gör_material(natt=False)
    dagshimmel(1.0)
    måne(energi=3.2, rot=(0.85, 0.0, -0.6), färg=(1.0, 0.96, 0.9))
    mark(M)
    xs = {"lasse": -1.45, "majken": 0.0, "stina": 1.45}
    for k, x in xs.items():
        stubbe(M, "Stubbe " + k, (x, 0))
    blomsteräng(M, (0, 1), 8.0, 180, frö=9,
                undvik=lambda x, y: min((x - a) ** 2 + y * y for a in xs.values()) < 0.7)
    for x, y, h in [(-6, 12, 7), (5, 14, 8), (-12, 18, 8), (11, 10, 6)]:
        gran(M, x, y, h)
    björk(M, -9, 6, 5)
    björk(M, 8.5, 5, 4.5)
    bärare = {k: ta_fram(k) for k in xs}
    bpy.data.objects["Lyktljus"].data.energy = 10
    kam, sikte = ny_kamera(38)
    for f in range(1, antal + 1):
        t = mjuk(spann(f, 1, antal))
        # Kameran åker bakåt; figurerna hålls i de övre två tredjedelarna.
        kamera_bild(kam, sikte, f, (0, blanda(-6.3, -7.6, t), blanda(1.3, 1.35, t)),
                    (0, 0, blanda(0.98, 1.0, t)))
        for i, (k, x) in enumerate(xs.items()):
            b = bärare[k]
            b.location = (x, 0, 0.4)
            b.rotation_euler = (0, 0.03 * math.sin(2 * math.pi * f / 50 + i * 2.0),
                                0.12 * math.sin(2 * math.pi * f / 60 + i))
            nyckla(b, f)


def b7_datorer(antal):
    M = gör_material()
    himmel([(0.0, (0.35, 0.22, 0.15)), (1.0, (0.20, 0.13, 0.09))], 0.25)
    måne(energi=0.0)
    tapet = mat_bräder("Tapet", (0.50, 0.30, 0.16), (0.62, 0.40, 0.22), skala=16, riktning="X")
    golv = mat_bräder("Golv", (0.25, 0.16, 0.09), (0.38, 0.26, 0.15), skala=8, riktning="Y")
    bord = mat_bräder("Bordsskiva", (0.38, 0.22, 0.11), (0.55, 0.34, 0.17), skala=7, riktning="Y")
    beige = mat_brus("Macbeige", (0.62, 0.55, 0.41), (0.66, 0.59, 0.45), skala=30, rå=0.6)
    beige_mörk = mat_enkel("Macbeige mörk", (0.36, 0.32, 0.25), 0.6)
    svart = mat_enkel("Skärmram", (0.03, 0.03, 0.035), 0.4)
    silver = mat_brus("Aluminium", (0.55, 0.57, 0.60), (0.60, 0.62, 0.65), skala=40, rå=0.35)
    principled(silver).inputs["Metallic"].default_value = 0.6
    tangent = mat_enkel("Tangent", (0.12, 0.12, 0.13), 0.5)
    mac_skärm = mat_skärm("Macskärm", [(0.0, (0.03, 0.20, 0.03)), (0.28, (0.06, 0.30, 0.04)),
                                       (0.3, (0.20, 0.35, 0.65)), (1.0, (0.05, 0.12, 0.45))], 0.8)
    lap_skärm = mat_skärm("Laptopskärm", [(0.0, (0.02, 0.15, 0.05)), (0.25, (0.05, 0.25, 0.06)),
                                          (0.27, (0.30, 0.18, 0.50)), (1.0, (0.05, 0.05, 0.30))], 0.8)

    # Rummet.
    låda_hörn("Golv", (-4, -4, -0.02), (4, 2, 0), golv, kontur=0)
    låda_hörn("Bakvägg", (-4, 1.2, 0), (4, 1.4, 3), tapet, kontur=0)
    låda_hörn("Sidovägg", (-2.6, -4, 0), (-2.4, 1.4, 3), tapet, kontur=0)
    # Ett fönster mot den blå sommarnatten.
    natt = mat_enkel("Nattfönster", (0.3, 0.4, 0.7), 0.5, (0.35, 0.45, 0.85), 1.5)
    platta("Nattruta", 0.9, 0.8, (-1.4, 1.19, 1.75), natt)
    låda_hörn("Fönsterkarm", (-1.9, 1.15, 1.3), (-0.9, 1.2, 1.35), M.vit, kontur=0.01)
    låda_hörn("Fönsterkarm ö", (-1.9, 1.15, 2.15), (-0.9, 1.2, 2.2), M.vit, kontur=0.01)
    låda_hörn("Fönsterpost", (-1.43, 1.15, 1.35), (-1.37, 1.18, 2.15), M.vit, kontur=0.01)
    # Bordet.
    BZ = 0.75
    låda_hörn("Bordsskiva", (-1.1, -0.55, BZ - 0.05), (1.1, 0.5, BZ), bord, kontur=0.012)
    for x in (-1.0, 1.0):
        for y in (-0.45, 0.4):
            låda("Bordsben", (0.07, 0.07, BZ - 0.05), (x, y, (BZ - 0.05) / 2), bord, kontur=0.01)

    # Macintosh från 1995 (lådformad, beige, inbyggd bildskärm), helt utan märken.
    MX = -0.42
    mbx, mby, mbz = 0.34, 0.38, 0.40
    my0 = -0.05
    låda("Mac", (mbx, mby, mbz), (MX, my0 + mby / 2 - 0.19, BZ + mbz / 2 + 0.02), beige, kontur=0.006)
    låda("Macfot", (mbx - 0.04, mby - 0.04, 0.02), (MX, my0, BZ + 0.01), beige_mörk, kontur=0.004)
    front_y = my0 - mby / 2
    SKÄRM_Z = BZ + 0.29
    låda("Skärmfördjupning", (0.27, 0.02, 0.215), (MX, front_y - 0.005, SKÄRM_Z), beige_mörk, kontur=0.004)
    låda("Skärmkant", (0.25, 0.02, 0.195), (MX, front_y - 0.012, SKÄRM_Z), svart, kontur=0.0)
    MAC_SKÄRM_Y = front_y - 0.023
    platta("Macens skärm", 0.225, 0.172, (MX, MAC_SKÄRM_Y, SKÄRM_Z), mac_skärm)
    låda("Diskettlucka", (0.1, 0.01, 0.012), (MX + 0.07, front_y - 0.004, BZ + 0.1), svart, kontur=0.0)
    låda("Strömlampa", (0.012, 0.01, 0.012), (MX - 0.12, front_y - 0.004, BZ + 0.1),
         mat_enkel("Lampa grön", (0.2, 0.9, 0.3), 0.3, (0.2, 1.0, 0.3), 3.0), kontur=0.0)
    for i in range(5):
        låda("Ventil", (0.006, 0.01, 0.05), (MX - 0.1 + i * 0.015, front_y - 0.004, BZ + 0.08), beige_mörk, kontur=0.0)
    # Tangentbord och mus.
    låda("Tangentbord", (0.42, 0.15, 0.03), (MX, -0.36, BZ + 0.015), beige, rot=(0.06, 0, 0), kontur=0.004)
    for r in range(4):
        for c in range(13):
            låda("Tangent", (0.024, 0.024, 0.01), (MX - 0.18 + c * 0.03, -0.405 + r * 0.03, BZ + 0.034 + r * 0.002),
                 beige_mörk, kontur=0.0)
    klot("Mus", 0.04, (MX + 0.3, -0.36, BZ + 0.015), beige, skala=(0.8, 1.2, 0.45), kontur=0.004)

    # Modern, tunn bärbar dator, också utan märken.
    LX = 0.48
    låda("Laptop", (0.34, 0.23, 0.012), (LX, -0.12, BZ + 0.006), silver, kontur=0.003)
    låda("Tangentyta", (0.29, 0.1, 0.002), (LX, -0.10, BZ + 0.013), tangent, kontur=0.0)
    låda("Styrplatta", (0.11, 0.06, 0.002), (LX, -0.19, BZ + 0.013),
         mat_enkel("Styrplatta", (0.45, 0.47, 0.5), 0.4), kontur=0.0)
    lock = ny_tom("Laptoplock", (LX, -0.005, BZ + 0.012))
    lock.rotation_euler = (math.radians(-12), 0, 0)
    for o in (låda("Laptopskal", (0.34, 0.006, 0.22), (LX, 0.0, BZ + 0.012 + 0.11), silver, kontur=0.003),
              låda("Laptopram", (0.33, 0.002, 0.21), (LX, -0.004, BZ + 0.012 + 0.11), svart, kontur=0.0),
              platta("Laptopskärm", 0.31, 0.185, (LX, -0.0055, BZ + 0.012 + 0.115), lap_skärm)):
        o.parent = lock
        o.matrix_parent_inverse = Matrix.Translation(-lock.location)
    # Ljus: en varm lampa i rummet och skärmarnas sken.
    ljus("Taklampa", "POINT", (-0.8, -0.6, 2.3), 35, (1.0, 0.7, 0.4), 0.3)
    ljus("Bordslampa", "AREA", (1.4, -0.9, 1.5), 20, (1.0, 0.65, 0.35), 0.8, mot=(0, 0, 0.8))
    macsken = ljus("Macsken", "AREA", (MX, MAC_SKÄRM_Y - 0.03, SKÄRM_Z), 3, (0.6, 0.8, 1.0), 0.22,
                   mot=(MX, -2.0, SKÄRM_Z), skugga=False)
    ljus("Laptopsken", "AREA", (LX, -0.06, BZ + 0.13), 2, (0.6, 0.55, 1.0), 0.3,
         mot=(LX, -1.0, BZ), skugga=False)

    kam, sikte = ny_kamera(38)
    kam.data.clip_start = 0.01
    start_pos = Vector((0.05, -2.3, 1.38))
    start_mål = Vector((0.03, 0.0, 0.92))
    # Kameran slutar så nära Macens skärm att skärmen fyller hela bilden.
    slut_pos = Vector((MX, MAC_SKÄRM_Y - 0.15, SKÄRM_Z))
    slut_mål = Vector((MX, MAC_SKÄRM_Y + 1.0, SKÄRM_Z))
    for f in range(1, antal + 1):
        t = mjukare(spann(f, 1, antal - 6))
        # Sikta mot mitten först, sedan mot Macens skärm.
        s = mjuk(spann(f, 10, antal - 12))
        kamera_bild(kam, sikte, f, start_pos.lerp(slut_pos, t), start_mål.lerp(slut_mål, s))
        ljusare = mjuk(spann(f, antal - 14, antal))
        n = principled(mac_skärm).inputs["Emission Strength"]
        n.default_value = 0.8 + 1.4 * ljusare
        n.keyframe_insert("default_value", frame=f)
        macsken.data.energy = 3 + 8 * ljusare
        macsken.data.keyframe_insert("energy", frame=f)


SCENER = {
    "b1_tjarnen": (150, b1_tjarnen),
    "b2_stolden": (150, b2_stolden),
    "b3_leendet": (75, b3_leendet),
    "b4_fonstret": (75, b4_fonstret),
    "b5_lasse": (75, b5_lasse),
    "b5_majken": (75, b5_majken),
    "b5_stina": (75, b5_stina),
    "b6_tre": (50, b6_tre),
    "b7_datorer": (75, b7_datorer),
}


def main():
    global KONTUR
    scen, utmapp, snabb, bilder = läs_argument()
    if scen not in SCENER:
        print("Okänd scen:", scen, "– välj bland", ", ".join(SCENER))
        sys.exit(2)
    antal, bygg = SCENER[scen]
    os.makedirs(utmapp, exist_ok=True)
    KONTUR = bpy.data.materials["Kontur"]
    grund(antal, utmapp, snabb)
    t0 = time.time()
    bygg(antal)
    bpy.context.scene.frame_set(1)
    print("Byggde %s på %.1f s" % (scen, time.time() - t0), flush=True)
    t0 = time.time()
    sc = bpy.context.scene
    if bilder:
        for f in bilder:
            sc.frame_set(f)
            sc.render.filepath = os.path.join(utmapp, "%04d" % f)
            bpy.ops.render.render(write_still=True)
    else:
        bpy.ops.render.render(animation=True)
    print("Renderade %s på %.1f s" % (scen, time.time() - t0), flush=True)


if __name__ == "__main__":
    main()
