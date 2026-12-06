"""IV-3A tube for the case renders, built per material so the renderer can colour each part.

Tube frame: z = 0 at the glass bottom, digit facing -Y (the clock's front edge in the KiCad STEP frame). Sizes from
Hermann's tube (glass Ø10.15, digit 5.4 x 9.4 starting 9 mm above the glass bottom) and a photo for the rest:
rounded base, a shoulder tapering into a short rounded exhaust nub, dark getter mirror in the top of the dome fading out
below it, the italic digit's phosphor segments (pale white when unlit) recessed into a dark coppery anode panel with a
fine screen grid in front of it, a mica spacer under it, leads leaving the base through copper-red seals."""
import math
from build123d import (BuildPart, BuildSketch, BuildLine, Plane, Polyline, Spline, ThreePointArc, Line, make_face,
                       revolve, Axis, Box, Cylinder, Pos, Rot, Vector, Face, Wire, extrude, Align)

R = 5.075               # glass radius
HC = 25.8               # top of the straight part
TIP_R, TIP_Z = 0.62, 6.5  # exhaust nub: end radius, height of its centre above HC
TOP = HC + TIP_Z + TIP_R  # glass tip above the glass bottom
DIGIT_Z0, DIGIT_H, DIGIT_W = 9.0, 9.4, 5.4
INSET = 1.3             # digit plane in front of the axis
PANEL_T = 0.35          # anode panel behind the digit, centre at y = -INSET + 0.15
PANEL_FRONT = -INSET + 0.15 - PANEL_T / 2
RECESS = 0.12           # phosphor segments sit this far back in pockets in the panel face
GRID_GAP = 0.45         # the screen grid (fine wire mesh) this far in front of the panel
SLANT = math.radians(9)  # italic, top leans right
FONT = {"0": "abcdef", "1": "bc", "2": "abged", "3": "abgcd", "4": "fgbc", "5": "afgcd", "6": "afgedc", "7": "abc",
        "8": "abcdefg", "9": "abcfgd", "-": "g", " ": ""}


def _dome(k=1.0):
    """(r, z) points of the shoulder from the top of the straight part to the neck, radii scaled by k."""
    return [(R * k, HC), ((R - 0.25) * k, HC + 1.6), ((R - 0.95) * k, HC + 3.0), ((R - 2.05) * k, HC + 4.1),
            (1.7 * k, HC + 4.8), (1.25 * k, HC + 5.3)]


def glass():
    with BuildPart() as g:
        with BuildSketch(Plane.XZ):
            with BuildLine():
                Line((0, 0), (R - 1.0, 0))
                ThreePointArc((R - 1.0, 0), (R - 1.0 + math.sin(math.pi / 4), 1.0 - math.cos(math.pi / 4)), (R, 1.0))
                Line((R, 1.0), (R, HC))
                Spline(*_dome(), tangents=((0, 1), (-0.25, 1)))
                # exhaust tip: the shoulder tapers into a short nub with a rounded end
                Spline((1.25, HC + 5.3), (0.85, HC + 5.95), (TIP_R, HC + TIP_Z), tangents=((-0.25, 1), (0, 1)))
                ThreePointArc((TIP_R, HC + TIP_Z), (TIP_R * math.cos(math.pi / 4), HC + TIP_Z + TIP_R * math.sin(math.pi / 4)),
                              (0, HC + TIP_Z + TIP_R))
                Line((0, HC + TIP_Z + TIP_R), (0, 0))
            make_face()
        revolve(axis=Axis.Z)
    return g.part


def _inner(k, z1):
    """solid of revolution inside the glass from z1 up to the neck, radii scaled by k."""
    d = _dome(k)
    with BuildPart() as g:
        with BuildSketch(Plane.XZ):
            with BuildLine():
                Polyline((0, z1), (R * k, z1), (R * k, HC))
                Spline(*d, tangents=((0, 1), (-0.25, 1)))
                Polyline(d[-1], (0, d[-1][1]), (0, z1))
            make_face()
        revolve(axis=Axis.Z)
    return g.part


GETTER_Z = HC - 2.0      # the getter mirror is solid from here up
GETTER_FADE = 3.5        # mm below that the evaporated film thins out to clear glass (no sharp edge)


def _getter_band(z0, z1):
    shell = _inner(0.955, z0) - _inner(0.94, z0 - 1.0)
    return shell & Pos(0, 0, z0) * Box(2 * R, 2 * R, z1 - z0, align=(Align.CENTER, Align.CENTER, Align.MIN))


def getter():
    """thin dark mirror on the inside of the dome and the top few mm of the straight part."""
    return _getter_band(GETTER_Z, HC + 4.6)


def getter_fade():
    """the band under the mirror where the film thins out; renderers fade it from clear (bottom) to the mirror (top)."""
    return _getter_band(GETTER_Z - GETTER_FADE, GETTER_Z)


def _seg_faces(digit, dp):
    """italic 7-segment digit: (lit, unlit, pockets). lit/unlit are thin phosphor layers at the bottom of the pockets,
    RECESS behind the panel face; pockets are the solids to cut out of the panel (tube frame)."""
    w, h, t, gap = DIGIT_W, DIGIT_H, 0.85, 0.28
    hw, hh, zc = w / 2, h / 2, DIGIT_Z0 + DIGIT_H / 2

    def P(u, v):
        return Vector(u + v * math.tan(SLANT), PANEL_FRONT, zc + v)

    def hbar(v):
        return [P(-hw + gap + t * 0.5, v), P(-hw + gap + t, v + t / 2), P(hw - gap - t, v + t / 2),
                P(hw - gap - t * 0.5, v), P(hw - gap - t, v - t / 2), P(-hw + gap + t, v - t / 2)]

    def vbar(u, v0, v1):
        return [P(u, v0 + gap + t * 0.5), P(u + t / 2, v0 + gap + t), P(u + t / 2, v1 - gap - t),
                P(u, v1 - gap - t * 0.5), P(u - t / 2, v1 - gap - t), P(u - t / 2, v0 + gap + t)]

    segs = {"a": hbar(hh - t / 2), "g": hbar(0), "d": hbar(-hh + t / 2), "f": vbar(-hw + t / 2, 0, hh),
            "b": vbar(hw - t / 2, 0, hh), "e": vbar(-hw + t / 2, -hh, 0), "c": vbar(hw - t / 2, -hh, 0)}
    on = FONT.get(digit, "")
    lit = [s for k, s in segs.items() if k in on]
    unlit = [s for k, s in segs.items() if k not in on]
    dot = [P(hw + 0.6 + 0.45 * math.cos(a), -hh + 0.45 + 0.45 * math.sin(a)) for a in (i * math.pi / 8 for i in range(16))]
    (lit if dp else unlit).append(dot)
    face = lambda pts, dy: Pos(0, dy, 0) * Face(Wire.make_polygon(pts, close=True))
    layer = lambda pts: extrude(face(pts, RECESS), 0.03, dir=(0, 1, 0))
    pocket = lambda pts: extrude(face(pts, -0.01), RECESS + 0.04, dir=(0, 1, 0))
    return [layer(p) for p in lit], [layer(p) for p in unlit], [pocket(p) for p in lit + unlit]


def lead_dir(k):
    """unit (x, y) of lead k from the tube axis (lead 9 ~front, counter-clockwise from above), as in manual/model.py."""
    a = math.radians(87 - (k - 9) * 30)
    return math.cos(a), -math.sin(a)


def _rod(a, b, r):
    a, b = Vector(a), Vector(b)
    d = b - a
    return Plane(origin=a, z_dir=d.normalized()) * Cylinder(r, d.length, align=(Align.CENTER, Align.CENTER, Align.MIN))


def tube(X, Y, zg, board_top, digit="8", dp=False):
    """parts of one fitted tube at STEP (X, Y), glass bottom at height zg, leads into the board top at board_top.
    Returns {material: [shapes]}."""
    out = {"glass": [glass()], "getter": [getter()], "getter_fade": [getter_fade()], "mesh": [], "mica": [],
           "panel": [], "grid": [], "lit": [], "unlit": [], "lead": [], "seal": []}
    # anode panel behind the digit with the segment pockets, phosphor in the pockets, screen grid in front in a thin
    # frame, two support rods
    yp = -INSET + 0.15
    zc = DIGIT_Z0 + DIGIT_H / 2
    lit, unlit, pockets = _seg_faces(digit, dp)
    panel = Pos(0, yp, zc) * Box(8.0, PANEL_T, 15.0)
    for p in pockets:
        panel = panel - p
    out["panel"].append(panel)
    out["lit"] += lit
    out["unlit"] += unlit
    gy, gw, gh = PANEL_FRONT - GRID_GAP, 7.2, 11.6
    out["grid"].append(Pos(0, gy, zc) * Box(gw, 0.02, gh))
    for sx, sz, bw, bh in ((0, gh / 2, gw + 0.5, 0.25), (0, -gh / 2, gw + 0.5, 0.25), (-gw / 2, 0, 0.25, gh), (gw / 2, 0, 0.25, gh)):
        out["mesh"].append(Pos(sx, gy, zc + sz) * Box(bw, 0.08, bh))
    for sx in (-4.25, 4.25):
        out["mesh"].append(Pos(sx, yp, 2.0) * Cylinder(0.25, 21.5, align=(Align.CENTER, Align.CENTER, Align.MIN)))
    out["mica"].append(Pos(0, yp + 0.3, DIGIT_Z0 - 4.4) * Box(8.6, 2.6, 1.0))
    # leads: copper-red seal through the base, then out and down to the ring pads and through the board
    dz = board_top - zg
    for k in range(1, 13):
        dx, dy = lead_dir(k)
        g = (2.65 * dx, 2.65 * dy)
        out["seal"].append(Pos(g[0], g[1], 0.05) * Cylinder(0.24, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN)))
        pad = (5.0 * dx, 5.0 * dy)
        out["lead"].append(_rod((g[0], g[1], 0.05), (pad[0], pad[1], dz + 0.15), 0.19))
        out["lead"].append(_rod((pad[0], pad[1], dz + 0.15), (pad[0], pad[1], dz - 3.4), 0.19))
    return {m: [Pos(X, Y, zg) * s for s in v] for m, v in out.items()}
