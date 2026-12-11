# page layouts for make_manual.py (exec'd there: shares txt, lines, man, elf, gift, snowflake, ok, no, arrow, page, ...)
import math
from views import (PUTTY9, drawing, flip_pt, LIFT6, LIFT11, E_LIFT, F_DROP, FS_DROP, PLATE_LIFT, G_LIFT, GUIDE_LIFT, SCREW_LIFT, T3_Z, PUTTY_Z,
                   BP_LIFT, BS_LIFT, OFF_G, OFF_GUIDE, OFF_SCREW, TOP_SCREW_LIFT)
from model import (lead_lines, TUBES, HOLES, STAND_BOT, SCREW_LONG, DIGIT_Z0, T_BOARD, Z_PT, Z_PTT, Z_PB, R_GLASS, Z_GLASS, BT1, USB, BUTTONS, digit_polys,
                   lead_dir, HC_GLASS, GLASS_TOP, BOARD_D, Z_GT, Z_GTT)

pages = []
GREEN, GREEN_D = "#0a9b72", "#06724f"
PUTTY, PUTTY_D = "#8cc4ea", "#3f6f92"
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


def ellipsoid_pts(c, r, tf=None):
    out = []
    for i in range(24):
        th = math.pi * i / 23
        for j in range(36):
            ph = 2 * math.pi * j / 36
            p = (c[0] + r[0] * math.sin(th) * math.cos(ph), c[1] + r[1] * math.sin(th) * math.sin(ph), c[2] + r[2] * math.cos(th))
            out.append(tf(p) if tf else p)
    return out


def putty_fill(D, c, r=(3.4, 1.9, 1.5), tf=None, stroke=False):
    h = hull([D.P(p) for p in ellipsoid_pts(c, r, tf)])
    o = path2(h, PUTTY, INK if stroke else "none", 0.42 if stroke else 0.2)
    if stroke:
        o += snowflake(sum(p[0] for p in h) / len(h), sum(p[1] for p in h) / len(h), min(2.2, D.s * r[0] * 0.45), 0.22, "white")
    return o


def putty_pair_c(x, y):
    return [(x, y - R_GLASS - 1.25, PUTTY_Z), (x, y + R_GLASS + 1.25, PUTTY_Z)]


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


def bow(x, y, s=1.0, color=RED):
    return (f'<g transform="translate({x:.2f},{y:.2f}) scale({s})">'
            f'<path d="M0,0 C-3,-4 -7,-3.4 -6.6,-0.6 C-6.3,1.6 -2.6,1.4 0,0 Z" fill="{color}" stroke="{INK}" stroke-width="0.3"/>'
            f'<path d="M0,0 C3,-4 7,-3.4 6.6,-0.6 C6.3,1.6 2.6,1.4 0,0 Z" fill="{color}" stroke="{INK}" stroke-width="0.3"/>'
            f'<path d="M0,0 l-2.4,4.4 M0,0 l2.2,4.6" stroke="{color}" stroke-width="0.9" stroke-linecap="round"/>'
            f'<circle cx="0" cy="0" r="1.1" fill="{color}" stroke="{INK}" stroke-width="0.3"/></g>')


def star(x, y, r=3.2, fill="#e8b923"):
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
            f'<path d="M8,-0.8 C13,-2.6 20,-4.4 30,-4.2 L30.4,-2.2 C21,-2.0 14,-0.6 8.4,0.6 Z" fill="{RED}" stroke="{INK}" stroke-width="0.35"/>'
            f'<path d="M8,0.8 C13,2.6 20,4.4 30,4.2 L30.4,2.2 C21,2.0 14,0.6 8.4,-0.6 Z" fill="{RED}" stroke="{INK}" stroke-width="0.35"/></g>')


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
body = [txt(12, 34, "JULKLOCKA", 15, weight=700), txt(12, 43, "8-rörs VFD-klocka · IV-3A", 4.2),
        snowflake(128, 30, 7, 0.5), snowflake(112, 46, 3.2, 0.35, "#aaa"),
        D.svg(**LW),
        digits(D, [(x, y, Z_GLASS, 0, "24122026"[i], i in (1, 3), True) for i, (x, y) in enumerate(TUBES)]),
        star(tip[0], tip[1] - 2.2, 3.4),
        man(126, 199, 0.95, hat=True, mood="happy", arm="up"),
        txt(12, 191, "Christmas 2026", 4.4, weight=700), txt(12, 197.5, "From: Hermann", 4.4, weight=700),
        txt(12, 204, "002.512.24", 3.0, fill="#888")]
pages.append(page(0, "".join(body), footer=False))

# ================================================================ 2 before you start ==========================
body = [txt(10, 22, "Before you start", 7, weight=700)]
tools = [("iron", "Soldering iron, 1 mm tip, 330 °C"), ("solder", "Solder: 1 m of 0.6 mm rosin core, leaded (in the bag)"), ("cut", "Flush cutters"),
         ("putty", "Poster putty (in the bag)")]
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
        g = gift(-1, 9, 9, 8, 5) + gift(12, 9, 9, 8, 5, ribbon="#1d7a3a")
    else:
        g = (f'<path d="M1,6 q2,-8 9,-6 q7,-1 8,5 q-1,5 -8,4 q-8,2 -9,-3 Z" fill="{PUTTY}" stroke="{INK}" stroke-width="0.5"/>'
             + snowflake(10, 3, 2.4, 0.3, "white"))
    body.append(f'<g transform="translate(16,{y})">{g}</g>' + txt(50, y + 4, lab, 3.6))
    y += 15
# how one joint is made: three small pictures of a pad, its lead and the iron
def joint(x, y, stage):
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
    return f'<g transform="translate({x},{y})">' + "".join(g) + "</g>"
body.append(txt(12, 103, "Every joint", 4.4, weight=700))
for k, (rows, bold) in enumerate(((["Tip on the pad and the lead", "together. Count to 3."], "1"), (["Feed solder in where they", "meet, until it flows round", "the lead."], "2"),
                                  (["Solder away first,", "then the iron."], "3"))):
    x = 12 + k * 44
    body.append(joint(x, 105, k + 1) + txt(x, 132, bold, 4.2, weight=700) + lines(x + 5, 132, rows, 2.9))
body.append(ok(15, 150, 2.6) + lines(20, 149.2, ["A small shiny cone that hugs the lead."], 3.0)
            + no(80, 150, 2.6) + lines(85, 149.2, ["A dull ball on the pad: heat it again."], 3.0))
yb = 186
body += [man(20, yb, 0.62, hat=False, mood="sad"), txt(26, yb - 19, "?", 6, weight=700),
         arrow([(30, yb - 8), (40, yb - 8)], 0.5),
         f'<rect x="43" y="{yb-15}" width="7" height="12" rx="1.2" fill="white" stroke="{INK}" stroke-width="0.5"/><circle cx="46.5" cy="{yb-5}" r="0.7" fill="{INK}"/>',
         txt(41, yb + 4, "Hermann", 2.8, weight=700), arrow([(53, yb - 8), (63, yb - 8)], 0.5),
         man(72, yb, 0.62, hat=True, mood="happy"),
         man(96, yb, 0.62, hat=True, mood="happy"), txt(106, yb - 9, "+", 6, "middle", 700), elf(116, yb, 0.5),
         txt(86, yb + 6, "1 person + 1 elf is enough", 2.8, weight=700)]
pages.append(page(2, "".join(body)))

# ================================================================ 3 parts ======================================
body = [txt(10, 22, "Parts", 7, weight=700), elf(134, 26, 0.42)]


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


def putty_cell(Dc, when):
    if when != "under":
        return ""
    return putty_fill(Dc, (0, 0, 0), (5.5, 4.2, 3.0)) + putty_fill(Dc, (3.5, 2, 1.5), (3.5, 3.0, 2.4))


body.append(pcell(10, 30, 62, 44, "A", 1, "clock board, all parts and the battery fitted", "pA"))
body.append(pcell(76, 30, 62, 44, "B", 1, "top plate (2 small holes)", "pB"))
body.append(pcell(10, 78, 62, 44, "C", 1, "bottom plate, first the tube guide", "pC"))
body.append(cell(76, 78, 62, 44, "D", 8, "IV-3A tube"))
Dt = drawing("pD", scale=0.78, anchor=(0, 0, 0), at=(0, 0))
body.append(f'<g transform="translate(107,101) rotate(-90) translate(0,2)">' + Dt.svg(w_outline=0.36, w_sharp=0.2)
            + leads(Dt, 0, 0, 0, "free", 30, sw=0.13) + '</g>')
for i, (lab, n, name, view, pad, ex) in enumerate((
        ("E", 4, "standoff 6 mm", "pE", (3, 15, 3, 11), None), ("F", 4, "standoff 3 mm", "pF", (3, 18, 3, 14), None),
        ("G", 4, "standoff 15 mm", "pJ", (5, 10, 5, 7), None), ("H", 8, "screw 6 mm", "pG", (4, 18, 4, 14), None),
        ("I", 4, "screw 10 mm", "pK", (4, 15, 4, 11), None), ("J", 1, "poster putty", "pI", (2, 18, 2, 14), putty_cell))):
    body.append(pcell(10 + i * 21.6, 126, 20, 52, lab, n, name, view, pad=pad, extra=ex, ns=2.3))
body.append(lines(10, 187, ["G and 4 of the screws H are only for soldering.", "Not included: a USB-C charger, 5 V 1 A."], 3.0))
pages.append(page(3, "".join(body)))

# ================================================================ 4 step 1 ==============================
D = drawing("s3a", scale=2.1, anchor=(0, 0, 0), at=(30, 98))
body = [stepnum(1), D.svg(**LW), leads(D, 0, 0, 0, "free", 26, sw=0.24)]
a = D.P((2.65 * lead_dir(12)[0], 2.65 * lead_dir(12)[1], -5))
body.append(arrow([(a[0] + 16, a[1] + 8), (a[0] + 2.2, a[1] + 0.8)], 0.55) + lines(a[0] + 17, a[1] + 9, ["The short lead", "shows the way."], 3.6, weight=700))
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
ring.append(txt(fr[0], fr[1] + 1, "front", 3.0, "middle", 700))
body.append(f'<g transform="translate(106,62)">{clipcircle(0, 0, 30, "".join(ring))}</g>')
body.append(txt(106, 28.5, "seen from above", 2.8, "middle", fill="#555"))
body.append(lines(80, 100, ["Short lead over the square:", "it stays out of the holes.", "Digit to the front edge."], 3.2, weight=700))
for i, (name, mark, mode) in enumerate((("s3c_bad", no, "bent"), ("s3c_ok", ok, "free"))):
    x0 = 66 + i * 38
    Dd = drawing(name, scale=1.45, anchor=(0, 0, 0), at=(x0 + 16, 140))
    body.append(cliprect(x0, 126, 34, 46, Dd.svg(w_outline=0.36, w_sharp=0.22) + leads(Dd, 0, 0, 0, mode, 30, short_red=False, sw=0.2)))
    body.append(mark(x0 + 17, 180, 4))
body.append(lines(12, 192, ["Straighten the leads gently.", "No sharp bends right at the glass."], 3.2))
pages.append(page(4, "".join(body)))

# ================================================================ 5 tip: leads cut to a staircase ==============================
STAIR_FULL, STAIR_STEP, STAIR_SPLAY = 34.0, 2.0, 9.0   # as drawn: lead length, step from lead to lead, spread at the tips
Dt = drawing("tip", scale=2.0, anchor=(0, 0, 0), at=(40, 98))
up = lambda q: (q[0], -q[1], -q[2])                    # the tube is held leads up
body = [txt(10, 22, "Tip", 7, weight=700), txt(25, 22, "leads in one at a time", 4.4, weight=700), elf(134, 26, 0.42)]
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
body.append(lines(80, 46, ["All eleven leads into", "their holes at once", "is fiddly."], 3.4))
body.append(lines(80, 66, ["Spread the leads out a", "little. Start next to the", "short lead and go round", "the circle: cut each lead", "1–2 mm shorter than", "the one before."], 3.4, weight=700))
body.append(lines(80, 100, ["Keep the shortest at", "least 15 mm long."], 3.0))
x0, yb, k = 26, 154, 0.85
body.append(seg((x0 - 6, yb), (x0 + 11 * 9 + 6, yb), INK, 1.0))
body.append(seg((x0, yb), (x0, yb + 7 * k), RED, 0.9) + txt(x0, yb + 7 * k + 4, "short lead", 2.6, "middle", 700, RED))
for i in range(1, 12):
    x, L = x0 + 9 * i, (STAIR_FULL - STAIR_STEP * (i - 1)) * k
    body.append(seg((x, yb + L), (x, yb + STAIR_FULL * k), "#aaa", 0.25, 'stroke-dasharray="0.9 0.7"') + seg((x, yb), (x, yb + L), INK, 0.55))
body.append(arrow([(x0 + 9, yb - 4), (x0 + 99, yb - 4)], 0.45) + txt(x0 + 54, yb - 6, "round the circle", 2.8, "middle"))
body.append(txt(x0 + 9, yb + STAIR_FULL * k + 4.5, "longest", 2.6, "middle") + txt(x0 + 99, yb + STAIR_FULL * k + 4.5, "shortest", 2.6, "middle"))
body.append(lines(12, 197, ["Now they find their holes one at a time, longest first."], 3.4, weight=700))
pages.append(page(5, "".join(body)))

# ================================================================ 6 steps 2-3 ==============================
D = drawing("s3in", box=(6, 30, 98, 76))
tx, ty = TUBES[0]
body = [stepnum(2), D.svg(w_outline=0.36, w_sharp=0.2), leads(D, tx, ty, T3_Z, "free", 36, short_red=False, sw=0.14, stair=1.6)]
body.append(arrow([D.P((tx - 9, ty, T3_Z + 12)), D.P((tx - 9, ty, T_BOARD + 16))], 0.55))
body.append(lines(108, 40, ["Start at", "the left."], 3.8, weight=700)
            + lines(108, 54, ["Leads into the", "ring, short lead", "over the square,", "digit to the", "front."], 3.2)
            + lines(108, 82, ["All 8 tubes."], 3.6, weight=700))
body.append(stepnum(3, 10, 128))
K = drawing("s4k", scale=2.0, anchor=flip_pt((tx, ty, 0)), at=(0, 0))
body.append(f'<g transform="translate(40,164)">{clipcircle(0, 0, 27, K.svg(w_outline=0.4, w_sharp=0.22))}</g>' + ok(64, 188, 4))
body.append(lines(76, 140, ["Look underneath:"], 3.8, weight=700) + lines(76, 146.5, ["11 leads through 11 holes,", "on every tube."], 3.6, weight=700)
            + lines(76, 161, ["An empty hole, or two leads in", "one: lift the tube out and try", "again."], 3.2)
            + lines(76, 178, ["On top, no lead lies folded on", "the board and the short lead", "rests on its square."], 3.2))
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
body.append(lines(12, 184, ["At each corner: E on top, F underneath, a screw H up", "through F and the board into E. Finger tight."], 3.3, weight=700))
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
body.append(lines(12, 182, ["Plate B (2 small holes) down over the tubes,", "then the 4 long standoffs G."], 3.3, weight=700))
body.append(lines(12, 193, ["Plate C on top, 4 screws H. The two plates hold the tubes upright;", "plate C goes underneath at the end."], 3.3))
pages.append(page(8, "".join(body)))

# ================================================================ 9 step 6 ==============================
D = drawing("s8a", box=(6, 40, 136, 70))
body = [stepnum(6), D.svg(**LW)]
body.append(digits(D, [(x, y, Z_GLASS, 0, "8", True, False) for x, y in TUBES], unlit="#aaa", hide=[guide_hull(D, 0, 118, 0, 46)]))
zb = Z_GLASS + DIGIT_Z0      # the bottoms of the digits
body.append(seg(D.P((TUBES[0][0] - 5, TUBES[0][1] - 1.3, zb)), D.P((TUBES[7][0] + 5, TUBES[7][1] - 1.3, zb)), RED, 0.3,
                'stroke-dasharray="1 0.8"'))
body.append(lines(56, 20, ["All the digits at the same height:"], 3.4, weight=700)
            + lines(56, 25.5, ["the bottoms of the digits in one line, every digit", "square to the front. Slide and turn the tubes.",
                               "Go by the digits: the glass differs from tube to tube."], 3.0))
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
body.append(txt(12, 204, "Take your time: this is what everyone will look at.", 3.0, weight=700))
pages.append(page(9, "".join(body), footer=False))

# ================================================================ 10 step 7 ====================================
tx, ty = TUBES[0]
body = [stepnum(7)]
S = drawing("s4b", box=(30, 32, 88, 100))
cut = []
for loops in S.extra.get("cut", []):
    pl = loops[0]
    zs = [p[2] for p in pl]
    ys = [p[1] for p in pl]
    zc, yc = sum(zs) / len(zs), sum(ys) / len(ys)
    if (Z_PT - 0.1 <= zc <= Z_PTT + 0.1 or Z_GT - 0.1 <= zc <= Z_GTT + 0.1) and max(zs) - min(zs) < 3.2:
        col = "#3a3a3a"
    elif zc < T_BOARD + 0.2 and max(zs) - min(zs) < 1.7:
        col = "#2b2b2b"
    elif zc > Z_GTT and max(zs) - min(zs) < 3.6 and abs(yc - ty) > 4:
        col = PUTTY
    else:
        col = "#dde9ee"
    cut.append(loops_path(S, loops, col, INK, 0.2))
body.append("".join(cut) + S.svg(w_outline=0.4, w_sharp=0.22))
fa = S.P((tx, -3, Z_PTT + 7))
body.append(arrow([(fa[0] + 2, fa[1]), (fa[0] - 10, fa[1])], 0.55) + txt(fa[0] - 10, fa[1] - 2, "front", 3.0, weight=700))
pb = S.P((tx, ty + R_GLASS + 2.5, PUTTY_Z + 1.0))
body.append(leader(pb, (122, pb[1] - 5), "putty"))
for z, lab in ((Z_GTT - 1.5, "plate C"), (Z_PTT - 1.5, "plate B"), (0.75, "board")):
    q = S.P((tx, 30, z))
    body.append(leader(q, (122, q[1]), lab, 2.8))
C = drawing("s4c", box=(12, 142, 56, 44))
ins = []
for i in range(3):
    for c in putty_pair_c(*TUBES[i]):
        ins.append(putty_fill(C, c))
ins.append(C.svg(w_outline=0.3, w_sharp=0.18))
for i in range(3):
    x, y = TUBES[i]
    ins.append(seg(C.P((x - 2.7, y - 1.3, 30)), C.P((x + 2.7, y - 1.3, 30)), INK, 0.7))
body.append("".join(ins) + txt(40, 190, "from above", 2.6, "middle", fill="#555"))
body.append(lines(76, 152, ["Putty in front of and", "behind each tube, on", "plate C."], 3.6, weight=700)
            + lines(76, 170, ["It keeps the tube where it is", "while you solder. No room for", "putty at the sides."], 3.2))
pages.append(page(10, "".join(body)))

# ================================================================ 11 step 8 ==============================
D = drawing("s6", box=(6, 34, 136, 92))
tx, ty = TUBES[0]
tf6 = lambda p: flip_pt(p, LIFT6)
body = [stepnum(8)]
for x, y in TUBES:
    body.append(tube_cover(D, x, y, Z_GLASS, tf=tf6))
for x, y in TUBES:
    for c in putty_pair_c(x, y):
        body.append(putty_fill(D, c, tf=tf6))
body.append(D.svg(**LW))
body.append(digits(D, [(x, y, Z_GLASS, 0, "8", False, False) for x, y in TUBES], tf=tf6, unlit="#aaa"))
body.append(arrow([(52, 40), (70, 30), (88, 40)], 0.7, curve=True) + txt(70, 26, "flip", 3.6, "middle", 700))
body.append(lines(12, 134, ["Turn the clock over."], 3.4, weight=700))
B = drawing("s6b", scale=2.0, anchor=flip_pt((tx, ty, 0)), at=(0, 0))
fx, fy = B.P(flip_pt((tx + 5 * lead_dir(3)[0], ty + 5 * lead_dir(3)[1], -0.6)))
inner = B.svg(w_outline=0.4, w_sharp=0.22) + iron(fx + 0.6, fy - 0.4, -32, 0.8)
body.append(f'<g transform="translate(40,170)">{clipcircle(0, 0, 26, inner)}</g>')
body.append(lines(72, 150, ["1. Solder ONE lead on each tube."], 3.6, weight=700) + lines(72, 155.5, ["Turn it over and check the line again", "(step 6). Easy to fix with one joint."], 3.0)
            + lines(72, 173, ["2. Solder the other 10 on each."], 3.6, weight=700) + lines(72, 178.5, ["Not the short lead: it just", "sits over its square."], 3.0))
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
body.append(lines(12, 146, ["Trim the leads about 1 mm above the solder."], 3.6, weight=700))
body.append(gift(112, 196, 14, 12, 5) + lines(12, 186, ["Collect the offcuts. They don't belong", "under the tree (or on the board)."], 3.2))
pages.append(page(12, "".join(body)))

# ================================================================ 13 steps 10-11 ==============================
body = [stepnum(10)]
D9 = drawing("s9", box=(10, 30, 50, 50))
tx, ty = TUBES[0]
body.append(D9.svg(**LW))
body.append(digits(D9, [(tx, ty, Z_GLASS, 0, "8", True, False)], unlit="#aaa", hide=[guide_hull(D9, tx - 12, tx + 12, 0, 24)]))
pc = (tx + PUTTY9[0], ty - R_GLASS - 1.25 + PUTTY9[1], PUTTY_Z + PUTTY9[2])
body.append(putty_fill(D9, pc, stroke=True))
a9 = D9.P((tx - 3, ty - R_GLASS - 1.6, PUTTY_Z + 1)); b9 = D9.P((pc[0] + 3.8, pc[1] + 2, pc[2]))
body.append(arrow([a9, b9], 0.5))
body.append(lines(66, 44, ["All 8 tubes soldered and trimmed:", "turn it the right way up. Putty off.", "Dab off the last bits with the putty", "ball."], 3.2))
body.append(stepnum(11, 10, 100))
D10 = drawing("s10", box=(24, 86, 118, 100))
body.append(D10.svg(w_outline=0.36, w_sharp=0.2))
body.append(digits(D10, [(x, y, Z_GLASS, 0, "8", True, False) for x, y in TUBES], unlit="#aaa"))
for x, y in HOLES:
    body.append(arrow([D10.P((x, y, Z_GTT + OFF_GUIDE + 0.6)), D10.P((x, y, Z_GTT + OFF_SCREW - 6.6))], 0.45))   # screws up
    body.append(arrow([D10.P((x, y, Z_GT + OFF_G + 0.6)), D10.P((x, y, Z_GT + OFF_GUIDE - 0.6))], 0.45))          # plate C up
    body.append(arrow([D10.P((x, y, Z_PTT + 0.6)), D10.P((x, y, Z_PTT + OFF_G - 6.6))], 0.45))                    # standoffs up
body.append(lines(12, 194, ["The 4 screws out (keep them), plate C up and off the", "tubes, the 4 long standoffs G out."], 3.3, weight=700))
pages.append(page(13, "".join(body)))

# ================================================================ 14 steps 12-13 ==============================
body = [stepnum(12)]
Da = drawing("s11a", box=(44, 24, 96, 62))
body.append(Da.svg(w_outline=0.34, w_sharp=0.18))
body.append(digits(Da, [(x, y, Z_GLASS, 0, "8", True, False) for x, y in TUBES], unlit="#aaa"))
for x, y in HOLES:
    body.append(arrow([Da.P((x, y, Z_PTT + TOP_SCREW_LIFT - 6.6)), Da.P((x, y, Z_PTT + 0.6))], 0.45))
body.append(lines(12, 38, ["The same 4", "screws where", "the long", "standoffs were."], 3.2))
body.append(stepnum(13, 10, 104))
D11 = drawing("s11", box=(10, 112, 128, 82))
body.append(D11.svg(w_outline=0.34, w_sharp=0.18))
for x, y in HOLES:
    p = flip_pt((x, y, Z_PB - 3.0), LIFT11)
    body.append(arrow([D11.P((p[0], p[1], p[2] + BP_LIFT + BS_LIFT - SCREW_LONG - 0.6)), D11.P((p[0], p[1], p[2] + BP_LIFT + 3.6))], 0.45))
body.append(lines(40, 94, ["Turn the clock over. The 4 screws out, F stays. Plate C on,", "its big holes away from the tubes. The 4 long screws I."], 3.3))
body.append(txt(12, 204, "Left over: the 4 long standoffs G and 4 screws H.", 3.0, fill="#555"))
pages.append(page(14, "".join(body)))

# ================================================================ 15 step 14 ==============================
D = drawing("s12a", box=(8, 28, 106, 62))
body = [stepnum(14), D.svg(**LW)]
for j, name in enumerate(["SET", "UP", "DOWN"]):
    x, y = BUTTONS[name]
    a = D.P((118.3, y, T_BOARD + 1.0))
    body.append(leader(a, (120, 44 + j * 7), name, 3.0))
body.append(txt(12, 34, "seen from the back, right end", 2.8, fill="#555"))
u = D.P((USB[0], BOARD_D + 7.0, T_BOARD + 1.6))
body.append(leader(u, (u[0] - 22, 98), "USB-C, 5 V 1 A", 3.0, "end"))
body.append(txt(12, 109, "Set the time", 4.4, weight=700))
yy = 116.5
for n, row in (("1", "Hold SET for 1 second. The hours blink."), ("2", "UP / DOWN to change them. Hold to go faster."),
               ("3", "SET: on to the minutes. Same again."), ("4", "SET saves the time, with the seconds at 00."),
               ("", "Press it just as the minute changes on your phone.")):
    body.append(txt(12, yy, n, 3.3, weight=700) + txt(18, yy, row, 3.3))
    yy += 4.6
body.append(txt(18, yy + 0.6, "No button for 30 s: it stops without saving.", 2.9, fill="#555"))
body.append(txt(12, 152, "Brightness", 4.4, weight=700)
            + lines(12, 159.5, ["UP / DOWN, any time you're not setting the time.", "It remembers."], 3.3))
body.append(lines(12, 174, ["All the digits blinking: the clock needs the time set."], 2.9))
body.append(txt(12, 185, "Battery", 4.4, weight=700)
            + lines(12, 192.5, ["A Philips lithium coin cell (CR2032), already fitted, keeps the time", "while the clock is unplugged. It lasts 10 years or more."], 3.3))
pages.append(page(15, "".join(body)))

# ================================================================ 16 make it your own ===========================
REPO = "github.com/HermannBjorgvin/Julklocka"


def qr(x, y, size):
    """QR code for https://REPO (qr_github.txt: segno.make(url, error="m"), one row of 0/1 per line)."""
    rows = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "qr_github.txt")).read().split()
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


body = [txt(10, 22, "Make it your own", 7, weight=700), elf(134, 26, 0.42)]
body.append(lines(12, 34, ["Inside is an ESP32-C3 with Wi-Fi and Bluetooth, and", "everything about the clock is open:"], 3.4))
body.append(qr(10, 41, 27))
body.append(txt(40, 52, REPO, 3.6, weight=700)
            + lines(40, 59, ["Schematic, board and firmware."], 3.0))
body.append(txt(12, 79, "Point your AI agent at it", 4.4, weight=700))
body.append(lines(12, 86, ["Give an AI coding agent (Claude Code or similar) the link", "and tell it what the clock should do. It writes the new",
                           "firmware and flashes it over the USB-C cable. For example:"], 3.2))
body.append(f'<rect x="12" y="99" width="124" height="15" rx="2" fill="#eef6f1" stroke="{GREEN}" stroke-width="0.35"/>')
body.append(lines(16, 105, ["“Read github.com/HermannBjorgvin/Julklocka, change the firmware so", "the clock counts down the days to Christmas Eve, then flash it.”"],
                  3.0))
body.append(txt(12, 124, "Ideas", 4.4, weight=700))
yy = 131
for row in ("Sets its own time over Wi-Fi, summer time and all.", "Counts down to Christmas Eve, a birthday or New Year.",
            "Shows the temperature outside from the weather forecast.", "Kitchen or Pomodoro timer: the lights go red when time's up.",
            "Set the time and the light colours from your phone (Bluetooth).", "Any number from the internet: bus departures, a share price,",
            "   a Home Assistant sensor."):
    if not row.startswith(" "):
        body.append(f'<circle cx="13.6" cy="{yy - 1.1:.2f}" r="0.8" fill="{GREEN}"/>')
    body.append(txt(17, yy, row.strip(), 3.1))
    yy += 4.4
body.append(lines(12, 166, ["Computer can't find it? Paper clip in the small holes: hold BOOT (left), tap RESET (right),",
                            "let go of BOOT, flash, then tap RESET once more."], 2.7))
D2 = drawing("s12b", box=(10, 171, 92, 23))
body.append(D2.svg(w_outline=0.3, w_sharp=0.18) + digits(D2, [(x, y, Z_GLASS, 0, "15-00-00"[i], False, True) for i, (x, y) in enumerate(TUBES)]))
body.append(man(128, 198, 0.72, hat=True, mood="happy", mug=True))
body.append(txt(12, 204, "God Jul!", 7, weight=700))
pages.append(page(16, "".join(body), footer=False))
