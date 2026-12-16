#!/usr/bin/env python3
"""Convert a Tiled map (.tmx) to the binary level format (docs/LEVEL_FORMAT.md).

Usage: build_level.py input.tmx output.lvl [output.c symbol_name]

Uses only the Python standard library, so it runs in CI without extra packages.
"""
import struct
import sys
import xml.etree.ElementTree as ET

CREATURE_TYPES = {"vittra": 0, "groda": 1, "kraka": 2, "irrbloss": 3, "katt": 4, "gravling": 5, "uggla": 6, "vatte": 7, "skata": 8}
PICKUP_TYPES = {"flower": 0, "berry": 1}
LEVEL_KINDS = {"platform": 0, "ride": 1, "encounter": 2, "chase": 3, "skogsra": 4, "ringdans": 5, "bonus": 6, "troll": 7, "kulle": 8}
TOMTE_TIPS = 19  # STR_TOMTE_0 .. in core/strings.h
STEPS_PER_SECOND = 50
NEST_GIVES = {"berry": 0, "flower": 1, "berries": 2}
SPAWN_NAMES = ["lasse", "majken", "mosslurven"]
RIDE_TYPES = {"rock": 0, "branch": 1, "whirl": 2, "log": 3, "bell": 4, "switch": 5, "beam": 6, "gap": 7, "vittra": 8, "fence": 9, "hen": 10, "line": 11, "drop": 12}
VEHICLES = {"raft": 0, "cart": 1, "barrow": 2, "boat": 3}
# Kullen's sound places: a plate with "chime", GIVES_* of its sound (core/campaign.h)
CHIMES = {"bell": 1, "whistle": 2, "cowbell": 4, "churchbell": 8, "lur": 16, "fiddle": 256}
RIDE_LANE_ROWS = 40  # in a ride map, lane k is the row at y = 40 * k


def props(elem):
    out = {}
    p = elem.find("properties")
    if p is not None:
        for prop in p.findall("property"):
            out[prop.get("name")] = prop.get("value")
    return out


def obj_type(o):
    # Tiled 1.9+ uses "class", older versions "type".
    return o.get("class") or o.get("type") or ""


def num(v):
    return int(round(float(v)))


def fail(msg):
    sys.exit("build_level: " + msg)


def parse(path):
    root = ET.parse(path).getroot()
    mp = props(root)
    for key in ("length", "ground_y"):
        if key not in mp:
            fail(f"map property '{key}' missing in {path}")
    level = {
        "length": num(mp["length"]),
        "ground_y": num(mp["ground_y"]),
        "region": num(mp.get("region", 0)),
        "background": num(mp.get("background", 0)),
        "kind": LEVEL_KINDS[mp.get("kind", "platform")],
        "catch_x": num(mp.get("catch_x", 0)),
        "vehicle": VEHICLES[mp.get("vehicle", "raft")],
        "scroll": num(mp.get("scroll", 0)),
        "spawns": {},
        "platforms": [],
        "creatures": [],
        "pickups": [],
        "waters": [],
        "holjen": [],
        "lilies": [],
        "ride": [],
        "tomte": [],
        "rade": [],
        "seeds": [],
        "checkpoints": [],
        "dark": num(mp.get("dark", 0)),
        "lantern": None,
        "wind": [],
        "wrong": [],
        "stones": [],
        "plates": [],
        "gates": [],
        "caves": [],
        "shelves": [],
        "bushes": [],
        "fogs": [],
        "quags": [],
        "traps": [],
        "mushrooms": [],
        "pits": [],
        "movers": [],
        "seesaws": [],
        "nests": [],
        "rollers": [],
        "pines": [],
        "burrows": [],
    }
    for group in root.findall("objectgroup"):
        name = group.get("name")
        objs = group.findall("object")
        if name == "platforms":
            for o in objs:
                pr = props(o)
                index = len(level["platforms"])
                level["platforms"].append((num(o.get("x")), num(o.get("y")), num(o.get("width"))))
                # a log that moves: move_x or move_y px from where it lies and back in `period`
                # seconds; or one that falls under a foot (fall: true) and comes back
                if "move_x" in pr or "move_y" in pr:
                    kind = 0 if "move_x" in pr else 1
                    rng = num(pr["move_x"] if kind == 0 else pr["move_y"])
                    period = int(round(float(pr.get("period", 4)) * STEPS_PER_SECOND))
                    if not 0 < period < 32000 or rng == 0:
                        fail(f"log at {o.get('x')} moves {rng} px in {period} steps")
                    level["movers"].append((index, kind, rng, period))
                elif pr.get("fall") in ("true", "1"):
                    level["movers"].append((index, 2, 0, 0))
        elif name == "water":
            for o in objs:
                x = num(o.get("x"))
                level["waters"].append((x, x + num(o.get("width"))))
                # a hölje (holje: true): a bottomless pool that nobody wades through
                if props(o).get("holje") in ("1", "true"):
                    level["holjen"].append(len(level["waters"]) - 1)
        elif name == "lilies":
            for o in objs:
                beat = 3 if props(o).get("soft") in ("1", "true") else num(props(o).get("beat", 0))  # 3: a moss mat
                if not 0 <= beat <= 3:
                    fail(f"lily pad beat {beat} is not 0, 1 or 2")
                level["lilies"].append((num(o.get("x")), num(o.get("width")), beat))
        elif name == "ride":
            for o in objs:
                t = obj_type(o)
                if t not in RIDE_TYPES:
                    fail(f"unknown ride thing '{t}'")
                lane = num(o.get("y")) // RIDE_LANE_ROWS
                if not 0 <= lane <= 2:
                    fail(f"ride thing at y {o.get('y')} is not in lane 0, 1 or 2")
                level["ride"].append((num(o.get("x")), lane, RIDE_TYPES[t]))
        elif name == "tomte":
            for o in objs:
                tip = num(props(o).get("tip", 0))
                if not 0 <= tip < TOMTE_TIPS:
                    fail(f"tomte tip {tip} is not 0..{TOMTE_TIPS - 1}")
                level["tomte"].append((num(o.get("x")), tip))
            level["tomte"].sort()
        elif name == "rade":
            for o in objs:
                level["rade"].append(num(o.get("x")))
            level["rade"].sort()
        elif name == "stones":
            for o in objs:
                # stuck: true: wedged in the rock, until a belly flop beside it knocks it loose
                stuck = 1 if props(o).get("stuck") in ("true", "1") else 0
                level["stones"].append((num(o.get("x")), num(o.get("y")), num(props(o).get("goal_x", 0)), stuck))
        elif name == "plates":
            for o in objs:
                x = num(o.get("x"))
                pr = props(o)
                # its top is the rectangle's bottom: the ground, or a ledge it lies on
                chime = CHIMES[pr["chime"]] if "chime" in pr else 0  # played, it stays: always latched
                level["plates"].append((x, x + num(o.get("width")), num(pr.get("gate", -1)),
                                        num(o.get("y")) + num(o.get("height")),
                                        1 if chime or pr.get("latch") in ("true", "1", 1, True) else 0, chime))
        elif name == "gates":
            for o in objs:
                # a heap with a crack at its foot (crack: true): as wide as the rectangle
                crack = num(o.get("width")) // 2 if props(o).get("crack") in ("true", "1") else 0
                # a gärdesgård (fence: true): only Majken's slide tackle gets under it
                fence = 1 if props(o).get("fence") in ("true", "1") else 0
                # a gate up on a shelf (shelf: true) ends at the rectangle's bottom, the shelf's top
                bottom = num(o.get("y")) + num(o.get("height")) if props(o).get("shelf") in ("true", "1") else 0
                level["gates"].append((num(o.get("x")) + num(o.get("width")) // 2, num(o.get("y")), crack, fence, bottom))
            level["gates"].sort()
        elif name == "traps":
            # Mosslurven's traps: a trip wire ("trad") or where he drops a moss ball ("boll")
            for o in objs:
                kind = {"trad": 0, "boll": 1}.get(o.get("type"))
                if kind is None:
                    fail("a trap is a trad or a boll")
                level["traps"].append((num(o.get("x")), kind))
            level["traps"].sort()
        elif name == "quags":
            # Myren's gungfly on dry land: standing still on it sinks one
            for o in objs:
                x = num(o.get("x"))
                level["quags"].append((x, x + num(o.get("width"))))
            level["quags"].sort()
        elif name == "fog":
            # Tjärnen's fog bank: its platforms show only near a player
            for o in objs:
                x = num(o.get("x"))
                level["fogs"].append((x, x + num(o.get("width"))))
            level["fogs"].sort()
        elif name == "bushes":
            # a chase's bush: Lasse pushes through it, Majken creeps
            for o in objs:
                x = num(o.get("x"))
                level["bushes"].append((x, x + num(o.get("width"))))
            level["bushes"].sort()
        elif name == "shelves":
            # shelves of rock: walked on, and a roof for whoever is under them
            for o in objs:
                level["shelves"].append((num(o.get("x")), num(o.get("y")), num(o.get("width")), num(o.get("height"))))
            level["shelves"].sort()
        elif name == "cave":
            for o in objs:
                x = num(o.get("x"))
                level["caves"].append((x, x + num(o.get("width")), num(o.get("y"))))
        elif name == "lantern":
            if len(objs) != 1:
                fail("the lantern layer holds exactly one point")
            level["lantern"] = (num(objs[0].get("x")), num(objs[0].get("y")))
        elif name == "checkpoints":
            for o in objs:
                level["checkpoints"].append(num(o.get("x")))
            level["checkpoints"].sort()
            if len(level["checkpoints"]) > 8:
                fail("more than 8 checkpoints")
        elif name == "seeds":
            for o in objs:
                level["seeds"].append((num(o.get("x")), num(o.get("y"))))
            level["seeds"].sort()
        elif name == "wind":
            for o in objs:
                x, y = num(o.get("x")), num(o.get("y"))
                lift = int(props(o).get("lift", 80))  # negative: a downdraft that presses a glider down
                if not -400 <= lift <= 400 or lift == 0:
                    fail(f"wind lift {lift} is not -400..400 px/s (and not 0)")
                level["wind"].append((x, y, x + num(o.get("width")), y + num(o.get("height")), lift))
        elif name == "paths":
            for o in objs:
                x, y = num(o.get("x")), num(o.get("y"))
                level["wrong"].append((x, y, x + num(o.get("width")), y + num(o.get("height"))))
        elif name == "mushrooms":
            # a fly agaric: the point is its foot, on the ground or a log
            for o in objs:
                level["mushrooms"].append((num(o.get("x")), num(o.get("y"))))
            level["mushrooms"].sort()
        elif name == "pits":
            # a pit: no ground from x to x + width
            for o in objs:
                x = num(o.get("x"))
                level["pits"].append((x, x + num(o.get("width"))))
            level["pits"].sort()
        elif name == "seesaws":
            # a seesaw: its middle at the rectangle's top, as wide as it
            for o in objs:
                level["seesaws"].append((num(o.get("x")), num(o.get("y")), num(o.get("width"))))
        elif name == "nests":
            # a nest box: the point is the middle of its bottom; gives berry, berries or flower
            for o in objs:
                pr = props(o)
                gives = pr.get("gives", "berry")
                if gives not in NEST_GIVES:
                    fail(f"a nest gives {gives}, not berry, berries or flower")
                level["nests"].append((num(o.get("x")), num(o.get("y")), NEST_GIVES[gives], num(pr.get("flower", 0))))
        elif name == "rollers":
            # where stones come rolling from, every `every` seconds
            for o in objs:
                level["rollers"].append((num(o.get("x")), int(round(float(props(o).get("every", 3)) * STEPS_PER_SECOND))))
        elif name == "pines":
            # a cone that falls: the point is where it hangs
            for o in objs:
                level["pines"].append((num(o.get("x")), num(o.get("y"))))
        elif name == "burrows":
            # a burrow from its mouth at x to its end at x + width, with `berries` stored in it
            for o in objs:
                x = num(o.get("x"))
                level["burrows"].append((x, x + num(o.get("width")), num(props(o).get("berries", 3))))
        elif name == "spawns":
            for o in objs:
                level["spawns"][o.get("name")] = num(o.get("x"))
        elif name == "creatures":
            for o in objs:
                t = obj_type(o)
                if t not in CREATURE_TYPES:
                    fail(f"unknown creature type '{t}'")
                level["creatures"].append((t, num(o.get("x")), num(o.get("y"))))
        elif name == "pickups":
            for o in objs:
                t = obj_type(o)
                if t not in PICKUP_TYPES:
                    fail(f"unknown pickup type '{t}'")
                flower = num(props(o).get("flower", 0))
                level["pickups"].append((PICKUP_TYPES[t], flower, num(o.get("x")), num(o.get("y"))))
    for s in SPAWN_NAMES:
        if s not in level["spawns"]:
            if level["kind"] == LEVEL_KINDS["ride"]:
                level["spawns"][s] = 0  # a ride has no places to stand
            else:
                fail(f"spawn '{s}' missing")
    level["ride"].sort()
    return level


def platform_under(level, x, y):
    for i, (px, py, pw) in enumerate(level["platforms"]):
        if py == y and px <= x <= px + pw:
            return i
    return -1


def encode(level):
    def section(tag, payload):
        return tag.encode("ascii") + struct.pack(">I", len(payload)) + payload

    sections = [
        section("META", struct.pack(">4h", level["length"], level["ground_y"], level["region"], level["background"])),
        # the vehicle only when it is not the raft, so older rides stay byte for byte the same
        # (and a chase's moving picture after it, only when there is one)
        section("GOAL", struct.pack(">2h", level["kind"], level["catch_x"])
                + (struct.pack(">h", level["vehicle"]) if level["vehicle"] or level["scroll"] else b"")
                + (struct.pack(">h", level["scroll"]) if level["scroll"] else b"")),
        section("SPWN", struct.pack(">3h", *[level["spawns"][n] for n in SPAWN_NAMES])),
        section("PLAT", struct.pack(">H", len(level["platforms"]))
                + b"".join(struct.pack(">3h", *p) for p in level["platforms"])),
        section("CRTR", struct.pack(">H", len(level["creatures"]))
                + b"".join(struct.pack(">4h", CREATURE_TYPES[t], x, y,
                                       platform_under(level, x, y) if t == "vittra" else -1)
                           for t, x, y in level["creatures"])),
        section("PICK", struct.pack(">H", len(level["pickups"]))
                + b"".join(struct.pack(">4h", *p) for p in level["pickups"])),
    ]
    if level["tomte"]:
        sections.append(section("TOMT", struct.pack(">H", len(level["tomte"]))
                                + b"".join(struct.pack(">2h", *t) for t in level["tomte"])))
    if level["rade"]:
        sections.append(section("RADE", struct.pack(">H", len(level["rade"]))
                                + b"".join(struct.pack(">h", x) for x in level["rade"])))
    if level["dark"]:
        if not level["lantern"]:
            fail("a dark level needs a lantern layer")
        sections.append(section("DARK", struct.pack(">2h", *level["lantern"])))
    if level["stones"]:
        # stuck came later: without a stuck one, the older 6 bytes a stone
        stuck = any(t[3] for t in level["stones"])
        sections.append(section("STON", struct.pack(">H", len(level["stones"]))
                                + b"".join(struct.pack(">4h", *t) if stuck else struct.pack(">3h", *t[:3]) for t in level["stones"])))
    if level["plates"]:
        for x0, x1, g, _y, _latch, _chime in level["plates"]:
            if not 0 <= g < len(level["gates"]):
                fail(f"plate at {x0} opens gate {g}, which is not there")
        sections.append(section("PLTE", struct.pack(">H", len(level["plates"]))
                                # the sound places came later: without one, the older 10 bytes a plate
                                + b"".join(struct.pack(">6h", *t) if any(p[5] for p in level["plates"]) else struct.pack(">5h", *t[:5])
                                           for t in level["plates"])))
    if level["gates"]:
        # the crack came later: without one, the older 4 bytes a gate
        cracked = any(t[2] for t in level["gates"])
        fenced = any(t[3] for t in level["gates"])  # and the fence later still: 8 bytes
        shelved = any(t[4] for t in level["gates"])  # and a gate on a shelf: 10 bytes
        sections.append(section("GATE", struct.pack(">H", len(level["gates"]))
                                + b"".join(struct.pack(">5h", *t) if shelved else struct.pack(">4h", *t[:4]) if fenced else struct.pack(">3h", *t[:3]) if cracked else struct.pack(">2h", *t[:2]) for t in level["gates"])))
    if level["traps"]:
        sections.append(section("TRAP", struct.pack(">H", len(level["traps"]))
                                + b"".join(struct.pack(">2h", *t) for t in level["traps"])))
    if level["quags"]:
        sections.append(section("QUAG", struct.pack(">H", len(level["quags"]))
                                + b"".join(struct.pack(">2h", *t) for t in level["quags"])))
    if level["fogs"]:
        sections.append(section("FOG ", struct.pack(">H", len(level["fogs"]))
                                + b"".join(struct.pack(">2h", *t) for t in level["fogs"])))
    if level["bushes"]:
        sections.append(section("BUSH", struct.pack(">H", len(level["bushes"]))
                                + b"".join(struct.pack(">2h", *t) for t in level["bushes"])))
    if level["shelves"]:
        sections.append(section("SHLF", struct.pack(">H", len(level["shelves"]))
                                + b"".join(struct.pack(">4h", *t) for t in level["shelves"])))
    if level["caves"]:
        sections.append(section("CAVE", struct.pack(">H", len(level["caves"]))
                                + b"".join(struct.pack(">3h", *t) for t in level["caves"])))
    if level["checkpoints"]:
        sections.append(section("CHKP", struct.pack(">H", len(level["checkpoints"]))
                                + b"".join(struct.pack(">h", x) for x in level["checkpoints"])))
    if level["seeds"]:
        sections.append(section("SEED", struct.pack(">H", len(level["seeds"]))
                                + b"".join(struct.pack(">2h", *d) for d in level["seeds"])))
    if level["wind"]:
        sections.append(section("WIND", struct.pack(">H", len(level["wind"]))
                                + b"".join(struct.pack(">5h", *w) for w in level["wind"])))
    if level["wrong"]:
        sections.append(section("WRNG", struct.pack(">H", len(level["wrong"]))
                                + b"".join(struct.pack(">4h", *w) for w in level["wrong"])))
    if "backahast" in level["spawns"]:
        sections.append(section("HRSE", struct.pack(">h", level["spawns"]["backahast"])))
    if level["waters"]:
        sections.append(section("WATR", struct.pack(">H", len(level["waters"]))
                                + b"".join(struct.pack(">2h", *w) for w in level["waters"])))
    if level["holjen"]:
        sections.append(section("HOLJ", struct.pack(">H", len(level["holjen"]))
                                + b"".join(struct.pack(">h", k) for k in level["holjen"])))
    if level["lilies"]:
        sections.append(section("LILY", struct.pack(">H", len(level["lilies"]))
                                + b"".join(struct.pack(">3h", *l) for l in level["lilies"])))
    for tag, key, fmt in (("MUSH", "mushrooms", ">2h"), ("PITS", "pits", ">2h"), ("MOVE", "movers", ">4h"),
                          ("SSAW", "seesaws", ">3h"), ("NEST", "nests", ">4h"), ("ROLL", "rollers", ">2h"),
                          ("PINE", "pines", ">2h"), ("BURR", "burrows", ">3h")):
        if level[key]:
            sections.append(section(tag, struct.pack(">H", len(level[key]))
                                    + b"".join(struct.pack(fmt, *t) for t in level[key])))
    if level["ride"]:
        sections.append(section("RIDE", struct.pack(">H", len(level["ride"]))
                                + b"".join(struct.pack(">3h", *r) for r in level["ride"])))
    return b"MSNT" + struct.pack(">HH", 1, len(sections)) + b"".join(sections)


def write_c(data, path, symbol):
    lines = [f"/* Generated by tools/banor/build_level.py. Do not edit. */",
             "#include <stddef.h>",
             "#include <stdint.h>",
             f"const uint8_t {symbol}[] = {{"]
    for i in range(0, len(data), 16):
        lines.append("    " + ", ".join(str(b) for b in data[i:i + 16]) + ",")
    lines.append("};")
    lines.append(f"const size_t {symbol}_size = sizeof {symbol};")
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")


def main():
    if len(sys.argv) not in (3, 5):
        sys.exit(__doc__)
    level = parse(sys.argv[1])
    data = encode(level)
    with open(sys.argv[2], "wb") as f:
        f.write(data)
    if len(sys.argv) == 5:
        write_c(data, sys.argv[3], sys.argv[4])


if __name__ == "__main__":
    main()
