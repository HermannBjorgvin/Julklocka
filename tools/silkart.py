"""Bottom-silk artwork as mirrored SVG outlines (so it reads correctly from below). Konnect's add_board_text cannot
mirror bottom text, so the text is converted to glyph outlines here. Konnect's import_svg_logo keeps only the first outline of an SVG and drops holes, so every outer contour becomes its
own SVG with its holes joined to it by a zero-width slit. usage: silkart.py fern.svg outdir board.kicad_pcb"""
import re, sys
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
from matplotlib.path import Path
FONT = FontProperties(fname="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf")
CAP = TextPath((0, 0), "H", size=1, prop=FONT).get_extents().height  # cap height per unit font size


def text_ops(s, cap, x0, y_top):
    """glyph outlines of s with cap height `cap`, left edge x0, cap top at y_top (SVG y down). returns ops, width"""
    tp = TextPath((0, 0), s, size=cap / CAP, prop=FONT)
    ext = tp.get_extents()
    ops = []
    for verts, code in tp.iter_segments(curves=True, simplify=False):
        pts = [(x0 + verts[i] - ext.x0, y_top + cap - verts[i + 1]) for i in range(0, len(verts), 2)]
        ops.append(({Path.MOVETO: "M", Path.LINETO: "L", Path.CURVE3: "Q", Path.CURVE4: "C", Path.CLOSEPOLY: "Z"}[code], pts))
    return ops, ext.width


def flat(ops, n=8):
    """curves -> line segments (Konnect's importer takes plain M/L/Z, unitless size, like the original fern)"""
    out, cur = [], (0, 0)
    for c, pts in ops:
        if c in "MZ" or c == "L":
            out.append((c, pts)); cur = pts[-1] if pts else cur
            continue
        p = [cur] + pts
        for k in range(1, n + 1):
            t = k / n
            if c == "Q": q = [(1 - t) ** 2 * p[0][i] + 2 * (1 - t) * t * p[1][i] + t * t * p[2][i] for i in (0, 1)]
            else: q = [(1 - t) ** 3 * p[0][i] + 3 * (1 - t) ** 2 * t * p[1][i] + 3 * (1 - t) * t * t * p[2][i] + t ** 3 * p[3][i] for i in (0, 1)]
            out.append(("L", [tuple(q)]))
        cur = pts[-1]
    return out


def svg(fname, items, width, height):
    """items: list of op lists; mirrored about the vertical centre line"""
    d = []
    for ops in items:
        for c, pts in flat(ops):
            d.append(c + (" ".join(f"{width - x:.4f} {y:.4f}" for x, y in pts) if c != "Z" else ""))
    open(fname, "w").write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{width:.4f}" height="{height:.4f}" '
                           f'viewBox="0 0 {width:.4f} {height:.4f}"><path fill="#000" d="{"".join(d)}"/></svg>\n')
    print(fname, f"{width:.3f} x {height:.3f} mm")




def contours(items, width):
    """flattened, mirrored closed polylines"""
    cs, cur = [], None
    for ops in items:
        for c, pts in flat(ops):
            if c == "M": cur = [(width - pts[0][0], pts[0][1])]; cs.append(cur)
            elif c == "L": cur.extend((width - x, y) for x, y in pts)
    return [[p for k, p in enumerate(c) if k == 0 or p != c[k - 1]] for c in cs]


def area(c): return sum(c[k][0] * c[k - 1][1] - c[k - 1][0] * c[k][1] for k in range(len(c))) / 2


def inside(p, c):
    x, y, n = p[0], p[1], False
    for k in range(len(c)):
        (x1, y1), (x2, y2) = c[k - 1], c[k]
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1): n = not n
    return n


def cross(a, b, c, d):
    o = lambda p, q, r: (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
    return o(a, b, c) * o(a, b, d) < 0 and o(c, d, a) * o(c, d, b) < 0


def fracture(outer, holes):
    if area(outer) < 0: outer = outer[::-1]
    poly = outer
    for h in sorted(holes, key=lambda h: -max(p[0] for p in h)):
        if area(h) > 0: h = h[::-1]
        edges = [(poly[k - 1], poly[k]) for k in range(len(poly))] + [(q[k - 1], q[k]) for q in holes for k in range(len(q))]
        pairs = sorted(((math.dist(a, b), i, j) for i, a in enumerate(poly) for j, b in enumerate(h)))
        for _, i, j in pairs:
            a, b = poly[i], h[j]
            if not any(cross(a, b, e0, e1) for e0, e1 in edges): break
        poly = poly[:i + 1] + h[j:] + h[:j + 1] + poly[i:]
    return poly


def pieces(items, width):
    cs = contours(items, width)
    depth = [sum(inside(c[0], o) for o in cs if o is not c) for c in cs]
    out = []
    for k, c in enumerate(cs):
        if depth[k] % 2: continue
        holes = [h for m, h in enumerate(cs) if depth[m] == depth[k] + 1 and inside(h[0], c)]
        out.append(fracture(c, holes))
    return out


def emit(name, items, width, bx, by):
    """one SVG per piece, placed with its block's top-left at (bx, by) on the board"""
    calls = []
    for n, c in enumerate(pieces(items, width)):
        x0, y0 = min(p[0] for p in c), min(p[1] for p in c)
        w, h = max(p[0] for p in c) - x0, max(p[1] for p in c) - y0
        f = f"{OUT}/{name}-{n:02d}.svg"
        d = "M" + "L".join(f"{x - x0:.4f} {y - y0:.4f}" for x, y in c) + "Z"
        open(f, "w").write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w:.4f}" height="{h:.4f}" viewBox="0 0 {w:.4f} {h:.4f}">'
                           f'<path fill="#000" d="{d}"/></svg>\n')
        calls.append(["import_svg_logo", {"board": BOARD, "svg": f, "width_mm": round(w, 4), "x": round(bx + x0, 4), "y": round(by + y0, 4), "layer": "B.SilkS"}])
    print(name, len(calls), "pieces")
    return calls


import math, json
fern = open(sys.argv[1]).read()
fw, fh = (float(v) for v in re.search(r'viewBox="0 0 ([\d.]+) ([\d.]+)"', fern).groups())
fd = re.search(r' d="([^"]+)"', fern).group(1)
OUT, BOARD = sys.argv[2], sys.argv[3]
calls = [["load_toolset", {"name": ["pcb_board", "project"]}]]

# gift block (fern, "Christmas 2026", "From: Hermann"), top-left on the board at GIFT
GIFT = (90.0, 55.0)
CAPG, GAP, LEAD = 1.5, 1.7, 2.4
_, w1 = text_ops("Christmas 2026", CAPG, 0, 0)
_, w2 = text_ops("From: Hermann", CAPG, 0, 0)
W = max(fw, w1, w2)
fx = [float(v) for v in re.findall(r"-?[\d.]+", fd)][0::2]
dx = (W - (min(fx) + max(fx))) / 2  # centre on the drawn extents, not the viewBox
fern_ops = []
for cmd, nums in re.findall(r"([MLZ])([^MLZ]*)", fd):
    v = [float(n) for n in nums.replace(",", " ").split()]
    fern_ops.append((cmd, [(dx + v[i], v[i + 1]) for i in range(0, len(v), 2)]))
y1 = fh + GAP
l1, _ = text_ops("Christmas 2026", CAPG, (W - w1) / 2, y1)
l2, _ = text_ops("From: Hermann", CAPG, (W - w2) / 2, y1 + LEAD + CAPG)
svg(f"{OUT}/gift-bottom.svg", [fern_ops, l1, l2], W, y1 + LEAD + 2 * CAPG + 0.45)
calls += emit("gift", [fern_ops, l1, l2], W, *GIFT)

# info block, top-left at INFO
INFO = (126.25, 71.75)
_, wa = text_ops("Designed for IV-3A VFD tubes", 1.2, 0, 0)
_, wb = text_ops("Power: USB-C 5V 1A", 1.0, 0, 0)
W = max(wa, wb)
a, _ = text_ops("Designed for IV-3A VFD tubes", 1.2, (W - wa) / 2, 0)
b, _ = text_ops("Power: USB-C 5V 1A", 1.0, (W - wb) / 2, 1.2 + 1.0)
svg(f"{OUT}/info-bottom.svg", [a, b], W, 1.2 + 1.0 + 1.0 + 0.3)
calls += emit("info", [a, b], W, *INFO)
calls.append(["save_project", {}])
json.dump(calls, open(f"{OUT}/import-calls.json", "w"), indent=0)
