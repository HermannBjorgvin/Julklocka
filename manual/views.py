"""Scenes for the JULKLOCKA booklet: each scene is a list of shapes + a camera. Hidden-line results are cached in
cad/cache (delete the folder after changing model.py)."""
import math, os, pickle
from build123d import Box, Pos, Rot, Compound, Vector, Cylinder, Align
from model import *
from hlr import Camera, azel, hlr, Drawing

CACHE = os.path.join(HERE, "cad", "cache")
os.makedirs(CACHE, exist_ok=True)
SCENES = {}
ISO = (-28, 24)          # house view: from the front left, a little above


def scene(name):
    def deco(fn):
        SCENES[name] = fn
        return fn
    return deco


def get(name):
    fp = os.path.join(CACHE, name + ".pkl")
    if os.path.exists(fp):
        d = pickle.load(open(fp, "rb"))
    else:
        r = SCENES[name]()
        shapes, view, up = r[0], r[1], r[2]
        opts = r[3] if len(r) > 3 else {}
        cam = Camera(view, up)
        layers = hlr([s for s in shapes if s is not None], cam, poly=opts.get("poly", False))
        extra = {}
        for key, (shp, mode) in opts.get("faces", {}).items():
            extra[key] = face_polys(shp, cam, mode)
        d = {"view": view, "up": up, "layers": layers, "extra": extra}
        pickle.dump(d, open(fp, "wb"))
        print("rendered", name)
    d["cam"] = Camera(d["view"], d["up"])
    return d


def drawing(name, box=None, scale=None, anchor=None, at=None):
    d = get(name)
    dr = Drawing(d["cam"], d["layers"], box=box, scale=scale, anchor=anchor, at=at)
    dr.extra = d["extra"]
    return dr


def face_polys(shapes, cam, mode="facing"):
    """3D boundary polygons of faces. mode 'facing': faces turned to the camera; ('plane', axis, value): cut faces."""
    out = []
    for s in shapes:
        for f in s.faces():
            try:
                n = f.normal_at()
            except Exception:
                continue
            if mode == "facing":
                if n.dot(Vector(*cam.z)) <= 1e-3:
                    continue
            else:
                _, axis, val = mode
                c = f.center()
                comp = {"x": (c.X, n.X), "y": (c.Y, n.Y), "z": (c.Z, n.Z)}[axis]
                if abs(comp[0] - val) > 1e-3 or abs(abs(comp[1]) - 1) > 1e-3:
                    continue
            loops = []
            for w in [f.outer_wire()] + list(f.inner_wires()):
                N = int(max(8, min(400, w.length / 0.3)))
                loops.append([tuple(w.position_at(i / N)) for i in range(N)])
            out.append(loops)
    return out


def crop(shapes, x0, x1, y0=-200, y1=200, z0=-200, z1=200):
    box = Pos((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2) * Box(x1 - x0, y1 - y0, z1 - z0)
    out = []
    for s in shapes:
        if s is None:
            continue
        for sol in (s.solids() if hasattr(s, "solids") else [s]):
            bb = sol.bounding_box()
            if bb.max.X < x0 or bb.min.X > x1 or bb.max.Y < y0 or bb.min.Y > y1 or bb.max.Z < z0 or bb.min.Z > z1:
                continue
            if bb.min.X >= x0 and bb.max.X <= x1 and bb.min.Y >= y0 and bb.max.Y <= y1 and bb.min.Z >= z0 and bb.max.Z <= z1:
                out.append(sol)
            else:
                r = sol & box
                if r is not None and r.volume > 1e-6:
                    out.append(r)
    return out


def flip(shapes, lift=0.0):
    """turn the clock over sideways (about the Y axis): x -> 118 - x, z -> lift - z."""
    return [Pos(118, 0, lift) * Rot(0, 180, 0) * s for s in shapes if s is not None]


def flip_pt(p, lift=0.0):
    return (118 - p[0], p[1], lift - p[2])


def populated(detail=False):
    """the board as it is handed out: all SMD parts soldered on and the coin cell in its clip. detail: with the pads
    and holes of the bare board (close views) instead of the cleaned-up body."""
    return [board() if detail else board_clean()] + components() + [coin_cell(BT1[0], BT1[1], T_BOARD + 0.25)]


def hw_all(top=True, bottom=True, jig_screws=True):
    """the standoffs at the four holes; jig_screws: the short screws that hold them from underneath while the tubes
    are soldered (up through F and the board, 1.5 mm into E, clear of the long standoff's stud coming down)."""
    s = []
    for x, y in HOLES:
        if top:
            s += standoff_e(x, y)
        if bottom:
            s += standoff_f(x, y)
            if jig_screws:
                s += screw(x, y, Z_PB, down=False)
    return s


def jig(screws=True):
    """the soldering jig: the bottom plate as tube guide on the four long standoffs, above the top plate."""
    s = [plate(False, guide=True)]
    for x, y in HOLES:
        s += standoff_g(x, y)
        if screws:
            s += screw(x, y, Z_GTT)
    return s


def top_assembly(screws=True, guide=True):
    s = populated() + hw_all() + [plate(True)]
    if guide:
        s += jig(screws)
    elif screws:
        for x, y in HOLES:
            s += screw(x, y, Z_PTT)
    return s


def both_plates():
    return [plate(True), plate(False, guide=True)]


PUTTY_Z = Z_GTT + 0.85          # the putty sits on the guide plate


def putty_pair(x, y):
    return [putty(x, y - R_GLASS - 1.25, PUTTY_Z), putty(x, y + R_GLASS + 1.25, PUTTY_Z)]


# ---------------------------------------------------------------------------------------------- scenes ----
@scene("cover")
def _():
    return clock(leads=None), azel(-28, 22), (0, 0, 1)


@scene("pA")
def _():
    return populated(True), azel(-28, 32), (0, 0, 1)


@scene("pB")
def _():
    return [plate(True)], azel(-28, 32), (0, 0, 1)


@scene("pC")
def _():
    return [plate(False)], azel(-28, 32), (0, 0, 1)


@scene("pD")
def _():
    return tube(0, 0, 0, leads=None), azel(-22, 14), (0, 0, 1)


@scene("pE")
def _():
    return standoff_e(0, 0), azel(-28, 22), (0, 0, 1)


@scene("pF")
def _():
    return standoff_f(0, 0), azel(-28, 22), (0, 0, 1)


@scene("pG")
def _():
    return screw(0, 0, 0), azel(-28, 28), (0, 0, 1)


@scene("pK")
def _():
    return screw(0, 0, 0, length=SCREW_LONG), azel(-28, 28), (0, 0, 1)


@scene("pJ")
def _():
    return standoff_g(0, 0, 0), azel(-28, 22), (0, 0, 1)


@scene("pI")
def _():
    return [putty(0, 0, 0, 5.5, 4.2, 3.0), putty(3.5, 2, 1.5, 3.5, 3.0, 2.4)], azel(-28, 30), (0, 0, 1)


E_LIFT, F_DROP, FS_DROP = 14.0, 9.0, 20.0


@scene("s4hw")   # the standoffs going on once the tubes stand in the board
def _():
    s = populated(True) + _tubes8()
    for x, y in HOLES:
        s += [Pos(0, 0, E_LIFT) * p for p in standoff_e(x, y)]
        s += [Pos(0, 0, -F_DROP) * p for p in standoff_f(x, y)]
        s += [Pos(0, 0, -FS_DROP) * p for p in screw(x, y, Z_PB, down=False)]
    return s, azel(-28, 26), (0, 0, 1)


# the jig going on over the 8 tubes standing in the board, exploded: top plate (above the tube tips), long standoffs,
# guide plate, screws (each lifted this far from its place)
PLATE_LIFT, G_LIFT, GUIDE_LIFT, SCREW_LIFT = 32.0, 46.0, 56.0, 70.0


@scene("s2")
def _():
    s = populated() + hw_all() + _tubes8() + [Pos(0, 0, PLATE_LIFT) * plate(True), Pos(0, 0, GUIDE_LIFT) * plate(False, guide=True)]
    for x, y in HOLES:
        s += [Pos(0, 0, G_LIFT) * p for p in standoff_g(x, y)]
        s += [Pos(0, 0, SCREW_LIFT) * p for p in screw(x, y, Z_GTT)]
    return s, azel(-28, 26), (0, 0, 1)


@scene("s3a")
def _():
    return tube(0, 0, 0, leads=None), azel(0, 4), (0, 0, 1)


@scene("s3b")
def _():
    x, y = TUBES[0]
    s = crop([board_body()], x - 9, x + 9, y - 9, y + 9, -1, 3)
    for f in board().faces():
        c = f.center()
        if c.Z > 1.4 and math.hypot(c.X - x, c.Y - y) < 7.6:
            s.append(f)
    return s, (0, 0, 1), (0, 1, 0)


@scene("s3c_bad")
def _():
    return tube(0, 0, 0, leads=None), azel(-30, 6), (0, 0, 1)


@scene("s3c_ok")
def _():
    return tube(0, 0, 0, leads=None), azel(-30, 6), (0, 0, 1)


@scene("tip")   # a loose tube held leads up, for the lead-trimming tip
def _():
    return [Rot(180, 0, 0) * p for p in tube(0, 0, 0, leads=None)], azel(-30, 26), (0, 0, 1)


T3_Z = 44.0


@scene("s3in")   # the first tube on its way into the board, before any plate is on
def _():
    s = populated(True) + tube(*TUBES[0], zg=T3_Z, leads=None)
    return s, azel(-28, 26), (0, 0, 1)


@scene("s4k")    # the pin check: one tube's leads through the board, seen from underneath
def _():
    x, y = TUBES[0]
    s = crop([board()] + components(), x - 12, x + 12, y - 12, y + 12)
    s += tube(x, y, leads="fitted")
    fl = flip(crop(s, x - 12, x + 12, y - 12, y + 12, -9, 3))
    return fl, azel(-24, 48), (0, 0, 1)


@scene("s4b")  # cut-away
def _():
    x, y = TUBES[0]
    sl = [board_clean()] + both_plates() + tube(x, y, hollow=True, leads="fitted") + putty_pair(x, y)
    cut = crop(sl, x - 7, x, -5, 52, -6, 60)
    behind = []
    for hx, hy in HOLES[0:1] + HOLES[2:3]:
        behind += standoff_e(hx, hy) + standoff_g(hx, hy) + screw(hx, hy, Z_GTT)
    shapes = cut + behind
    return shapes, (1, 0, 0), (0, 0, 1), {"faces": {"cut": (cut, ("plane", "x", x))}}


@scene("s4c")
def _():
    s = crop([plate(False, guide=True)], 2, 44, -2, 22)
    for i in range(3):
        s += tube(*TUBES[i], leads=None)
    for i in range(3):
        s += putty_pair(*TUBES[i])
    return s, (0, 0, 1), (0, 1, 0)


LIFT6 = 34.0 + Z_GTT + 1.9      # soldering: the guide plate's screw heads resting on 34 mm boxes
LIFT11 = 34.0 + Z_PTT + 1.9     # bottom plate: the top plate's screw heads on them


def boxes6():
    b1, r1 = gift_box(-22, 7.0, 0, 29, 32, 34.0)
    b2, r2 = gift_box(111, 7.0, 0, 29, 32, 34.0)
    return [b1, b2], r1, r2


@scene("s6")
def _():
    x, y = TUBES[0]
    s = populated() + hw_all() + [plate(True)] + jig()
    for x, y in TUBES:
        s += tube(x, y, leads="fitted", below=11.0) + putty_pair(x, y)
    return flip(s, LIFT6), azel(-28, 26), (0, 0, 1)


@scene("s6b")
def _():
    x, y = TUBES[0]
    s = crop([board()] + components(), x - 12, x + 12, y - 12, y + 12)
    s += tube(x, y, leads="fitted")
    s.append(solder_fillet(x + 5.0 * lead_dir(3)[0], y + 5.0 * lead_dir(3)[1]))
    fl = flip(crop(s, x - 12, x + 12, y - 12, y + 12, -9, 3))
    return fl, azel(-24, 48), (0, 0, 1)


TRIMMED7 = {1, 2, 3, 4, 10, 11}


@scene("s7")
def _():
    x, y = TUBES[0]
    s = crop([board_clean()], x - 10, x + 10, y - 10, y + 10)
    for k in range(1, 12):
        dx, dy = lead_dir(k)
        px, py = x + 5 * dx, y + 5 * dy
        s.append(solder_fillet(px, py))
        L = 2.2 if k in TRIMMED7 else 9.0
        s.append(Pos(px, py, 0) * Cylinder(0.19, L, align=(Align.CENTER, Align.CENTER, Align.MAX)))
    return flip(s), azel(-18, 30), (0, 0, 1)


@scene("s8a")
def _():
    return top_assembly() + _tubes8(), azel(-28, 26), (0, 0, 1)


def _row(bad=None):
    s = crop(both_plates(), 1, 117, -2, 22)
    for i in range(8):
        zg = Z_GLASS + (2.6 if (bad == "high" and i == 5) else 0)
        rot = 28 if (bad == "turn" and i == 5) else 0
        s += tube(*TUBES[i], zg=zg, rot=rot, leads=None)
    return s, azel(0, 7), (0, 0, 1)


@scene("s8_ok")
def _():
    return _row()


@scene("s8_high")
def _():
    return _row("high")


@scene("s8_turn")
def _():
    return _row("turn")


@scene("s9")
def _():
    x, y = TUBES[0]
    s = crop(both_plates(), x - 12, x + 12, -2, 24) + tube(x, y, leads=None)
    s += [Pos(*PUTTY9) * putty(x, y - R_GLASS - 1.25, PUTTY_Z)]
    return s, azel(-30, 22), (0, 0, 1)


PUTTY9 = (-18, -14, 4)


# the jig coming off again: long standoffs, guide plate (up over the tube tips) and its screws, lifted this far
OFF_G, OFF_GUIDE, OFF_SCREW = 18.0, 26.0, 40.0


def _tubes8():
    s = []
    for i in range(8):
        s += tube(*TUBES[i], leads=None)
    return s


@scene("s10")
def _():
    s = populated() + hw_all() + [plate(True)] + _tubes8() + [Pos(0, 0, OFF_GUIDE) * plate(False, guide=True)]
    for x, y in HOLES:
        s += [Pos(0, 0, OFF_G) * p for p in standoff_g(x, y)]
        s += [Pos(0, 0, OFF_SCREW) * p for p in screw(x, y, Z_GTT)]
    return s, azel(-28, 26), (0, 0, 1)


TOP_SCREW_LIFT = 14.0


@scene("s11a")   # the four screws that take the long standoffs' place
def _():
    s = populated() + hw_all() + [plate(True)] + _tubes8()
    for x, y in HOLES:
        s += [Pos(0, 0, TOP_SCREW_LIFT) * p for p in screw(x, y, Z_PTT)]
    return s, azel(-28, 26), (0, 0, 1)


BP_LIFT, BS_LIFT = 18.0, 20.0


@scene("s11")
def _():
    s = populated() + hw_all(jig_screws=False) + [plate(True)]
    for hx, hy in HOLES:
        s += screw(hx, hy, Z_PTT)
    for i in range(8):
        s += tube(*TUBES[i], leads="trimmed")
    fl = flip(s, LIFT11)
    bp = Pos(0, 0, BP_LIFT) * flip([plate(False)], LIFT11)[0]
    sc = []
    for hx, hy in HOLES:
        sc += [Pos(0, 0, BP_LIFT + BS_LIFT) * p for p in flip(screw(hx, hy, Z_PB - 3.0, down=False, length=SCREW_LONG), LIFT11)]
    return fl + [bp] + sc, azel(-28, 26), (0, 0, 1)


@scene("s12a")
def _():
    s = clock(leads=None) + usb_plug(T_BOARD + 1.6)
    return s, azel(128, 22), (0, 0, 1)


@scene("s12b")
def _():
    return clock(leads=None, comps=False), azel(-24, 14), (0, 0, 1)


if __name__ == "__main__":
    import sys, time
    names = sys.argv[1:] or list(SCENES)
    for n in names:
        t = time.time()
        get(n)
        print(f"{n}: {time.time() - t:.1f}s")
