"""3D parts for the JULKLOCKA booklet drawings (build123d). Units mm.

Board frame (KiCad STEP export with --user-origin 84x96mm, see export_cad.py): X right along the board (0..118), Y
towards the back (front edge Y=0, back edge Y=46), board bottom Z=0, top Z=T_BOARD. Tubes stand in a row near the
front edge; the coin cell, BOOT/RESET and the side buttons are on the top side too (v5).
"""
import math, os
from functools import lru_cache
from build123d import *

HERE = os.path.dirname(os.path.abspath(__file__))
T_BOARD = 1.51
BOARD_D = 46.0
STAND_TOP, STAND_BOT = 6.0, 3.0  # E: female-female 6 mm standoff (on the board in the jig, a foot in the end); F: nut, drawn 3 mm
SCREW, SCREW_LONG = 6.0, 20.0   # H: the jig's screws; I: down through the top plate, the board and the nuts into the foot
WASHER = 1.0                    # J: M3 x 6 x 1
Z_PT = T_BOARD + STAND_TOP      # top plate underside while it is part of the jig (on E)
Z_PTT = Z_PT + 3.0              # top plate top, in the jig
Z_PB = -STAND_BOT               # underside of the nut F below the board
Z_FT = T_BOARD + WASHER + STAND_BOT + WASHER   # the finished clock: top plate underside (washer, nut, washer on the board)
Z_FTT = Z_FT + 3.0              # ... and its top
Z_FOOT = -STAND_BOT - STAND_TOP  # underside of the feet: nut F, then E
SCREW_FIT = Z_FTT - Z_FOOT - 0.5  # the long screw as drawn in the clock: its end just inside the foot, not proud
STAND_JIG = 15.0                # G: male-female 15 + 6, on the clock only while the tubes are soldered
Z_GT = Z_PTT + STAND_JIG        # the bottom plate as tube guide: underside ...
Z_GTT = Z_GT + 3.0              # ... and top, 1.8 mm below the end of the straight glass
R_HOLE = 5.2                    # tube holes as drawn (laser file 10.15, about 10.4 after the kerf)
HOLES = [(4, 42), (114, 42), (4, 4), (114, 4)]  # H1 rear-left, H2 rear-right (antenna corner), H3, H4; all nylon
TUBES = [(13.5 + 13 * i, 9.75) for i in range(8)]
PIN_HOLES = [(76.3, 30.6), (82.5, 30.6)]       # BOOT, RESET (top plate: the buttons are on the top side)
BT1 = (13.8, 31.4)              # coin-cell clip, opening towards the left edge
USB = (55.0, 42.65)             # USB-C on the back edge
BUTTONS = {"SET": (116.2, 34.0), "UP": (116.2, 28.0), "DOWN": (116.2, 22.0)}   # right-hand edge, stems out +X
R_GLASS = 5.075
HC_GLASS = 25.8                 # top of the straight part of the glass
TIP_R, TIP_Z = 0.62, 6.5        # exhaust nub (as case/iv3a.py)
GLASS_TOP = HC_GLASS + TIP_Z + TIP_R   # glass tip above the glass bottom
Z_GLASS = 4.5                   # glass bottom when fitted: halfway up the gap, digit a plate thickness (3 mm) above the plate
DIGIT_Z0, DIGIT_H, DIGIT_W = 9.0, 9.4, 5.4


def lead_dir(k):
    """unit (x, y) direction of lead k from the tube axis (lead 9 ~front, numbering counter-clockwise from above)."""
    a = math.radians(87 - (k - 9) * 30)
    return (math.cos(a), -math.sin(a))


# ---------------------------------------------------------------- board ----
@lru_cache(None)
def board():
    return import_step(os.path.join(HERE, "cad", "board.step"))


@lru_cache(None)
def board_body():
    return max(board().solids(), key=lambda s: s.volume)


@lru_cache(None)
def board_clean():
    """board body without vias and the small tube-ring holes (for whole-clock views)."""
    from OCP.BRepAlgoAPI import BRepAlgoAPI_Defeaturing
    from build123d import Solid, import_brep, export_brep
    fp = os.path.join(HERE, "cad", "board_clean.brep")
    if os.path.exists(fp):
        return import_brep(fp)
    body = board_body()
    algo = BRepAlgoAPI_Defeaturing()
    algo.SetShape(body.wrapped)
    n = 0
    for f in body.faces():
        if f.geom_type.name == "CYLINDER" and f.radius < 0.5:
            algo.AddFaceToRemove(f.wrapped)
            n += 1
    algo.SetRunParallel(True)
    algo.Build()
    if not algo.IsDone():
        return body
    out = Solid(algo.Shape())
    export_brep(out, fp)
    return out


SHORT_LEAD = 9.0                # the short lead: long enough to come 3 to 4 mm out under the board


def lead_lines(x, y, zg, mode="free", lead_len=36.0, short=True, stair=0.0):
    """centre lines of the leads of a loose tube, as 3D polylines: (points, is_short). stair: each lead that much
    shorter than the one before, going round from the short lead (the trimming tip)."""
    out = []
    for k in range(1, 13):
        dx, dy = lead_dir(k)
        g = (x + 2.65 * dx, y + 2.65 * dy)
        if k == 12:
            if short:
                out.append(([(g[0], g[1], zg), (g[0], g[1], zg - SHORT_LEAD)], True))
            continue
        if mode == "bent":
            p1 = (g[0], g[1], zg - 1.2)
            p2 = (g[0] + 6 * dx, g[1] + 6 * dy, zg - 3.2)
            out.append(([(g[0], g[1], zg), p1, p2, (p2[0], p2[1], zg - 26)], False))
        else:
            out.append(([(g[0], g[1], zg), (g[0], g[1], zg - lead_len + stair * (k - 1))], False))
    return out


@lru_cache(None)
def components():
    f = import_step(os.path.join(HERE, "cad", "full.step"))
    sol = [s for s in f.solids() if s.volume < 6000]
    # USB-C, side buttons, coin-cell clip, LEDs, RTC: stand-ins from hardware/3d, hung on by export_cad.py
    return sol


# ---------------------------------------------------------------- plates ---
def plate(top=True, z0=None, guide=False):
    """top plate; bottom plate in its final place (turned 180 degrees: its tube holes at the back); or, guide=True,
    the bottom plate as tube guide 15 mm above the top plate, holes over the tubes."""
    z0 = (Z_PT if top else (Z_GT if guide else Z_PB - 3.0)) if z0 is None else z0
    big = TUBES if (top or guide) else [(118 - x, BOARD_D - y) for x, y in TUBES]
    with BuildPart() as p:
        with BuildSketch(Plane.XY.offset(z0)):
            with Locations((59, BOARD_D / 2)):
                RectangleRounded(118, BOARD_D, 3)
            with Locations(*HOLES):
                Circle(1.7, mode=Mode.SUBTRACT)
            with Locations(*big):
                Circle(R_HOLE, mode=Mode.SUBTRACT)
            if top:
                with Locations(*PIN_HOLES):
                    Circle(1.1, mode=Mode.SUBTRACT)
        extrude(amount=3.0)
    return p.part


# ---------------------------------------------------------------- hardware -
def _thread(z_top, length, r=1.5):
    """cylinder with ring grooves (reads as a thread in line art), from z_top downwards."""
    parts = []
    n = int(length / 0.5)
    for i in range(n):
        rr = r if i % 2 == 0 else r * 0.86
        parts.append(Pos(0, 0, z_top - (i + 0.5) * 0.5) * Cylinder(rr, 0.5))
    return parts


def _hex(h, z0):
    return Pos(0, 0, z0) * extrude(RegularPolygon(5.5 / math.sqrt(3), 6, rotation=30), amount=h)


def standoff_e(x, y, z0=T_BOARD):
    """female-female standoff above the board: hex from z0 up STAND_TOP, threaded hole in both ends."""
    h = _hex(STAND_TOP, z0)
    h = h - Pos(0, 0, z0 - 0.2) * Cylinder(1.25, 3.4, align=(Align.CENTER, Align.CENTER, Align.MIN))
    h = h - Pos(0, 0, z0 + STAND_TOP - 3.2) * Cylinder(1.25, 3.4, align=(Align.CENTER, Align.CENTER, Align.MIN))
    return [Pos(x, y, 0) * h]


def washer(x, y, z0):
    """flat washer J lying on z0."""
    w = Cylinder(3.0, WASHER, align=(Align.CENTER, Align.CENTER, Align.MIN)) - Cylinder(1.6, 4.0)
    return [Pos(x, y, z0) * w]


def standoff_f(x, y, z_top=0.0):
    """the nut F: hex STAND_BOT down from z_top, threaded right through."""
    h = _hex(STAND_BOT, z_top - STAND_BOT)
    h = h - Pos(0, 0, z_top - STAND_BOT - 0.2) * Cylinder(1.25, STAND_BOT + 0.4, align=(Align.CENTER, Align.CENTER, Align.MIN))
    return [Pos(x, y, 0) * h]


def standoff_g(x, y, z0=None):
    """the long male-female standoff of the soldering jig: hex STAND_JIG up from the top plate, its M3 stud down
    through the top plate into E, threaded hole in the top for the screw that holds the guide plate."""
    z0 = Z_PTT if z0 is None else z0
    h = _hex(STAND_JIG, z0)
    h = h - Pos(0, 0, z0 + STAND_JIG - 3.2) * Cylinder(1.25, 3.4, align=(Align.CENTER, Align.CENTER, Align.MIN))
    return [Pos(x, y, 0) * s for s in [h] + _thread(z0, 6.0)]


def screw(x, y, z, down=True, length=SCREW):
    """M3 cheese-head screw, underside of the head at z, shank pointing down (or up when down=False)."""
    head = Cylinder(2.75, 1.9, align=(Align.CENTER, Align.CENTER, Align.MIN))
    head = fillet(head.edges().group_by(Axis.Z)[-1], 0.45)
    cross = Pos(0, 0, 1.9) * (Box(3.0, 0.7, 2.0) + Box(0.7, 3.0, 2.0))
    head = head - cross
    parts = [head] + _thread(0, length)
    if not down:
        parts = [Rot(180, 0, 0) * s for s in parts]
    return [Pos(x, y, z) * s for s in parts]


# ---------------------------------------------------------------- tube -----
def tube(x, y, zg=Z_GLASS, rot=0.0, leads="fitted", hollow=False, lead_len=36.0, below=24.0):
    """IV-3A at (x, y), glass bottom at zg. leads: None | 'free' | 'fitted' | 'trimmed' | 'bent'."""
    hc = HC_GLASS
    glass = _glass(R_GLASS, hc)
    parts = []
    if hollow:
        inner = Pos(0, 0, 0.6) * _glass(R_GLASS - 0.5, hc - 0.6, tip=False)
        glass = glass - inner
        # digit anode plate + grid frame inside
        parts.append(Pos(0, -0.4, DIGIT_Z0 + DIGIT_H / 2 - 0.3) * Box(DIGIT_W + 1.0, 0.3, DIGIT_H + 1.2))
        parts.append(Pos(0, -1.2, DIGIT_Z0 + DIGIT_H / 2 - 0.3) * Box(DIGIT_W + 1.6, 0.15, DIGIT_H + 2.0))
        parts.append(Pos(0, 0, 0.6) * Cylinder(0.9, 7.5, align=(Align.CENTER, Align.CENTER, Align.MIN)))
    parts.append(glass)
    r_lead = 0.19
    if leads:
        for k in range(1, 13):
            dx, dy = lead_dir(k)
            g = (2.65 * dx, 2.65 * dy, 0)
            if k == 12:
                if leads in ("fitted", "trimmed"):   # through its own bare hole in the square: 3.5 mm out underneath, 1 mm once trimmed
                    pad = (5.0 * dx, 5.0 * dy)
                    p1 = Vector(pad[0], pad[1], T_BOARD + 0.3 - zg)
                    parts.append(_rod(Vector(g[0], g[1], 0), p1, r_lead))
                    parts.append(_rod(p1, Vector(pad[0], pad[1], -zg - (3.5 if leads == "fitted" else 1.0)), r_lead))
                else:
                    parts.append(Pos(*g) * Cylinder(r_lead, SHORT_LEAD, align=(Align.CENTER, Align.CENTER, Align.MAX)))
                continue
            if leads == "free":
                parts.append(Pos(*g) * Cylinder(r_lead, lead_len, align=(Align.CENTER, Align.CENTER, Align.MAX)))
            elif leads == "bent":
                # kinked right at the glass: the bad example
                parts.append(Pos(*g) * Rot(0, 0, 0) * Cylinder(r_lead, 1.2, align=(Align.CENTER, Align.CENTER, Align.MAX)))
                p0 = Vector(g[0], g[1], -1.2)
                p1 = p0 + Vector(dx * 6, dy * 6, -2.0)
                parts.append(_rod(p0, p1, r_lead))
                parts.append(_rod(p1, p1 + Vector(0, 0, -24), r_lead))
            else:
                pad = (5.0 * dx, 5.0 * dy)
                zb = T_BOARD + 0.3 - zg          # board top, relative to the glass bottom
                p0 = Vector(g[0], g[1], 0)
                p1 = Vector(pad[0], pad[1], zb)
                parts.append(_rod(p0, p1, r_lead))
                parts.append(_rod(p1, Vector(pad[0], pad[1], zb - T_BOARD - 0.3 - (below if leads == "fitted" else 1.0)), r_lead))
                if leads == "trimmed":
                    cone = Cone(0.95, r_lead, 1.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
                    parts.append(Pos(pad[0], pad[1], -zg) * Rot(180, 0, 0) * cone)
    return [Pos(x, y, zg) * Rot(0, 0, rot) * p for p in parts]


def _glass(R, hc, tip=True):
    """revolved envelope as on the real tube (same profile as case/iv3a.py): rounded base, straight part, a shoulder
    tapering into a short rounded exhaust nub."""
    k = R / R_GLASS
    dome = [(r * k, hc + dz) for r, dz in ((5.075, 0), (4.825, 1.6), (4.125, 3.0), (3.025, 4.1), (1.7, 4.8), (1.25, 5.3))]
    with BuildPart() as g:
        with BuildSketch(Plane.XZ):
            with BuildLine():
                Line((0, 0), (R - 1.0, 0))
                ThreePointArc((R - 1.0, 0), (R - 1.0 + math.sin(math.pi / 4), 1.0 - math.cos(math.pi / 4)), (R, 1.0))
                Line((R, 1.0), (R, hc))
                Spline(*dome, tangents=((0, 1), (-0.25, 1)))
                if tip:
                    Spline(dome[-1], (0.85, hc + 5.95), (TIP_R, hc + TIP_Z), tangents=((-0.25, 1), (0, 1)))
                    ThreePointArc((TIP_R, hc + TIP_Z), (TIP_R * math.cos(math.pi / 4), hc + TIP_Z + TIP_R * math.sin(math.pi / 4)),
                                  (0, hc + TIP_Z + TIP_R))
                    Line((0, hc + TIP_Z + TIP_R), (0, 0))
                else:
                    Polyline(dome[-1], (0, dome[-1][1]), (0, 0))
            make_face()
        revolve(axis=Axis.Z)
    return g.part


def _rod(a, b, r):
    a, b = Vector(a), Vector(b)
    d = b - a
    L = d.length
    if L < 1e-6:
        return None
    pl = Plane(origin=a, z_dir=d.normalized())
    return pl * Cylinder(r, L, align=(Align.CENTER, Align.CENTER, Align.MIN))


def solder_fillet(x, y):
    """solder cone on the underside of a tube pad (board underside at z=0, pointing down)."""
    return Pos(x, y, 0) * Rot(180, 0, 0) * Cone(1.0, 0.25, 1.1, align=(Align.CENTER, Align.CENTER, Align.MIN))


def digit_polys(x, y, zg=Z_GLASS, rot=0.0, digit="8", dp=False, inset=1.3):
    """7-segment digit as 3D polygons in the tube's digit plane. Returns (lit, unlit) lists of point lists."""
    r = math.radians(rot)
    ux = (math.cos(r), math.sin(r), 0.0)
    nf = (math.sin(r), -math.cos(r), 0.0)
    c = (x + nf[0] * inset, y + nf[1] * inset, zg + DIGIT_Z0 + DIGIT_H / 2)

    def P(u, v):
        return (c[0] + u * ux[0], c[1] + u * ux[1], c[2] + v)

    w, h, t, gap = DIGIT_W, DIGIT_H, 0.85, 0.28
    hw, hh = w / 2, h / 2

    def hbar(v):
        return [P(-hw + gap + t * 0.5, v), P(-hw + gap + t, v + t / 2), P(hw - gap - t, v + t / 2), P(hw - gap - t * 0.5, v),
                P(hw - gap - t, v - t / 2), P(-hw + gap + t, v - t / 2)]

    def vbar(u, v0, v1):
        return [P(u, v0 + gap + t * 0.5), P(u + t / 2, v0 + gap + t), P(u + t / 2, v1 - gap - t), P(u, v1 - gap - t * 0.5),
                P(u - t / 2, v1 - gap - t), P(u - t / 2, v0 + gap + t)]

    segs = {"a": hbar(hh - t / 2), "g": hbar(0), "d": hbar(-hh + t / 2),
            "f": vbar(-hw + t / 2, 0, hh), "b": vbar(hw - t / 2, 0, hh),
            "e": vbar(-hw + t / 2, -hh, 0), "c": vbar(hw - t / 2, -hh, 0)}
    on = {"0": "abcdef", "1": "bc", "2": "abged", "3": "abgcd", "4": "fgbc", "5": "afgcd", "6": "afgedc", "7": "abc",
          "8": "abcdefg", "9": "abcfgd", "-": "g", " ": ""}.get(digit or " ", "")
    lit = [segs[s] for s in segs if s in on]
    unlit = [segs[s] for s in segs if s not in on]
    dpp = [P(hw + 0.55 + 0.45 * math.cos(a), -hh + 0.45 + 0.45 * math.sin(a)) for a in [i * math.pi / 6 for i in range(12)]]
    (lit if dp else unlit).append(dpp)
    return lit, unlit



def coin_cell(x, y, z):
    c = Cylinder(10.0, 3.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
    c = chamfer(c.edges().group_by(Axis.Z)[-1], 0.4)
    return Pos(x, y, z) * c


def gift_box(x, y, z, w, d, h, ribbon=1.2):
    """box on the floor at (x, y, z) (min corner), ribbons around it; returns (box, ribbons)."""
    b = Pos(x, y, z) * Box(w, d, h, align=(Align.MIN, Align.MIN, Align.MIN))
    cx, cy = x + w / 2, y + d / 2
    r1 = Pos(cx, cy, z + h / 2) * Box(ribbon * 2, d + 0.6, h + 0.6)
    r2 = Pos(cx, cy, z + h / 2) * Box(w + 0.6, ribbon * 2, h + 0.6)
    return b, [r1, r2]


def ruler(x0, x1, y, z):
    return Pos((x0 + x1) / 2, y, z) * Box(x1 - x0, 14, 1.2, align=(Align.CENTER, Align.CENTER, Align.MIN))


def usb_plug(z_mid):
    x, y = USB[0], BOARD_D
    body = Pos(x, y + 6.5, z_mid) * Box(11.0, 12.0, 6.5)
    body = fillet(body.edges().filter_by(Axis.Y), 1.2)
    tip = Pos(x, y + 0.2, z_mid) * Box(8.3, 2.0, 2.5)
    cable = Pos(x, y + 12.5, z_mid) * Rot(-90, 0, 0) * Cylinder(1.8, 22, align=(Align.CENTER, Align.CENTER, Align.MIN))
    return [body, tip, cable]


def clock(top_plate=True, tubes=8, comps=True, leads="trimmed", tube_kw=None):
    """the finished clock, as a list of shapes: at each corner a long screw down through the top plate, a washer, a
    nut, a washer, the board and a nut into a 6 mm standoff, which is the foot. No bottom plate."""
    s = [board_clean()]
    if comps:
        s += components() + [coin_cell(BT1[0], BT1[1], T_BOARD + 0.25)]
    for x, y in HOLES:
        s += washer(x, y, T_BOARD) + standoff_f(x, y, Z_FT - WASHER) + washer(x, y, Z_FT - WASHER)
        s += standoff_f(x, y) + standoff_e(x, y, Z_FOOT)
        if top_plate:
            s += screw(x, y, Z_FTT, length=SCREW_FIT)
    if top_plate:
        s.append(plate(True, z0=Z_FT))
    for i in range(tubes):
        kw = dict(leads=leads)
        if tube_kw and i in tube_kw:
            kw.update(tube_kw[i])
        s += tube(*TUBES[i], **kw)
    return [p for p in s if p is not None]
