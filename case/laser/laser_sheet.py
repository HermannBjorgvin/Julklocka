"""Laser files for the case: 3 mm black acrylic, one 300 x 300 sheet (Falcon2 Pro 60 W blue diode: black acrylic cuts,
clear doesn't).

  calibration.dxf/.svg   a strip along the bottom of the sheet, cut out as a gauge to take home: 14 tube holes 9.90-11.20
                         (finest near the measured 10.15) and M3 holes 3.0-3.6 in 0.1 mm steps, each with its size
                         engraved above it, and a 15.00 mm square whose drop-out shows the kerf
  plates_tX_sY.dxf/.svg  5 top + 5 bottom plates, tube holes X (in both: the bottom plate is also the tube guide) and
                         M3 holes Y, the sizes picked from the gauge (default 10.15 / 3.0); one pair gets bigger tube
                         holes (--big, default 10.40) for the fatter tubes
  layout.png             preview of the whole sheet

All files share one frame: mm, origin at the sheet's front-left corner, y up. Layers: CUT red, ENGRAVE blue (fill).
The sheet already lost two gauge strips along its front edge (the first right at the edge, the second 7 mm above it),
so the plates fill the 246 mm left behind them: six stand on end side by side along the back, two rows of two lie flat
in front, the block 291 x 218 mm, 10 mm from the back edge, 4.5 mm from the sides and 18 mm clear of the second strip's
cut. Flat plates are as seen from above, front edge down; standing ones are turned 90 degrees anticlockwise, front edge
to the right (the top plate's BOOT/RESET holes only line up with the face that was up in the laser facing up on the
clock).
usage: .venv-cad/bin/python laser_sheet.py [--tube 10.15] [--screw 3.0] [--big 10.40]"""
import argparse
import math
import os
import ezdxf
from PIL import Image, ImageDraw, ImageFont
from build123d import Text, Align

HERE = os.path.dirname(os.path.abspath(__file__))
SHEET = 300.0

# plate (as case/out/top_plate.dxf: 118 x 46, r3, origin front-left, seen from above)
W, D, R = 118.0, 46.0, 3.0
TUBES = [(13.5 + 13 * i, 9.75) for i in range(8)]
HOLES = [(4.0, 4.0), (114.0, 4.0), (4.0, 42.0), (114.0, 42.0)]
PINS = [(76.3, 30.6), (82.5, 30.6)]   # BOOT, RESET poke holes
PIN_D = 2.2

# gauge
# tube holes: 10.10-11.20 on a log scale (steps 0.05 near the measured 10.15 glass, 0.18 at the top), plus 9.90 and
# 10.00 below it: the kerf makes every hole come out larger than drawn, so the snug one may be under 10.10
TUBE_SIZES = [9.90, 10.00] + [round(10.1 + 1.1 * (1.15 ** k - 1) / (1.15 ** 11 - 1), 2) for k in range(12)]
SCREW_SIZES = [round(3.0 + 0.1 * k, 2) for k in range(7)]    # 3.0 .. 3.6
KERF_SQ = 15.0
HOLE_Y = 17.5                                                # hole centres; the gauge spans y 8 .. 31.5

# plates: the front of the sheet is gone up to the second gauge strip (strip 23.5 + gap 7 + strip 23.5), so six plates
# stand on end in a row along the back (3 mm apart) and two rows of two lie flat in front of them (4 mm apart)
STRIPS = [(0.0, 23.5), (30.5, 54.0)]               # the two gauge strips already cut out (y from, to)
ROT_GAP, GAP = 3.0, 4.0
ROT_Y = SHEET - 10.0 - W                           # 10 mm from the back edge
ROT_X = [(SHEET - (6 * D + 5 * ROT_GAP)) / 2 + i * (D + ROT_GAP) for i in range(6)]
FLAT_X = ((SHEET - 2 * W - GAP) / 2, (SHEET - 2 * W - GAP) / 2 + W + GAP)
FLAT_Y = (ROT_Y - GAP - D, ROT_Y - 2 * (GAP + D))
# (x0, y0, standing, top plate, big holes): four tops and two bottoms standing, two bottoms in the back flat row, and
# Hermann's own pair (top left, bottom right) in the front flat row
PLACES = ([(x, ROT_Y, True, i < 4, False) for i, x in enumerate(ROT_X)]
          + [(FLAT_X[0], FLAT_Y[0], False, False, False), (FLAT_X[1], FLAT_Y[0], False, False, False),
             (FLAT_X[0], FLAT_Y[1], False, True, True), (FLAT_X[1], FLAT_Y[1], False, False, True)])


def text_loops(s, x, y, size):
    """engrave outlines of s, centred on x with its baseline at y, as closed point loops."""
    t = Text(s, font_size=size, align=(Align.CENTER, Align.MIN))
    loops = []
    for f in t.faces():
        for w in f.wires():
            n = max(12, int(w.length / 0.08))
            loops.append([(x + p.X, y + p.Y) for p in (w.position_at(i / n) for i in range(n))])
    return loops


def gauge():
    cut, eng = [], []   # cut: ("circle", x, y, d) | ("rrect", x0, y0, x1, y1, r) | ("rect", ...); eng: point loops
    xs, x = [], 0.0
    for d in TUBE_SIZES:
        xs.append(("tube", d, x))
        x += 14.0
    x += 1.0
    for d in SCREW_SIZES:
        xs.append(("screw", d, x))
        x += 7.0
    x += 7.0
    xs.append(("kerf", KERF_SQ, x))
    span0, span1 = -TUBE_SIZES[-1] / 2, x + KERF_SQ / 2
    off = (SHEET - (span1 - span0)) / 2 - span0       # centre the strip on the sheet
    for kind, d, cx in xs:
        cx += off
        if kind == "kerf":
            cut.append(("rect", cx - d / 2, HOLE_Y - d / 2, cx + d / 2, HOLE_Y + d / 2))
            eng += text_loops(f"{d:.2f}", cx, HOLE_Y + d / 2 + 1.4, 2.8)
        else:
            cut.append(("circle", cx, HOLE_Y, d))
            big = TUBE_SIZES[-1] if kind == "tube" else SCREW_SIZES[-1]   # one baseline per row
            eng += text_loops(f"{d:.2f}" if kind == "tube" else f"{d:.1f}", cx, HOLE_Y + big / 2 + 1.4,
                              3.0 if kind == "tube" else 2.6)
    cut.append(("rrect", off + span0 - 6.0, 8.0, off + span1 + 6.0, 31.5, 3.0))   # the gauge's outline, cut last
    return cut, eng


def place(x0, y0, standing):
    """plate frame -> sheet: flat as seen from above, or standing (turned 90 degrees anticlockwise, front edge right)."""
    return (lambda x, y: (x0 + D - y, y0 + x)) if standing else (lambda x, y: (x0 + x, y0 + y))


def plates(tube, screw, big=None):
    """big: tube hole size for the pair marked big in PLACES (Hermann's own set, for the fatter tubes)."""
    cut, outlines = [], []
    for x0, y0, standing, top, is_big in PLACES:
        t = big if (big and is_big) else tube
        # both plates get the tube holes: the bottom plate doubles as the tube guide during assembly (15 mm above the
        # top plate on 15+6 standoffs) and then goes on the bottom turned 180 degrees, its holes at the back
        holes = [(x, y, screw) for x, y in HOLES] + [(x, y, t) for x, y in TUBES]
        if top:
            holes += [(x, y, PIN_D) for x, y in PINS]
        f = place(x0, y0, standing)
        cut += [("circle", *f(x, y), d) for x, y, d in holes]
        w, h = (D, W) if standing else (W, D)
        outlines.append(("rrect", x0, y0, x0 + w, y0 + h, R))
    return cut + outlines   # outlines after all the holes


def write_dxf(path, cut, eng):
    doc = ezdxf.new("R2010", setup=True)
    doc.units = ezdxf.units.MM
    doc.layers.add("CUT", color=1)
    doc.layers.add("ENGRAVE", color=5)
    msp = doc.modelspace()
    for loop in eng:
        msp.add_lwpolyline(loop, close=True, dxfattribs={"layer": "ENGRAVE", "color": 5})
    for c in cut:
        a = {"layer": "CUT", "color": 1}
        if c[0] == "circle":
            msp.add_circle((c[1], c[2]), c[3] / 2, dxfattribs=a)
        elif c[0] == "rect":
            _, x0, y0, x1, y1 = c
            msp.add_lwpolyline([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], close=True, dxfattribs=a)
        else:
            _, x0, y0, x1, y1, r = c
            b = math.tan(math.radians(22.5))   # bulge of a 90 degree arc
            pts = [(x0 + r, y0, 0), (x1 - r, y0, b), (x1, y0 + r, 0), (x1, y1 - r, b), (x1 - r, y1, 0), (x0 + r, y1, b),
                   (x0, y1 - r, 0), (x0, y0 + r, b)]
            msp.add_lwpolyline(pts, format="xyb", close=True, dxfattribs=a)
    doc.saveas(path)


def write_svg(path, cut, eng):
    f = lambda y: SHEET - y   # SVG y runs down
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{SHEET:g}mm" height="{SHEET:g}mm" viewBox="0 0 {SHEET:g} {SHEET:g}">',
         '<g id="ENGRAVE" fill="#0000ff" stroke="#0000ff" stroke-width="0.05" fill-rule="evenodd">']
    if eng:
        o.append('<path d="' + " ".join("M" + " L".join(f"{x:.3f},{f(y):.3f}" for x, y in loop) + " Z" for loop in eng) + '"/>')
    o.append('</g><g id="CUT" fill="none" stroke="#ff0000" stroke-width="0.1">')
    for c in cut:
        if c[0] == "circle":
            o.append(f'<circle cx="{c[1]:.3f}" cy="{f(c[2]):.3f}" r="{c[3] / 2:.3f}"/>')
        else:
            x0, y0, x1, y1 = c[1:5]
            r = c[5] if c[0] == "rrect" else 0
            o.append(f'<rect x="{x0:.3f}" y="{f(y1):.3f}" width="{x1 - x0:.3f}" height="{y1 - y0:.3f}" rx="{r:g}"/>')
    o.append("</g></svg>")
    open(path, "w").write("\n".join(o))


def preview(path, layers, labels=(), hl=None):
    """labels: (x, y, text, colour) in mm, preview only (not in the cut files); hl: {hole size: colour}."""
    s = 4
    im = Image.new("RGB", (int(SHEET * s) + 40, int(SHEET * s) + 40), "white")
    d = ImageDraw.Draw(im)
    try:
        font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 15)
    except OSError:
        font = ImageFont.load_default()
    P = lambda x, y: (20 + x * s, 20 + (SHEET - y) * s)
    d.rectangle([P(0, SHEET), P(SHEET, 0)], fill="#1b1b1d", outline="#888")
    for cut, eng, color in layers:
        for c in cut:
            if c[0] == "circle":
                (x, y), r = P(c[1], c[2]), c[3] / 2 * s
                d.ellipse([x - r, y - r, x + r, y + r], outline=(hl or {}).get(round(c[3], 2), color), width=2)
            else:
                x0, y0, x1, y1 = c[1:5]
                d.rounded_rectangle([P(x0, y1), P(x1, y0)], radius=(c[5] if c[0] == "rrect" else 0) * s, outline=color,
                                    width=2)
        for loop in eng:
            d.polygon([P(x, y) for x, y in loop], outline="#7fa7ff")
    for x, y, t, color in labels:
        d.text(P(x, y), t, fill=color, font=font, anchor="mm")
    im.save(path)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--tube", type=float, default=10.15)
    ap.add_argument("--screw", type=float, default=3.0)
    ap.add_argument("--big", type=float, default=10.40, help="tube holes of the bottom row's pair (0 = same as --tube)")
    a = ap.parse_args()
    gc, ge = gauge()
    write_dxf(os.path.join(HERE, "calibration.dxf"), gc, ge)
    write_svg(os.path.join(HERE, "calibration.svg"), gc, ge)
    pc = plates(a.tube, a.screw, a.big)
    name = f"plates_t{a.tube:.2f}_s{a.screw:.2f}" + (f"_big{a.big:.2f}" if a.big else "")
    write_dxf(os.path.join(HERE, name + ".dxf"), pc, [])
    write_svg(os.path.join(HERE, name + ".svg"), pc, [])
    lab = []
    for x0, y0, standing, top, is_big in PLACES:
        big = a.big and is_big
        c = "#5fd7ff" if big else "#bbbbbb"
        t = f"{a.big if big else a.tube:.2f}"
        if standing:   # in the strip left of the tube holes, clear of the BOOT/RESET holes
            words = ["TOP"] if top else ["BOTTOM", "GUIDE"]
            lab += [(x0 + 16, y0 + 62 - 5.5 * i, w, c) for i, w in enumerate(words + [f"tube {t}", f"M3 {a.screw:.2f}"])]
        else:
            lab += [(x0 + 40, y0 + 36, "TOP" if top else "BOTTOM / GUIDE", c),
                    (x0 + 40, y0 + 29, f"tubes {t}   screws {a.screw:.2f}", c)]
    # the two gauge strips already cut out of the front of the sheet (the gauge file draws one at y 8 .. 31.5)
    sh = lambda c, dy: [(k[0], k[1], k[2] + dy, *k[3:]) if k[0] == "circle" else (k[0], k[1], k[2] + dy, k[3], k[4] + dy, *k[5:]) for k in c]
    strips = [(sh(gc, y0 - 8.0), [[(x, y + y0 - 8.0) for x, y in loop] for loop in ge], "#ff5050") for y0, _ in STRIPS]
    lab.append((SHEET / 2, 27, "gauge strips already cut (not in the plates file)", "#ff8080"))
    preview(os.path.join(HERE, "layout.png"), strips + [(pc, [], "#ffb000")], lab,
            {round(a.big, 2): "#5fd7ff"} if a.big else None)
    oc = [c for c in pc if c[0] == "rrect"]
    x0, x1 = min(c[1] for c in oc), max(c[3] for c in oc)
    y0, y1 = min(c[2] for c in oc), max(c[4] for c in oc)
    print(f"plates x {x0:.1f}-{x1:.1f}, y {y0:.1f}-{y1:.1f} ({y0 - STRIPS[-1][1]:.1f} mm clear of the second strip) | "
          f"wrote calibration.*, {name}.*, layout.png")
