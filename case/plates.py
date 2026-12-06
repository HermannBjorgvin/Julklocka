"""Laser-cut 3 mm acrylic sandwich for the IV-3A clock: clear top plate (tube holes, BOOT/RESET poke holes), board,
bottom plate.

Stack (bottom up): bottom plate / 3 mm M3 female-female standoffs / PCB / 6 mm M3 female-female standoffs / top
plate, at the board's four M3 holes; all black nylon. M3 x 6 screws through the top plate, M3 x 10 from below through
the bottom plate, the 3 mm standoff and the PCB into the 6 mm standoff (2.5 mm in, clear of the top screw's 3 mm).
Nothing is fitted on the underside; the 3 mm has to clear the trimmed tube leads (about 2 mm) and J1's shell legs. Outputs in ./out: top_plate.dxf/.svg, bottom_plate.dxf/.svg (cut lines at nominal size; the laser kerf
makes holes ~0.1-0.2 mm bigger), plates.step and a few renders.

Coordinates: board-relative mm (origin rear-left corner, +y toward the front edge), from tools/place5.py; the KiCad
STEP export puts the board at X = 84 + x, Y = -(50 + y), PCB bottom at z = 0, top at z = 1.51.
usage: .venv-cad/bin/python plates.py  (board STEP from a scratch copy: see README)"""
import os
import sys
from build123d import (Box, Cylinder, Pos, Rot, RectangleRounded, Circle, Sketch, Plane, extrude, Locations,
                       ExportDXF, ExportSVG, LineType, Unit, export_step, Compound, Sphere, Mode, BuildSketch,
                       RegularPolygon, Align)

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
import place5  # noqa: E402
X0, Y0, W, D, CORNER = place5.X0, place5.Y0, place5.W, place5.D, place5.CORNER
P = {r: (x - X0, y - Y0, rot) for r, (x, y, rot) in place5.P.items()}  # board-relative

T = 3.0                  # acrylic thickness
PCB_T = 1.51
# PCB top -> top plate underside; the environment can override both heights and the output folder for what-if renders
STANDOFF_TOP = float(os.environ.get("STANDOFF_TOP", 6.0))
STANDOFF_BOT = float(os.environ.get("STANDOFF_BOT", 3.0))   # bottom plate top -> PCB underside
TUBE_D = 10.8            # IV-3A glass, max per datasheet
TUBE_HOLE = 11.2         # cut size; the kerf adds a little more
SCREW_HOLE = 3.4         # M3 clearance
PIN_HOLE = 2.2           # BOOT / RESET poke holes in the top plate (the buttons sit on the top side)
HOLES = [(P[h][0], P[h][1]) for h in ("H1", "H2", "H3", "H4")]
TUBES = [(P[f"N{n}"][0], P[f"N{n}"][1]) for n in range(1, 9)]
PINS = [(P["SW1"][0], P["SW1"][1]), (P["SW2"][0], P["SW2"][1])]


def to_step(x, y):
    """board-relative (x, y) -> KiCad STEP frame (X, Y)"""
    return X0 + x, -(Y0 + y)


def plate_sketch(cutouts):
    """2D plate outline in the STEP frame with circular cutouts [(x, y, d), ...]"""
    cx, cy = to_step(W / 2, D / 2)
    sk = Pos(cx, cy) * RectangleRounded(W, D, CORNER)
    for x, y, d in cutouts:
        X, Y = to_step(x, y)
        sk -= Pos(X, Y) * Circle(d / 2)
    return sk


top_sk = plate_sketch([(x, y, TUBE_HOLE) for x, y in TUBES] + [(x, y, SCREW_HOLE) for x, y in HOLES] + [(x, y, PIN_HOLE) for x, y in PINS])
bot_sk = plate_sketch([(x, y, SCREW_HOLE) for x, y in HOLES])

z_top = PCB_T + STANDOFF_TOP
z_bot = -STANDOFF_BOT - T
top_plate = Pos(0, 0, z_top) * extrude(top_sk, T)
bot_plate = Pos(0, 0, z_bot) * extrude(bot_sk, T)

# hardware: hex standoffs (5.5 mm A/F) and slotted nylon pan-head screws (hardware.py)
from hardware import screw_head  # noqa: E402
hw = []
for i, (x, y) in enumerate(HOLES):
    X, Y = to_step(x, y)
    hw.append(Pos(X, Y, PCB_T) * extrude(RegularPolygon(5.5 / 2, 6, major_radius=False), STANDOFF_TOP))
    hw.append(Pos(X, Y, -STANDOFF_BOT) * extrude(RegularPolygon(5.5 / 2, 6, major_radius=False), STANDOFF_BOT))
    hw.append(screw_head(X, Y, z_top + T, slot_deg=(20, 75, -40, 110)[i]))
    hw.append(screw_head(X, Y, z_bot, up=False, slot_deg=(60, -15, 35, 95)[i]))

# IV-3A tubes (iv3a.py), glass bottom 4.5 mm above the PCB underside: halfway up the gap under the top plate, digit
# 3 mm (a plate thickness) above it, leads bending gently into the ring; showing 21-45-37 left to right
import iv3a  # noqa: E402
Z_GLASS = 4.5
SHOW = "21-45-37"
tube_parts = {}
for i, (x, y) in enumerate(sorted(TUBES)):
    for m, shapes in iv3a.tube(*to_step(x, y), Z_GLASS, PCB_T, digit=SHOW[i]).items():
        tube_parts.setdefault(m, []).extend(shapes)

out = os.environ.get("CASE_OUT", os.path.join(HERE, "out"))
os.makedirs(out, exist_ok=True)
for name, sk in (("top_plate", top_sk), ("bottom_plate", bot_sk)):
    # flat 2D cut files in board orientation (front edge down), origin at the plate's rear-left corner
    flat = Pos(-X0, Y0 + D) * sk
    dxf = ExportDXF(unit=Unit.MM)
    dxf.add_layer("cut")
    dxf.add_shape(flat, layer="cut")
    dxf.write(os.path.join(out, f"{name}.dxf"))
    svg = ExportSVG(unit=Unit.MM, line_weight=0.1)
    svg.add_layer("cut", line_color=(255, 0, 0), line_weight=0.1)
    svg.add_shape(flat, layer="cut")
    svg.write(os.path.join(out, f"{name}.svg"))
export_step(top_plate, os.path.join(out, "top_plate.step"))
export_step(bot_plate, os.path.join(out, "bottom_plate.step"))
export_step(Compound(hw), os.path.join(out, "hardware.step"))
for m, shapes in tube_parts.items():
    export_step(Compound(shapes), os.path.join(out, f"tubes_{m}.step"))
print("plate", W, "x", D, "x", T, "| top plate z", z_top, "| bottom plate z", z_bot,
      "| overall height incl. tubes", round(z_top + T - z_bot, 1), "to plate tops;",
      round(Z_GLASS + iv3a.TOP - z_bot, 1), "to tube tips")
