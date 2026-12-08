"""Top plate with a front that is bent down over the gap: the flat pattern, for one test piece.

The top plate is cut longer at the front. Heated along a line and bent 90 degrees down over a rounded former, the
extra length becomes a quarter-round and a short straight apron that hides the lights on the board from in front and
ends level with the underside of the bottom plate.

    side view, front to the left             H   top face of the top plate above the underside of the bottom plate
          ____________________ top plate     t   sheet thickness
        /  _________________                 r   inside radius of the bend = radius of the former's edge
       /  /   o  standoff, board             s   the bend starts this far behind the board's front edge (the front
      |  |   ===============                     standoffs and screw heads end 0.8-1.0 mm behind it, and must sit on flat)
      |  |   _______________ bottom plate    k   where in the thickness the sheet keeps its length (0.5 = the middle)
      |__|

    extension beyond the old front edge = (pi / 2) (r + k t)  +  (H - r - t)  -  s
                                           the bend             the straight apron
    the apron's inner face stands r - s in front of the board's and the bottom plate's front edge

Writes bent_front_test.dxf / .svg (layer CUT; mm; seen from above, the bent edge at the bottom) and
bent_front_profile.png (the side view, to scale). With --strips N, N practice strips of the same length lie beside the
plate: bend those first and measure them.

usage: .venv-cad/bin/python bent_front.py [--height 16.5] [--thick 3.0] [--radius 6] [--k 0.5] [--tube 10.40] [--strips 2]"""
import argparse
import math
import os
import ezdxf
from PIL import Image, ImageDraw, ImageFont
from laser_sheet import W, D, R, TUBES, HOLES, PINS, PIN_D

HERE = os.path.dirname(os.path.abspath(__file__))
SETBACK = 0.5        # s
STRIP_W, STRIP_GAP, STRIP_BACK = 20.0, 4.0, 30.0   # practice strips: width, spacing, flat length behind the bend


def geometry(H, t, r, k):
    arc = math.pi / 2 * (r + k * t)
    leg = H - r - t
    return dict(arc=arc, leg=leg, ext=arc + leg - SETBACK, stand=r - SETBACK)


def rrect(x0, y0, x1, y1, r):
    b = math.tan(math.radians(22.5))
    return [(x0 + r, y0, 0), (x1 - r, y0, b), (x1, y0 + r, 0), (x1, y1 - r, b), (x1 - r, y1, 0), (x0 + r, y1, b), (x0, y1 - r, 0), (x0, y0 + r, b)]


def profile(path, H, t, r, g):
    """the side view, to scale: stack, former, bent plate"""
    s = 24
    im = Image.new("RGB", (int(46 * s), int(28 * s)), "white")
    d = ImageDraw.Draw(im)
    try:
        font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 17)
    except OSError:
        font = ImageFont.load_default()
    # x: mm behind the board's front edge (positive to the right); z: mm above the underside of the bottom plate
    P = lambda x, z: ((x + 14) * s, (H + 5 - z) * s)
    box = lambda x0, z0, x1, z1, c: d.rectangle([P(x0, z1), P(x1, z0)], fill=c, outline="#222")
    bot_t = t
    box(0, 0, 30, bot_t, "#3a3a3a")                                        # bottom plate
    box(0, H - t - 6.0 - 1.51, 30, H - t - 6.0, "#1f6b3a")                 # board
    box(4 - 2.75, bot_t, 4 + 2.75, H - t - 6.0 - 1.51, "#888")             # standoffs
    box(4 - 2.75, H - t - 6.0, 4 + 2.75, H - t, "#888")
    box(4 - 2.9, H, 4 + 2.9, H + 1.8, "#555")                              # screw head
    d.ellipse([P(9.75 - 1.6, H - t - 6.0 + 1.6 + 0.2)[0], P(0, H - t - 6.0 + 1.8)[1], P(9.75 + 1.6, 0)[0], P(0, H - t - 6.0)[1]], fill="#ffb060")   # a light
    # the bent plate: flat from the right to the tangent at x = SETBACK, a quarter round about (SETBACK, H - t - r), the apron
    cx, cz = SETBACK, H - t - r
    outer = [(30, H), (cx, H)] + [(cx - (r + t) * math.sin(a), cz + (r + t) * math.cos(a)) for a in [math.pi / 2 * i / 40 for i in range(41)]] + [(cx - r - t, 0)]
    inner = [(cx - r, 0)] + [(cx - r * math.sin(a), cz + r * math.cos(a)) for a in [math.pi / 2 * (40 - i) / 40 for i in range(41)]] + [(cx, H - t), (30, H - t)]
    d.polygon([P(x, z) for x, z in outer + inner], fill="#101010", outline="#000")
    d.line([P(-13, 0), P(31, 0)], fill="#b00", width=1)
    d.line([P(SETBACK, H + 3.5), P(SETBACK, H - t - r - 1)], fill="#06c", width=1)
    d.line([P(0, H + 2.5), P(0, -0.5)], fill="#999", width=1)
    for x, z, txt, c in ((SETBACK + 0.4, H + 3.9, "bend starts %.1f behind the board's front edge" % SETBACK, "#06c"),
                         (-13.5, H + 2.4, "inside radius %.1f" % r, "#000"), (-13.5, H + 1.2, "apron stands %.1f in front" % g["stand"], "#000"),
                         (-13.5, -0.3, "level with the bottom plate's underside", "#b00"), (10, H - 1.0, "top plate, %.2f longer at the front" % g["ext"], "#fff"),
                         (10, 2.2, "bottom plate", "#fff")):
        d.text(P(x, z), txt, fill=c, font=font)
    im.save(path)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--height", type=float, default=16.5, help="top face of the top plate above the underside of the bottom plate, measured on the clock")
    ap.add_argument("--thick", type=float, default=3.0, help="sheet thickness, measured")
    ap.add_argument("--radius", type=float, default=6.0, help="inside radius of the bend: the radius of the former's edge")
    ap.add_argument("--k", type=float, default=0.5)
    ap.add_argument("--tube", type=float, default=10.40)
    ap.add_argument("--screw", type=float, default=3.0)
    ap.add_argument("--strips", type=int, default=2)
    a = ap.parse_args()
    g = geometry(a.height, a.thick, a.radius, a.k)
    E = g["ext"]
    doc = ezdxf.new("R2010", setup=True)
    doc.units = ezdxf.units.MM
    doc.layers.add("CUT", color=1)
    msp = doc.modelspace()
    at = {"layer": "CUT", "color": 1}
    # the plate: its old front edge is the line y = E; everything in front of it (y < E) is the extension
    for x, y, dia in [(x, y, a.screw) for x, y in HOLES] + [(x, y, a.tube) for x, y in TUBES] + [(x, y, PIN_D) for x, y in PINS]:
        msp.add_circle((x, y + E), dia / 2, dxfattribs=at)
    msp.add_lwpolyline(rrect(0, 0, W, D + E, R), format="xyb", close=True, dxfattribs=at)
    svg = ['<circle cx="%.3f" cy="%.3f" r="%.3f"/>' % (x, D + E - (y + E), dia / 2) for x, y, dia in
           [(x, y, a.screw) for x, y in HOLES] + [(x, y, a.tube) for x, y in TUBES] + [(x, y, PIN_D) for x, y in PINS]]
    svg.append('<rect x="0" y="0" width="%.3f" height="%.3f" rx="%g"/>' % (W, D + E, R))
    strip_len = STRIP_BACK + SETBACK + E
    for i in range(a.strips):
        x0 = W + STRIP_GAP + i * (STRIP_W + STRIP_GAP)
        msp.add_lwpolyline(rrect(x0, 0, x0 + STRIP_W, strip_len, 1.0), format="xyb", close=True, dxfattribs=at)
        svg.append('<rect x="%.3f" y="%.3f" width="%.3f" height="%.3f" rx="1"/>' % (x0, D + E - strip_len, STRIP_W, strip_len))
    doc.saveas(os.path.join(HERE, "bent_front_test.dxf"))
    full_w = W + a.strips * (STRIP_W + STRIP_GAP)
    open(os.path.join(HERE, "bent_front_test.svg"), "w").write(
        '<svg xmlns="http://www.w3.org/2000/svg" width="%.3fmm" height="%.3fmm" viewBox="0 0 %.3f %.3f"><g id="CUT" fill="none" stroke="#ff0000" stroke-width="0.1">%s</g></svg>'
        % (full_w, D + E, full_w, D + E, "".join(svg)))
    profile(os.path.join(HERE, "bent_front_profile.png"), a.height, a.thick, a.radius, g)
    print("height %.2f  thickness %.2f  inside radius %.2f  k %.2f" % (a.height, a.thick, a.radius, a.k))
    print("bend %.2f + apron %.2f - setback %.2f = extension %.2f  ->  plate %.0f x %.2f" % (g["arc"], g["leg"], SETBACK, E, W, D + E))
    print("on the flat plate, from the rear edge: bend starts at %.2f, the former's front face is under %.2f, the plate overhangs it by %.2f"
          % (D - SETBACK, D - SETBACK + a.radius, E + SETBACK - a.radius))
    print("bent: apron's outer face %.2f in front of the board edge, inner face %.2f; rear edge to outer face %.2f; outer height %.2f"
          % (g["stand"] + a.thick, g["stand"], D + g["stand"] + a.thick, a.height))
    print("strips: %d x %.0f x %.2f; clamp with %.2f overhanging the former's front face" % (a.strips, STRIP_W, strip_len, E + SETBACK - a.radius))
    print("check after bending (any piece): rear edge to outer face + outer height = flat length + %.2f (plate: %.2f, strips: %.2f)"
          % (2 * (a.radius + a.thick) - g["arc"], D + E + 2 * (a.radius + a.thick) - g["arc"], strip_len + 2 * (a.radius + a.thick) - g["arc"]))
