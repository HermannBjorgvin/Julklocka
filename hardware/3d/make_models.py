"""STEP models for the footprints KiCad's library has no model for: USB-C (HRO TYPE-C-31-M-12), Alps SKRT side
button, MYOUNG MY-2032-16 coin-cell clip, SK6812-EC20 LED, Epson RX8130CE. Each is drawn in its footprint's own
3D frame (mm, X = footprint x, Y = -footprint y, Z up from the board top), sized from the footprint outline and pads
and the makers' drawings; good enough for renders, not for mechanical checks. tools/attach3d.py hangs them on a
throw-away copy of the board. usage: .venv-cad/bin/python make_models.py"""
import os
from build123d import Box, Cylinder, Pos, Rot, Compound, Color, export_step

HERE = os.path.dirname(os.path.abspath(__file__))
STEEL, GOLD, BLACK, NICKEL = Color(0.78, 0.78, 0.8), Color(0.85, 0.68, 0.3), Color(0.06, 0.06, 0.07), Color(0.7, 0.7, 0.72)
WHITE, GREY = Color(0.93, 0.93, 0.9), Color(0.2, 0.2, 0.22)


def part(shape, color, label):
    shape.color, shape.label = color, label
    return shape


def save(name, parts):
    export_step(Compound(children=parts), os.path.join(HERE, name + ".step"))
    print("wrote", name)


# USB-C receptacle: stadium shell 8.94 x 3.16, 7.3 long, mouth at Y = -3.65 (the board edge), tongue inside,
# 16 signal tails at the back, 4 shell legs into the plated slots
def stadium_y(w, h, y0, y1, zc):
    """solid with a stadium (slot) cross-section in XZ, running along Y from y0 to y1."""
    ln, yc = y1 - y0, (y0 + y1) / 2
    s = Pos(0, yc, zc) * Box(w - h, ln, h)
    for sx in (-1, 1):
        s += Pos(sx * (w - h) / 2, yc, zc) * Rot(90, 0, 0) * Cylinder(h / 2, ln)
    return s


H, W = 3.16, 8.94
ZC = H / 2 + 0.05
usb = [part(stadium_y(W, H, -3.65, 3.65, ZC) - stadium_y(W - 0.6, H - 0.6, -3.7, 2.75, ZC), STEEL, "shell"),
       part(Pos(0, -0.7, ZC) * Box(6.6, 5.4, 0.7), BLACK, "tongue")]
for i in range(12):
    x = -2.75 + i * 0.5
    for z in (ZC + 0.36, ZC - 0.36):
        usb.append(part(Pos(x, -1.4, z) * Box(0.25, 3.6, 0.03), GOLD, "contact"))
for x in (-3.25, -2.45, -1.75, -1.25, -0.75, -0.25, 0.25, 0.75, 1.25, 1.75, 2.45, 3.25):
    usb.append(part(Pos(x, 4.05, 0.08) * Box(0.25, 0.9, 0.15), GOLD, "tail"))
for x, y, ln in ((-4.32, 3.13, 2.1), (4.32, 3.13, 2.1), (-4.32, -1.05, 1.6), (4.32, -1.05, 1.6)):
    usb.append(part(Pos(x, y, 0.4) * Box(0.3, ln - 0.6, 3.4), STEEL, "leg"))
save("USB_C_HRO_TYPE-C-31-M-12", usb)

# Alps SKRT side-push button: body on the board, actuator out of the -Y side (the board edge), metal cover,
# two plastic pegs into the unplated holes
skrt = [part(Pos(0, -0.1, 1.3) * Box(4.5, 2.9, 2.6), BLACK, "body"),
        part(Pos(0, -0.1, 2.62) * Box(4.6, 3.0, 0.08), STEEL, "cover"),
        part(Pos(0, -1.85, 1.3) * Box(1.6, 0.9, 1.3), BLACK, "stem")]
for x in (-2.125, 2.125):
    skrt.append(part(Pos(x, 0, -0.55) * Cylinder(0.4, 1.1), BLACK, "peg"))
for x, y in ((-1.225, 0.9), (1.225, 0.9), (0, 0.9), (-1.85, -1.05), (1.85, -1.05)):
    skrt.append(part(Pos(x, y, 0.05) * Box(0.5, 0.8, 0.1), STEEL, "tab"))
save("SW_Alps_SKRT", skrt)

# MY-2032-16 coin-cell clip: a nickel strap over the closed side of the cell (footprint +y, model -Y; the cell slides in
# from the other side), walls and feet on the two outer pads
# (the intersection comes back as a Compound; KiCad drops the colour of a nested compound, so take the solid)
strap = ((Pos(0, -2.75, 3.55) * Box(22.0, 14.5, 0.25)) & (Pos(0, 0, 3.4) * Cylinder(11.6, 0.6))).solids()[0]
# spring tongue stamped out of the strap (U-shaped slot), bent 3 degrees down onto the cell
T_W, T_ROOT, T_TIP, SLOT = 4.0, -7.5, -1.0, 0.5
strap = (strap - Pos(0, (T_ROOT + T_TIP + SLOT) / 2, 3.55) * Box(T_W + 2 * SLOT, T_TIP - T_ROOT + SLOT, 1.0)).solids()[0]
tongue = Pos(0, T_ROOT, 3.55) * Rot(-3, 0, 0) * Pos(0, (T_TIP - T_ROOT) / 2, 0) * Box(T_W, T_TIP - T_ROOT, 0.25)
clip = [part(strap, NICKEL, "strap"), part(tongue, NICKEL, "tongue")]
for x, w in ((-11.45, 3.5), (11.45, 5.0)):
    clip.append(part(Pos(x * 0.97, 0, 1.75) * Box(0.25, w, 3.5), NICKEL, "wall"))
    clip.append(part(Pos(x, 0, 0.06) * Box(2.6, w, 0.12), NICKEL, "foot"))
save("BatteryClip_MY-2032-16", clip)

# SK6812-EC20: white 2 x 2 body, clear top with the LED die and the control chip showing through
led = [part(Pos(0, 0, 0.35) * Box(2.0, 2.0, 0.7), WHITE, "body"),
       part(Pos(0, 0, 0.72) * Box(1.6, 1.6, 0.04), Color(0.85, 0.85, 0.75), "lens"),
       part(Pos(-0.35, 0, 0.75) * Box(0.45, 0.45, 0.04), GREY, "die"),
       part(Pos(0.4, 0.2, 0.75) * Box(0.3, 0.3, 0.04), GOLD, "chip")]
save("LED_SK6812-EC20", led)

# RX8130CE: 3.2 x 2.5 x 1.0 black package
save("Epson_RX8130CE", [part(Pos(0, 0, 0.5) * Box(3.2, 2.5, 1.0), BLACK, "body")])
