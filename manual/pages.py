# page layouts for make_manual.py (exec'd there: shares txt, lines, man, elf, gift, snowflake, ok, no, arrow, page, ...)
import math
from views import (drawing, flip_pt, LIFT6, E_LIFT, F_DROP, FS_DROP, PLATE_LIFT, G_LIFT, GUIDE_LIFT, SCREW_LIFT, T3_Z,
                   OFF_G, OFF_GUIDE, OFF_SCREW, X_I, X_B, X_J2, X_FU, X_J1, X_FL, X_C, X_E)
from model import (lead_lines, TUBES, HOLES, STAND_BOT, SCREW_LONG, WASHER, Z_FT, Z_FTT, DIGIT_Z0, T_BOARD, Z_PT, Z_PTT, Z_PB, R_GLASS, Z_GLASS, BT1, USB, BUTTONS, digit_polys,
                   lead_dir, HC_GLASS, GLASS_TOP, BOARD_D, Z_GT, Z_GTT)

pages = []
GREEN, GREEN_D = INK, INK            # the booklet is black and white: lit segments and accents are ink
LW = dict(w_outline=0.42, w_sharp=0.24)


# ---------------------------------------------------------------- overlay helpers ----
def hull(pts):
    pts = sorted(set((round(x, 3), round(y, 3)) for x, y in pts))
    if len(pts) < 3:
        return pts

    def cr(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lo, up = [], []
    for p in pts:
        while len(lo) >= 2 and cr(lo[-2], lo[-1], p) <= 0:
            lo.pop()
        lo.append(p)
    for p in reversed(pts):
        while len(up) >= 2 and cr(up[-2], up[-1], p) <= 0:
            up.pop()
        up.append(p)
    return lo[:-1] + up[:-1]


def path2(pts, fill, stroke="none", sw=0.25, extra=""):
    d = "M" + " L".join(f"{x:.2f},{y:.2f}" for x, y in pts) + " Z"
    return f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round" {extra}/>'


def guide_hull(D, x0, x1, y0=0.0, y1=22.0):
    """page outline of the piece of guide plate in a view, to keep the digit overlay from showing through it."""
    return hull([D.P((x, y, z)) for x in (x0, x1) for y in (y0, y1) for z in (Z_GT, Z_GTT)])


def digits(D, specs, tf=None, clip_y=None, lit_color=GREEN, unlit="#c9c9c9", unlit_w=0.12, hide=None):
    """specs: list of (x, y, zg, rot, char, dp, lit). hide: page polygons the digits disappear behind."""
    o = []
    for x, y, zg, rot, ch, dp, lit in specs:
        on, off = digit_polys(x, y, zg=zg, rot=rot, digit=ch, dp=dp)
        for pl in off:
            o.append(path2([D.P(tf(p) if tf else p) for p in pl], "none", unlit, unlit_w))
        for pl in on:
            o.append(path2([D.P(tf(p) if tf else p) for p in pl], lit_color if lit else "#222", GREEN_D if lit else "#222", 0.1))
    g = "".join(o)
    if hide:
        mid = f"dm{abs(hash((D.x0, D.y0, len(g)))) % 10**9}"
        g = (f'<mask id="{mid}" maskUnits="userSpaceOnUse" x="0" y="0" width="{W}" height="{H}"><rect x="0" y="0" width="{W}" '
             f'height="{H}" fill="white"/>' + "".join(path2(h, "black") for h in hide) + f'</mask><g mask="url(#{mid})">{g}</g>')
    if clip_y is not None:
        cid = f"dc{abs(hash((D.x0, D.y0, clip_y))) % 10**9}"
        return f'<clipPath id="{cid}"><rect x="0" y="0" width="{W}" height="{clip_y:.2f}"/></clipPath><g clip-path="url(#{cid})">{g}</g>'
    return g


def rot_y(p, pivot, deg):
    a = math.radians(deg)
    x, z = p[0] - pivot[0], p[2] - pivot[2]
    return (pivot[0] + x * math.cos(a) + z * math.sin(a), p[1], pivot[2] - x * math.sin(a) + z * math.cos(a))


def loops_path(D, loops, fill, stroke="none", sw=0.15):
    d = " ".join("M" + " L".join(f"{x:.2f},{y:.2f}" for x, y in (D.P(p) for p in lp)) + " Z" for lp in loops)
    return f'<path d="{d}" fill="{fill}" fill-rule="evenodd" stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round"/>'


def fills(D, key, color, stroke=None, strips=False):
    o = []
    for loops in D.extra.get(key, []):
        if strips:
            xs = [p[0] for p in loops[0]]; ys = [p[1] for p in loops[0]]; zs = [p[2] for p in loops[0]]
            ext = sorted([max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)])
            if ext[1] > 3.0:          # a big face inside the box: not a visible ribbon strip
                continue
        o.append(loops_path(D, loops, color, stroke or color, 0.15))
    return "".join(o)


def tube_cover(D, x, y, zg, tf=None):
    pts = []
    for i in range(36):
        t = 2 * math.pi * i / 36
        for z in (zg, zg + HC_GLASS):
            pts.append((x + R_GLASS * math.cos(t), y + R_GLASS * math.sin(t), z))
        for j in range(1, 6):
            a = math.pi / 2 * j / 6
            pts.append((x + R_GLASS * math.cos(a) * math.cos(t), y + R_GLASS * math.cos(a) * math.sin(t), zg + HC_GLASS + R_GLASS * math.sin(a)))
    pts.append((x, y, zg + GLASS_TOP))
    return path2(hull([D.P(tf(p) if tf else p) for p in pts]), "white", "none")


def leads(D, x, y, zg, mode="free", lead_len=36.0, short_red=True, sw=0.2, tf=None, stair=0.0):
    o = []
    for pts, is_short in lead_lines(x, y, zg, mode, lead_len, stair=stair):
        pp = [D.P(tf(p) if tf else p) for p in pts]
        d = "M" + " L".join(f"{u:.2f},{v:.2f}" for u, v in pp)
        col, w = (RED, sw * 2.6) if (is_short and short_red) else (INK, sw)
        o.append(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w:.2f}" stroke-linecap="round" stroke-linejoin="round"/>')
    return "".join(o)


def bow(x, y, s=1.0, color=HAT):
    return (f'<g transform="translate({x:.2f},{y:.2f}) scale({s})">'
            f'<path d="M0,0 C-3,-4 -7,-3.4 -6.6,-0.6 C-6.3,1.6 -2.6,1.4 0,0 Z" fill="{color}" stroke="{INK}" stroke-width="0.3"/>'
            f'<path d="M0,0 C3,-4 7,-3.4 6.6,-0.6 C6.3,1.6 2.6,1.4 0,0 Z" fill="{color}" stroke="{INK}" stroke-width="0.3"/>'
            f'<path d="M0,0 l-2.4,4.4 M0,0 l2.2,4.6" stroke="{color}" stroke-width="0.9" stroke-linecap="round"/>'
            f'<circle cx="0" cy="0" r="1.1" fill="{color}" stroke="{INK}" stroke-width="0.3"/></g>')


def star(x, y, r=3.2, fill="#d0d0d0"):
    pts = [(x + (r if i % 2 == 0 else r * 0.42) * math.sin(math.pi * i / 5), y - (r if i % 2 == 0 else r * 0.42) * math.cos(math.pi * i / 5)) for i in range(10)]
    return path2(pts, fill, INK, 0.3)


def leader(a, b, text, size=3.0, anchor="start"):
    return (f'<line x1="{a[0]:.2f}" y1="{a[1]:.2f}" x2="{b[0]:.2f}" y2="{b[1]:.2f}" stroke="{INK}" stroke-width="0.3"/>'
            f'<circle cx="{a[0]:.2f}" cy="{a[1]:.2f}" r="0.6" fill="{INK}"/>' + txt(b[0] + (1 if anchor == "start" else -1), b[1] + 1, text, size, anchor, 700))


def clipcircle(cx, cy, r, inner, border=0.6):
    cid = f"cc{abs(hash((cx, cy, r, len(inner)))) % 10**9}"
    return (f'<clipPath id="{cid}"><circle cx="{cx}" cy="{cy}" r="{r}"/></clipPath><circle cx="{cx}" cy="{cy}" r="{r}" fill="white"/>'
            f'<g clip-path="url(#{cid})">{inner}</g><circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="{INK}" stroke-width="{border}"/>')


def cliprect(x, y, w, h, inner, border=0.0):
    cid = f"cr{abs(hash((x, y, w, h, len(inner)))) % 10**9}"
    b = f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="none" stroke="{INK}" stroke-width="{border}" rx="2"/>' if border else ""
    return f'<clipPath id="{cid}"><rect x="{x}" y="{y}" width="{w}" height="{h}"/></clipPath><g clip-path="url(#{cid})">{inner}</g>{b}'


def cutters(x, y, ang=-35, s=1.0):
    """flush cutters, jaw tip at (x, y)."""
    return (f'<g transform="translate({x:.2f},{y:.2f}) rotate({ang}) scale({s})">'
            f'<path d="M0,0 L6,-1.6 L7,-0.4 Z" fill="{LIGHT}" stroke="{INK}" stroke-width="0.35"/>'
            f'<path d="M0,0 L6,1.6 L7,0.4 Z" fill="{LIGHT}" stroke="{INK}" stroke-width="0.35"/>'
            f'<circle cx="7.4" cy="0" r="1.0" fill="white" stroke="{INK}" stroke-width="0.3"/>'
            f'<path d="M8,-0.8 C13,-2.6 20,-4.4 30,-4.2 L30.4,-2.2 C21,-2.0 14,-0.6 8.4,0.6 Z" fill="{HAT}" stroke="{INK}" stroke-width="0.35"/>'
            f'<path d="M8,0.8 C13,2.6 20,4.4 30,4.2 L30.4,2.2 C21,2.0 14,0.6 8.4,-0.6 Z" fill="{HAT}" stroke="{INK}" stroke-width="0.35"/></g>')


def iron(x, y, ang=-30, s=1.0):
    """soldering iron, tip at (x, y)."""
    return (f'<g transform="translate({x:.2f},{y:.2f}) rotate({ang}) scale({s})">'
            f'<path d="M0,0 L7,-0.7 L7,0.7 Z" fill="#999" stroke="{INK}" stroke-width="0.3"/>'
            f'<rect x="7" y="-1.4" width="12" height="2.8" fill="{LIGHT}" stroke="{INK}" stroke-width="0.35"/>'
            f'<rect x="19" y="-2.6" width="6" height="5.2" rx="0.6" fill="white" stroke="{INK}" stroke-width="0.35"/>'
            f'<rect x="25" y="-3.4" width="26" height="6.8" rx="3" fill="#2a2a2a" stroke="{INK}" stroke-width="0.35"/>'
            f'<path d="M51,0 q8,0 14,6" fill="none" stroke="{INK}" stroke-width="0.8"/></g>')


def cell(x, y, w, h, lab, n, name, ns=2.6):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="2" fill="none" stroke="#aaa" stroke-width="0.3"/>'
            + txt(x + 3, y + 7, lab, 5, weight=700) + txt(x + 10, y + 7, f"{n}x", 4.4, weight=700)
            + txt(x + w / 2, y + h - 3, name, ns, "middle", fill="#555"))


def seg(a, b, color=INK, sw=0.3, extra=""):
    return f'<line x1="{a[0]:.2f}" y1="{a[1]:.2f}" x2="{b[0]:.2f}" y2="{b[1]:.2f}" stroke="{color}" stroke-width="{sw}" stroke-linecap="round" {extra}/>'


# ================================================================ 1 cover =====================================
D = drawing("cover", box=(6, 64, 136, 92))
tip = D.P((TUBES[7][0], TUBES[7][1], Z_GLASS + GLASS_TOP + 0.3))
body = [txt(12, 34, "JULKLOCKA", 15, weight=700), txt(12, 43, "VFD clock with 8 IV-3A tubes", 4.2),
        snowflake(128, 30, 7, 0.5), snowflake(112, 46, 3.2, 0.35, "#aaa"),
        D.svg(**LW),
        digits(D, [(x, y, Z_GLASS, 0, "24122026"[i], i in (1, 3), True) for i, (x, y) in enumerate(TUBES)]),
        star(tip[0], tip[1] - 2.2, 3.4),
        man(126, 199, 0.95, hat=True, mood="happy", arm="up"),
        txt(12, 191, "Christmas 2026", 4.4, weight=700), txt(12, 197.5, "From Hermann", 4.4, weight=700),
        txt(12, 204, "002.512.24", 3.0, fill="#888")]
pages.append(page(0, "".join(body), footer=False))

# ================================================================ 2 parts ======================================
body = [txt(10, 22, "Kit contents", 7, weight=700), elf(134, 26, 0.42)]


def pcell(x, y, w, h, lab, n, name, view, pad=(4, 9, 4, 7), extra=None, ns=2.6):
    o = [cell(x, y, w, h, lab, n, name, ns)]
    Dc = drawing(view, box=(x + pad[0], y + pad[1], w - pad[0] - pad[2], h - pad[1] - pad[3]))
    if extra:
        o.append(extra(Dc, "under"))
    o.append(Dc.svg(w_outline=0.36, w_sharp=0.2))
    if extra:
        o.append(extra(Dc, "over"))
    return "".join(o)


def red_lead(Dc, when):
    if when != "over":
        return ""
    return leads(Dc, 0, 0, 0, "free", 30, sw=0.16)


body.append(pcell(10, 30, 62, 44, "A", 1, "circuit board with battery fitted", "pA"))
body.append(pcell(76, 30, 62, 44, "B", 1, "top plate with 2 small holes", "pB"))
body.append(pcell(10, 78, 62, 44, "C", 1, "bottom plate (tube guide)", "pC"))
body.append(cell(76, 78, 62, 44, "D", 8, "IV-3A tube"))
Dt = drawing("pD", scale=0.78, anchor=(0, 0, 0), at=(0, 0))
body.append(f'<g transform="translate(107,101) rotate(-90) translate(0,2)">' + Dt.svg(w_outline=0.36, w_sharp=0.2)
            + leads(Dt, 0, 0, 0, "free", 30, sw=0.13) + '</g>')
for i, (lab, n, name, view, pad, ex) in enumerate((
        ("E", 4, "6 mm standoff", "pE", (3, 15, 3, 11), None), ("F", 8, "nut", "pF", (3, 18, 3, 14), None),
        ("G", 4, "15 mm standoff", "pJ", (5, 10, 5, 7), None), ("H", 8, "6 mm screw", "pG", (4, 18, 4, 14), None),
        ("I", 4, "20 mm screw", "pK", (4, 11, 4, 7), None), ("J", 8, "washer", "pW", (3, 20, 3, 16), None))):
    body.append(pcell(10 + i * 21.6, 126, 20, 52, lab, n, name, view, pad=pad, extra=ex, ns=2.3))
body.append(lines(10, 187, ["Use G and H only for the soldering jig.", "USB-C charger (5 V, 1 A) not included."], 3.0))
pages.append(page(2, "".join(body)))

# ================================================================ 3 tools and soldering ======================
body = [txt(10, 22, "Tools and solder", 7, weight=700)]
tools = [("iron", "Soldering iron with a 1 mm tip. Set to 330 °C."),
         ("solder", "1 m of 0.6 mm leaded rosin-core solder (supplied)"), ("cut", "Flush cutters")]
y = 38
for kind, lab in tools:
    if kind == "iron":
        g = iron(0, 6, -28, 0.42)
    elif kind == "solder":
        g = (f'<circle cx="7" cy="2" r="6.2" fill="white" stroke="{INK}" stroke-width="0.5"/><circle cx="7" cy="2" r="2.2" fill="{LIGHT}" stroke="{INK}" stroke-width="0.4"/>'
             f'<path d="M13.2,2 q6,0 8,6" fill="none" stroke="#999" stroke-width="0.9"/>')
    elif kind == "cut":
        g = cutters(0, 4, -30, 0.75)
    elif kind == "ruler":
        g = f'<rect x="-1" y="0" width="25" height="5" fill="white" stroke="{INK}" stroke-width="0.5"/>' + "".join(
            f'<line x1="{i*2:.1f}" y1="0" x2="{i*2:.1f}" y2="{2.2 if i%5==0 else 1.2}" stroke="{INK}" stroke-width="0.3"/>' for i in range(12))
    elif kind == "gift":
        g = gift(-1, 9, 9, 8, 5) + gift(12, 9, 9, 8, 5, ribbon="#777")
    body.append(f'<g transform="translate(16,{y})">{g}</g>' + txt(50, y + 4, lab, 3.6))
    y += 15
# how one joint is made: three small pictures of a pad, its lead and the iron
def joint(x, y, stage, s=1.18):
    """pad with a lead through it, seen from the side: 1 the iron alone, 2 iron and solder, 3 the finished cone."""
    g = [f'<line x1="1" y1="20" x2="35" y2="20" stroke="{INK}" stroke-width="0.4"/>',
         f'<ellipse cx="18" cy="20" rx="6.5" ry="1.5" fill="{LIGHT}" stroke="{INK}" stroke-width="0.35"/>']
    if stage >= 2:   # the solder: a small pool with the wire in it, then the cone
        g.append(f'<path d="M12,20 Q16.6,19.4 17.4,{15.5 if stage == 2 else 10.5} L18.6,{15.5 if stage == 2 else 10.5} Q19.4,19.4 24,20 Z" fill="#b9b9b9" stroke="{INK}" stroke-width="0.3"/>')
    g.append(f'<line x1="18" y1="20" x2="18" y2="2" stroke="{INK}" stroke-width="0.8"/>')
    if stage == 2:
        g.append(f'<path d="M1,7 L16.2,18.4" fill="none" stroke="#999" stroke-width="1.0" stroke-linecap="round"/>')
    if stage < 3:
        g.append(iron(19.6, 19.0, -32, 0.3))
    else:
        g.append(iron(25.5, 12.5, -32, 0.3) + arrow([(22.5, 17.5), (25.2, 14.3)], 0.35))
    return f'<g transform="translate({x},{y}) scale({s})">' + "".join(g) + "</g>"
body.append(txt(12, 92, "Soldering a lead", 4.4, weight=700))
for k, (rows, bold) in enumerate(((["Heat the lead and", "pad together for", "a count of 3."], "1"),
                                  (["Feed solder into the", "joint until it flows", "around the lead."], "2"),
                                  (["Withdraw the solder", "wire, then the iron."], "3"))):
    x = 12 + k * 44
    body.append(joint(x, 95, k + 1) + txt(x, 127, bold, 4.2, weight=700) + lines(x + 5, 127, rows, 2.9))
body.append(ok(15, 148, 2.6) + lines(20, 147.2, ["Small, shiny cone of solder"], 3.0)
            + no(80, 148, 2.6) + lines(85, 147.2, ["Reheat a dull, lumpy joint."], 3.0))
yb = 186
body += [man(20, yb, 0.62, hat=False, mood="sad"), txt(26, yb - 19, "?", 6, weight=700),
         arrow([(30, yb - 8), (40, yb - 8)], 0.5),
         f'<rect x="43" y="{yb-15}" width="7" height="12" rx="1.2" fill="white" stroke="{INK}" stroke-width="0.5"/><circle cx="46.5" cy="{yb-5}" r="0.7" fill="{INK}"/>',
         txt(46.5, yb + 4, "Call Hermann", 2.8, "middle", 700), arrow([(53, yb - 8), (63, yb - 8)], 0.5),
         man(72, yb, 0.62, hat=True, mood="happy"),
         man(96, yb, 0.62, hat=True, mood="happy"), txt(106, yb - 9, "+", 6, "middle", 700), elf(116, yb, 0.5),
         txt(96, yb + 6, "1x", 2.8, "middle", 700), txt(116, yb + 6, "1x", 2.8, "middle", 700)]
pages.append(page(3, "".join(body)))

# ================================================================ 4 step 1 ==============================
D = drawing("s3a", scale=2.1, anchor=(0, 0, 0), at=(30, 98))
body = [stepnum(1), D.svg(**LW), leads(D, 0, 0, 0, "free", 26, sw=0.24)]
a = D.P((2.65 * lead_dir(12)[0], 2.65 * lead_dir(12)[1], -5))
body.append(arrow([(a[0] + 16, a[1] + 8), (a[0] + 2.2, a[1] + 0.8)], 0.55) + txt(a[0] + 17, a[1] + 9, "Short lead", 3.6, weight=700))
R = drawing("s3b", scale=3.4, anchor=(TUBES[0][0], TUBES[0][1], 1.6), at=(0, 0))
tx, ty = TUBES[0]
ring = [R.svg(w_outline=0.35, w_sharp=0.25)]
glass = [R.P((tx + R_GLASS * math.cos(t), ty + R_GLASS * math.sin(t), 1.6)) for t in [2 * math.pi * i / 72 for i in range(72)]]
ring.append(path2(glass, "none", "#555", 0.5, 'stroke-dasharray="1.4 0.9"'))
ring.append(seg(R.P((tx - 2.7, ty - 1.3, 1.6)), R.P((tx + 2.7, ty - 1.3, 1.6)), INK, 1.2))
dx, dy = lead_dir(12)
sl = R.P((tx + 2.65 * dx, ty + 2.65 * dy, 1.6))
ring.append(f'<circle cx="{sl[0]:.2f}" cy="{sl[1]:.2f}" r="1.0" fill="{RED}"/>')
sq = R.P((tx + 5 * dx, ty + 5 * dy, 1.6))
ring.append(arrow([(sl[0] + 1.3, sl[1]), (sq[0] - 3.0, sq[1])], 0.45))
fr = R.P((tx, ty - 8.0, 1.6))
ring.append(txt(fr[0], fr[1] + 1, "Front", 3.0, "middle", 700))
body.append(f'<g transform="translate(106,62)">{clipcircle(0, 0, 30, "".join(ring))}</g>')
body.append(txt(106, 28.5, "View from above", 2.8, "middle", fill="#555"))
body.append(lines(80, 100, ["With the digit facing forwards,", "align the short lead with the", "hole marked by a square."], 3.2, weight=700))
for i, (name, mark, mode) in enumerate((("s3c_bad", no, "bent"), ("s3c_ok", ok, "free"))):
    x0 = 66 + i * 38
    Dd = drawing(name, scale=1.45, anchor=(0, 0, 0), at=(x0 + 16, 140))
    body.append(cliprect(x0, 126, 34, 46, Dd.svg(w_outline=0.36, w_sharp=0.22) + leads(Dd, 0, 0, 0, mode, 30, short_red=False, sw=0.2)))
    body.append(mark(x0 + 17, 180, 4))
body.append(lines(12, 192, ["Straighten the leads gently without bending them sharply at the glass."], 3.2))
pages.append(page(4, "".join(body)))

# ================================================================ 5 tip: leads cut to a staircase ==============================
STAIR_FULL, STAIR_STEP, STAIR_SPLAY = 34.0, 2.0, 9.0   # as drawn: lead length, step from lead to lead, spread at the tips
Dt = drawing("tip", scale=2.0, anchor=(0, 0, 0), at=(40, 98))
up = lambda q: (q[0], -q[1], -q[2])                    # the tube is held leads up
body = [txt(10, 22, "Stagger the leads", 7, weight=700), txt(76, 22, "(optional)", 4.4, weight=700), elf(134, 26, 0.42)]
tipd = [Dt.svg(**LW)]
cut_at = {}
for k in sorted(range(1, 13), key=lambda k: -lead_dir(k)[1]):     # the far leads first
    dx, dy = lead_dir(k)
    g = (2.65 * dx, 2.65 * dy, 0.0)
    e = (g[0] + STAIR_SPLAY * dx, g[1] + STAIR_SPLAY * dy, -STAIR_FULL)
    at = lambda f: Dt.P(up(tuple(g[i] + (e[i] - g[i]) * f for i in range(3))))
    if k == 12:
        tipd.append(seg(at(0), at(7.0 / STAIR_FULL), RED, 0.9))
        continue
    f = 1 - STAIR_STEP * (k - 1) / STAIR_FULL
    cut_at[k] = at(f)
    tipd.append(seg(at(f), at(1), "#aaa", 0.25, 'stroke-dasharray="0.9 0.7"') + seg(at(0), at(f), INK, 0.42))
body.append(cliprect(4, 26, 74, 112, "".join(tipd)))        # the glass runs out of the bottom of the picture
body.append(cutters(cut_at[9][0] + 0.4, cut_at[9][1], -12, 0.8))
body.append(lines(80, 46, ["Spread the 11 long leads slightly.", "Start beside the short lead.", "Leave this first long lead uncut."], 3.4))
body.append(lines(80, 66, ["Work around the tube. Cut", "each lead 1–2 mm shorter", "than the one before it."], 3.4, weight=700))
body.append(lines(80, 89, ["Leave at least 15 mm on the last lead."], 3.0))
x0, yb, k = 26, 154, 0.85
body.append(seg((x0 - 6, yb), (x0 + 11 * 9 + 6, yb), INK, 1.0))
body.append(seg((x0, yb), (x0, yb + 7 * k), RED, 0.9) + txt(x0, yb + 7 * k + 4, "Short lead", 2.6, "middle", 700, RED))
for i in range(1, 12):
    x, L = x0 + 9 * i, (STAIR_FULL - STAIR_STEP * (i - 1)) * k
    body.append(seg((x, yb + L), (x, yb + STAIR_FULL * k), "#aaa", 0.25, 'stroke-dasharray="0.9 0.7"') + seg((x, yb), (x, yb + L), INK, 0.55))
body.append(arrow([(x0 + 9, yb - 4), (x0 + 99, yb - 4)], 0.45) + txt(x0 + 54, yb - 6, "Cutting order", 2.8, "middle"))
body.append(txt(x0 + 9, yb + STAIR_FULL * k + 4.5, "Full length", 2.6, "middle") + txt(x0 + 99, yb + STAIR_FULL * k + 4.5, "15 mm min.", 2.6, "middle"))
body.append(lines(12, 197, ["Insert the longest lead first, then the rest in order."], 3.4, weight=700))
pages.append(page(5, "".join(body)))

# ================================================================ 6 steps 2-3 ==============================
D = drawing("s3in", box=(6, 30, 98, 76))
tx, ty = TUBES[0]
body = [stepnum(2), D.svg(w_outline=0.36, w_sharp=0.2), leads(D, tx, ty, T3_Z, "free", 36, short_red=False, sw=0.14, stair=1.6)]
body.append(arrow([D.P((tx - 9, ty, T3_Z + 12)), D.P((tx - 9, ty, T_BOARD + 16))], 0.55))
body.append(lines(108, 40, ["Start at the", "left end."], 3.8, weight=700)
            + lines(108, 54, ["With the digit", "facing forwards,", "fit the leads into", "the ring of holes.", "Put the short lead", "in the square."], 3.2)
            + lines(108, 86, ["Fit all 8 tubes."], 3.6, weight=700))
body.append(stepnum(3, 10, 128))
K = drawing("s4k", scale=2.0, anchor=flip_pt((tx, ty, 0)), at=(0, 0))
body.append(f'<g transform="translate(40,164)">{clipcircle(0, 0, 27, K.svg(w_outline=0.4, w_sharp=0.22))}</g>' + ok(64, 188, 4))
body.append(lines(76, 140, ["Check the underside."], 3.8, weight=700) + lines(76, 146.5, ["Each tube has 12 leads in 12 holes."], 3.6, weight=700)
            + lines(76, 157, ["Remove and refit the tube if any hole", "is empty or contains 2 leads."], 3.2)
            + lines(76, 171, ["The short lead should protrude 3–4 mm", "below the board at the square.", "Check for folded leads between the", "tube and the board."], 3.2))
pages.append(page(6, "".join(body)))

# ================================================================ 7 step 4 =====================================
D = drawing("s4hw", box=(26, 30, 116, 136))
body = [stepnum(4), D.svg(w_outline=0.38, w_sharp=0.2)]
body.append(digits(D, [(x, y, Z_GLASS, 0, "8", True, False) for x, y in TUBES], unlit="#aaa"))
for x, y in HOLES:
    body.append(arrow([D.P((x, y, T_BOARD + E_LIFT - 0.8)), D.P((x, y, T_BOARD + 0.6))], 0.5))                       # E down
    body.append(arrow([D.P((x, y, -F_DROP + 0.6)), D.P((x, y, -0.7))], 0.5))                                         # F up
    body.append(arrow([D.P((x, y, -STAND_BOT - FS_DROP + 6.6)), D.P((x, y, -F_DROP - STAND_BOT - 0.6))], 0.5))       # H up
pe = D.P((HOLES[0][0], HOLES[0][1], T_BOARD + E_LIFT + 3.0))
body.append(txt(pe[0] - 4.5, pe[1] + 1.8, "E", 5, "end", 700) + txt(pe[0] - 9.5, pe[1] + 1.8, "4x", 4.4, "end", 700))
for lab, z in (("F", -F_DROP - STAND_BOT / 2), ("H", -STAND_BOT - FS_DROP + 1.5)):
    q = D.P((HOLES[2][0], HOLES[2][1], z))
    body.append(txt(q[0] - 5, q[1] + 1.8, lab, 5, "end", 700) + txt(q[0] - 10, q[1] + 1.8, "4x", 4.4, "end", 700))
body.append(lines(12, 182, ["At each corner, place standoff E on the board and nut F underneath.", "Pass screw H up through F and the board. Screw it into E finger-tight."], 3.3, weight=700))
pages.append(page(7, "".join(body)))

# ================================================================ 8 step 5 =====================================
D = drawing("s2", box=(27, 28, 115, 144))
body = [stepnum(5), D.svg(w_outline=0.38, w_sharp=0.2)]
body.append(digits(D, [(x, y, Z_GLASS, 0, "8", True, False) for x, y in TUBES], unlit="#aaa"))
for x, y in HOLES:
    body.append(arrow([D.P((x, y, Z_GTT + SCREW_LIFT - 6.6)), D.P((x, y, Z_GTT + GUIDE_LIFT + 0.6))], 0.5))   # H -> C
    body.append(arrow([D.P((x, y, Z_GT + GUIDE_LIFT - 0.6)), D.P((x, y, Z_GT + G_LIFT + 0.6))], 0.5))        # C -> G
    body.append(arrow([D.P((x, y, Z_PTT + G_LIFT - 6.6)), D.P((x, y, Z_PTT + PLATE_LIFT + 0.6))], 0.5))      # G -> B
    body.append(arrow([D.P((x, y, Z_PT + PLATE_LIFT - 0.6)), D.P((x, y, Z_PT + 0.6))], 0.5))                 # B -> E
for lab, n, z in (("H", "4x", Z_GTT + SCREW_LIFT), ("C", "", Z_GT + GUIDE_LIFT + 1.5), ("G", "4x", Z_PTT + G_LIFT + 7.5),
                  ("B", "", Z_PT + PLATE_LIFT + 1.5)):
    q = D.P((0, 46, z))   # left of the rear-left corner, the leftmost point of the drawing
    body.append(txt(q[0] - 3, q[1] + 1.8, lab, 5, "end", 700) + (txt(q[0] - 8, q[1] + 1.8, n, 4.4, "end", 700) if n else ""))
body.append(lines(12, 182, ["Slide plate B (2 small holes) over the tubes onto E.", "Fit the 4 long standoffs G through B into E."], 3.3, weight=700))
body.append(lines(12, 193, ["Fix C to G with 4 screws H. Plate C holds the tubes upright", "for soldering. It fits under the board in step 13."], 3.3))
pages.append(page(8, "".join(body)))

# ================================================================ 9 step 6 ==============================
D = drawing("s8a", box=(6, 40, 136, 70))
body = [stepnum(6), D.svg(**LW)]
body.append(digits(D, [(x, y, Z_GLASS, 0, "8", True, False) for x, y in TUBES], unlit="#aaa", hide=[guide_hull(D, 0, 118, 0, 46)]))
zb = Z_GLASS + DIGIT_Z0      # the bottoms of the digits
body.append(seg(D.P((TUBES[0][0] - 5, TUBES[0][1] - 1.3, zb)), D.P((TUBES[7][0] + 5, TUBES[7][1] - 1.3, zb)), RED, 0.3,
                'stroke-dasharray="1 0.8"'))
body.append(lines(56, 20, ["Level the digits."], 3.4, weight=700)
            + lines(56, 25.5, ["Adjust the tubes so the digits sit on the dashed line.", "Turn each tube until the digit faces forwards."], 3.0))
for row, (name, mark, bad) in enumerate((("s8_ok", ok, None), ("s8_high", no, "high"), ("s8_turn", no, "turn"))):
    y0 = 116 + row * 28
    Dr = drawing(name, box=(8, y0, 118, 26))
    specs = []
    for i, (x, y) in enumerate(TUBES):
        zg = Z_GLASS + (2.6 if (bad == "high" and i == 5) else 0)
        rot = 28 if (bad == "turn" and i == 5) else 0
        specs.append((x, y, zg, rot, "8", True, False))
    cy = Dr.P((TUBES[0][0], TUBES[0][1] - 1.3, Z_PTT - 0.4))[1]
    yl = Dr.P((0, TUBES[0][1] - 1.3, Z_GLASS + DIGIT_Z0))[1]
    body.append(Dr.svg(w_outline=0.34, w_sharp=0.2) + digits(Dr, specs, clip_y=cy, unlit_w=0.12, hide=[guide_hull(Dr, 1, 117)])
                + f'<line x1="10" y1="{yl:.2f}" x2="126" y2="{yl:.2f}" stroke="{RED}" stroke-width="0.3" stroke-dasharray="1 0.8"/>'
                + mark(134, y0 + 13, 4))
body.append(txt(12, 204, "The glass tips may be at different heights.", 3.0, weight=700))
pages.append(page(9, "".join(body), footer=False))

# ================================================================ 10 step 7 ====================================
D = drawing("s6", box=(6, 50, 136, 92))
tf6 = lambda p: flip_pt(p, LIFT6)
body = [stepnum(7)]
for x, y in TUBES:
    body.append(tube_cover(D, x, y, Z_GLASS, tf=tf6))
body.append(D.svg(**LW))
body.append(digits(D, [(x, y, Z_GLASS, 0, "8", False, False) for x, y in TUBES], tf=tf6, unlit="#aaa"))
body.append(arrow([(52, 56), (70, 46), (88, 56)], 0.7, curve=True) + txt(70, 42, "Underside of board", 3.6, "middle", 700))
body.append(lines(12, 158, ["Turn the clock over so the leads point up."], 3.6, weight=700))
pages.append(page(10, "".join(body)))

# ================================================================ 11 step 8 ==============================
tx, ty = TUBES[0]
body = [stepnum(8)]
B = drawing("s6b", scale=3.3, anchor=flip_pt((tx, ty, 0)), at=(0, 0))
fx, fy = B.P(flip_pt((tx + 5 * lead_dir(3)[0], ty + 5 * lead_dir(3)[1], -0.6)))
inner = B.svg(w_outline=0.5, w_sharp=0.28) + iron(fx + 0.9, fy - 0.6, -32, 1.3)
body.append(f'<g transform="translate(78,86)">{clipcircle(0, 0, 43, inner)}</g>')
body.append(lines(12, 146, ["1. Solder one long lead on each tube."], 3.6, weight=700)
            + lines(12, 152, ["Turn the clock upright. Check the digit alignment as in step 6."], 3.0)
            + lines(12, 168, ["2. Solder the remaining 10 long leads on each tube."], 3.6, weight=700)
            + lines(12, 174, ["The short lead has no pad. Leave it unsoldered."], 3.0))
pages.append(page(11, "".join(body)))

# ================================================================ 12 step 9 ==============================
from views import TRIMMED7
tx, ty = TUBES[0]
S7 = drawing("s7", scale=4.6, anchor=flip_pt((tx, ty, 0)), at=(74, 112))
body = [stepnum(9)]
inner = S7.svg(w_outline=0.45, w_sharp=0.26)
k = 6
dx, dy = lead_dir(k)
cp = S7.P(flip_pt((tx + 5 * dx, ty + 5 * dy, -2.2)))
inner += seg((cp[0] - 9, cp[1]), (cp[0] + 9, cp[1]), RED, 0.5, 'stroke-dasharray="1.4 0.9"')
inner += cutters(cp[0] + 0.6, cp[1], 180 + 8, 1.15)
body.append(cliprect(8, 30, 132, 104, inner))
body.append(lines(12, 146, ["Cut the long leads about 1 mm above each solder joint."], 3.6, weight=700)
            + lines(12, 152.5, ["Cut the short lead about 1 mm above the board."], 3.2))
body.append(gift(112, 196, 14, 12, 5) + lines(12, 186, ["Collect the offcuts, including any on the board."], 3.2))
pages.append(page(12, "".join(body)))

# ================================================================ 13 steps 10-11 ==============================
body = [stepnum(10)]
body.append(arrow([(20, 58), (38, 46), (56, 58)], 0.7, curve=True) + txt(38, 42, "Tube side", 3.6, "middle", 700))
body.append(lines(66, 46, ["Once all 8 tubes are soldered and", "trimmed, turn the clock upright."], 3.2))
body.append(stepnum(11, 10, 100))
D10 = drawing("s10", box=(24, 86, 118, 100))
body.append(D10.svg(w_outline=0.36, w_sharp=0.2))
body.append(digits(D10, [(x, y, Z_GLASS, 0, "8", True, False) for x, y in TUBES], unlit="#aaa"))
for x, y in HOLES:
    body.append(arrow([D10.P((x, y, Z_GTT + OFF_GUIDE + 0.6)), D10.P((x, y, Z_GTT + OFF_SCREW - 6.6))], 0.45))   # screws up
    body.append(arrow([D10.P((x, y, Z_GT + OFF_G + 0.6)), D10.P((x, y, Z_GT + OFF_GUIDE - 0.6))], 0.45))          # plate C up
    body.append(arrow([D10.P((x, y, Z_PTT + 0.6)), D10.P((x, y, Z_PTT + OFF_G - 6.6))], 0.45))                    # standoffs up
body.append(lines(12, 192, ["Undo the 4 screws H on top. Lift off plate C.", "Remove the 4 long standoffs G."], 3.3, weight=700))
pages.append(page(13, "".join(body)))

# ================================================================ 14 steps 12-13 ==============================
body = [stepnum(12)]
body.append(lines(44, 15, ["Lift off plate B. Undo the 4 screws H under", "the board. Remove standoffs E and nuts F."], 3.3))
body.append(stepnum(13, 10, 48))
D13 = drawing("s13", box=(28, 30, 114, 136))
body.append(D13.svg(w_outline=0.34, w_sharp=0.18))
body.append(digits(D13, [(x, y, Z_GLASS, 0, "8", True, False) for x, y in TUBES], unlit="#aaa"))
for x, y in HOLES:
    for z0, z1 in ((Z_FTT + X_I - SCREW_LONG - 0.6, Z_FTT + X_B + 0.6),               # I down into plate B
                   (Z_FT + X_B - 0.6, Z_FT + X_J2 + 0.6),                              # plate B, the washer under it
                   (Z_FT - WASHER + X_J2 - 0.6, Z_FT - WASHER + X_FU + 0.6),           # ... and the nut
                   (T_BOARD + WASHER + X_FU - 0.6, T_BOARD + WASHER + X_J1 + 0.6),     # down onto the washer on the board
                   (T_BOARD + X_J1 - 0.6, T_BOARD + 0.6),
                   (X_FL + 0.6, -1.0),                                                # the nut up under the board
                   (Z_PB + X_C + 0.6, Z_PB + X_FL - 0.6),                              # plate C up under the nut
                   (Z_PB - 3.0 + X_E + 0.6, Z_PB - 3.0 + X_C - 0.6)):                  # the foot up under plate C
        body.append(arrow([D13.P((x, y, z0)), D13.P((x, y, z1))], 0.45))
for lab, n, z in (("I", "4x", Z_FTT + X_I - 9.0), ("B", "", Z_FT + 1.5 + X_B), ("J", "4x", Z_FT - 0.5 + X_J2), ("F", "4x", Z_FT - 2.5 + X_FU),
                  ("J", "4x", T_BOARD + 0.5 + X_J1), ("A", "", 0.75), ("F", "4x", -1.2 + X_FL), ("C", "", Z_PB - 1.5 + X_C),
                  ("E", "4x", Z_PB - 6.0 + X_E)):
    q = D13.P((0, 46, z))
    body.append(txt(q[0] - 3, q[1] + 1.6, lab, 4.4, "end", 700) + (txt(q[0] - 7.5, q[1] + 1.6, n, 3.8, "end", 700) if n else ""))
yy = 169.5
for n, rows in (("1", ["Push screw I down through each corner of B. Fit washer J from", "below and tighten nut F against the washer."]),
                ("2", ["Centre a washer J over each corner hole in the board."]),
                ("3", ["Lower B over the tubes. Guide the 4 screws through J and the board."]),
                ("4", ["Fit a nut F to each screw under the board. Position C with the", "large holes at the back. Screw on the feet E."])):
    body.append(txt(12, yy, n, 3.3, weight=700) + lines(18, yy, rows, 3.3))
    yy += 4.6 * len(rows) + 0.8
body.append(txt(12, 204, "The 4 long standoffs G and 8 screws H are left over.", 3.0, fill="#555"))
pages.append(page(14, "".join(body)))

# ================================================================ 15 step 14 ==============================
D = drawing("s12a", box=(8, 28, 106, 62))
body = [stepnum(14), D.svg(**LW)]
for j, name in enumerate(["SET", "UP", "DOWN"]):
    x, y = BUTTONS[name]
    a = D.P((118.3, y, T_BOARD + 1.0))
    body.append(leader(a, (120, 44 + j * 7), name, 3.0))
body.append(txt(12, 34, "Right end viewed from behind", 2.8, fill="#555"))
u = D.P((USB[0], BOARD_D + 7.0, T_BOARD + 1.6))
body.append(leader(u, (u[0] - 22, 98), "USB-C (5 V, 1 A)", 3.0, "end"))
body.append(lines(44, 14.5, ["Connect a USB-C phone charger to the clock."], 3.4, weight=700))
body.append(txt(12, 109, "Time and date", 4.4, weight=700))
yy = 116.5
for n, rows in (("1", ["Hold SET for 1 second."]),
                ("2", ["Use UP or DOWN to adjust each of the 7 settings.", "Press SET to move to the next setting."]),
                ("3", ["Select a time zone from the 30 cities. UP moves east and DOWN", "moves west. Summer time is automatic. Choose 24 or 12 hours,", "then set the year, month, day, hour and minute."]),
                ("4", ["While the minutes flash, press SET when the minute changes", "on your phone. Seconds start at 00."])):
    body.append(txt(12, yy, n, 3.3, weight=700) + lines(18, yy, rows, 3.3))
    yy += 4.5 * len(rows) + 0.7
body.append(txt(18, yy + 0.4, "If no button is pressed for 30 seconds, the menu closes without saving.", 2.9, fill="#555"))
body.append(txt(12, 162, "Display pages", 4.4, weight=700))
body.append(lines(12, 169, ["Tap SET to change pages. UP and DOWN work on most pages.",
                            "Time → time and date → seconds until Christmas → SEt tIME",
                            "→ 6 effects → CHr.CArOL → MAtCH.GrL → HEArtH (fire)"], 3.3))
body.append(lines(12, 186.5, ["On the time display, UP adds 1 second and DOWN subtracts 1 second.",
                              "The CR2032 battery keeps time while the clock is unplugged.",
                              "If all 8 tubes blink, set the time again."], 3.0))
pages.append(page(15, "".join(body)))

# ================================================================ 16 playback and firmware ====================
REPO = "github.com/HermannBjorgvin/Julklocka"


def qr(x, y, size, name="qr_github.txt"):
    """QR code from a file of 0/1 rows (segno.make(url, error="m").matrix): qr_github.txt is https://REPO,
    qr_manual.txt is https://MANUAL_URL."""
    rows = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), name)).read().split()
    m = size / (len(rows) + 4)   # 2-module quiet zone
    o = [f'<rect x="{x}" y="{y}" width="{size}" height="{size}" fill="white"/>']
    for j, r in enumerate(rows):
        i = 0
        while i < len(r):
            if r[i] == "1":
                k = i
                while k < len(r) and r[k] == "1":
                    k += 1
                o.append(f'<rect x="{x + (i + 2) * m:.3f}" y="{y + (j + 2) * m:.3f}" width="{(k - i) * m + 0.02:.3f}" '
                         f'height="{m + 0.02:.3f}" fill="{INK}"/>')
                i = k
            else:
                i += 1
    return "".join(o)


body = [txt(10, 22, "Stories", 7, weight=700), elf(134, 26, 0.42)]
body.append(lines(12, 33, ["Tap SET until the title appears. Playback starts automatically.", "Tap UP to skip ahead 10 seconds or DOWN to go back 10 seconds."], 3.3))
yy = 49
for name, title, mins in (("CHr.CArOL", "A Christmas Carol", "18 min"), ("MAtCH.GrL", "The Little Match Girl", "10 min")):
    body.append(txt(12, yy, name, 3.5, weight=700) + txt(38, yy, title, 3.5) + txt(96, yy, mins, 3.1, "end", fill="#555"))
    body.append(f'<line x1="12" y1="{yy + 2.2:.1f}" x2="96" y2="{yy + 2.2:.1f}" stroke="#bbb" stroke-width="0.2"/>')
    yy += 6.4

body.append(txt(10, 95, "Firmware", 7, weight=700))
body.append(qr(10, 100, 27))
body.append(lines(40, 110, ["Firmware, schematic and board layout"], 3.2) + txt(40, 117, REPO, 3.6, weight=700))
body.append(lines(12, 135, ["The firmware does not use the ESP32-C3’s Wi-Fi or Bluetooth."], 3.2))
body.append(lines(12, 145, ["Connect the clock to a computer. If using a coding agent, include", "the link in your instructions."], 3.2))
body.append(f'<rect x="12" y="155.5" width="124" height="13.5" rx="2" fill="#f2f2f2" stroke="{INK}" stroke-width="0.3"/>')
body.append(lines(16, 161, ['“Use the code at github.com/HermannBjorgvin/Julklocka. Add automatic', 'time sync over Wi-Fi and flash the firmware to the clock.”'], 3.0))
body.append(lines(12, 176, ["You can also add a kitchen timer or an outdoor temperature display.", "Another option is to set the light colours from a phone."], 3.2))
body.append(lines(12, 188, ["If the computer does not detect the clock, use a paper clip through the 2 small holes.",
                              "Hold BOOT (left) while you press RESET (right). Release BOOT.",
                              "Flash the firmware and press RESET again."], 2.6))
body.append(man(128, 198, 0.72, hat=True, mood="happy", mug=True))
body.append(txt(12, 204, "God Jul!", 7, weight=700))
pages.append(page(16, "".join(body), footer=False))

# ================================================================ the printed sheet ===========================
# The one page that goes in the box: the clock, and where the booklet is. make_manual.py writes it to sheet.html.
MANUAL_URL = REPO + "/raw/main/manual/julklocka-assembly.pdf"
D = drawing("cover", box=(6, 50, 136, 80))
tip = D.P((TUBES[7][0], TUBES[7][1], Z_GLASS + GLASS_TOP + 0.3))
body = [txt(12, 34, "JULKLOCKA", 15, weight=700), txt(12, 43, "VFD-klocka med 8 IV-3A-rör", 4.2),
        snowflake(128, 30, 7, 0.5), snowflake(112, 46, 3.2, 0.35, "#aaa"),
        D.svg(**LW),
        digits(D, [(x, y, Z_GLASS, 0, "24122026"[i], i in (1, 3), True) for i, (x, y) in enumerate(TUBES)]),
        star(tip[0], tip[1] - 2.2, 3.4),
        qr(9, 133, 50, "qr_manual.txt"),
        txt(64, 146, "Assembly instructions", 5.6, weight=700),
        lines(64, 154, ["Scan the QR code or use the link below", "for the 16-page illustrated booklet."], 3.3),
        lines(64, 165.5, [REPO, "/raw/main/manual/julklocka-assembly.pdf"], 2.7, weight=700),
        man(126, 199, 0.8, hat=True, mood="happy", arm="up"),
        txt(12, 193, "Christmas 2026", 4.4, weight=700), txt(12, 199.5, "From Hermann", 4.4, weight=700),
        txt(12, 205.5, "002.512.24", 3.0, fill="#888")]
sheet = page(0, "".join(body), footer=False)
