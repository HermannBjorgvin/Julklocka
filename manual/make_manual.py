import re
"""JULKLOCKA assembly booklet: IKEA-style A5 pages as HTML + inline SVG. usage: python3 make_manual.py -> manual.html"""
import math, os

INK = "#111"
GREY = "#d6d6d6"
LIGHT = "#efefef"
GLASS = "#f8f8f8"
RED = INK         # the booklet is black and white: what was red is ink, told apart by weight or dashes
HAT = "#6e6e6e"   # hats, bows and handles
W, H = 148, 210  # A5, mm

# board geometry (mm). x left->right, d = distance back from the front edge, z up from the board top
BW, BD, BT = 118.0, 39.0, 1.6
TUBE_X = [13.5 + 13 * i for i in range(8)]
TUBE_D = 39 - 30.25
HOLES = [(4, 35), (114, 35), (4, 4), (114, 4)]   # H1 rear-left, H2 rear-right (nylon), H3, H4
NYLON = (114, 35)
SLOT = (88, 105, 31, 37)                          # antenna slot x0, x1, d0, d1
TUBE_R, TUBE_HG = 5.1, 28.0                       # glass radius, cylinder height before the dome
KX, KY = 0.5, 0.42                               # oblique projection


class Fig:
    def __init__(self, ox, oy, s):
        self.ox, self.oy, self.s, self.out = ox, oy, s, []

    def P(self, x, d, z):
        return (self.ox + self.s * (x + KX * d), self.oy + self.s * (-z - KY * d))

    def add(self, t):
        self.out.append(t)

    def poly(self, pts, fill="white", stroke=INK, sw=0.35, close=True, extra=""):
        d = "M" + " L".join(f"{x:.2f},{y:.2f}" for x, y in pts) + (" Z" if close else "")
        self.add(f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round" {extra}/>')

    def line(self, a, b, sw=0.35, stroke=INK, extra=""):
        self.add(f'<line x1="{a[0]:.2f}" y1="{a[1]:.2f}" x2="{b[0]:.2f}" y2="{b[1]:.2f}" stroke="{stroke}" '
                 f'stroke-width="{sw}" stroke-linecap="round" {extra}/>')

    def hcircle(self, x, d, z, r, n=36):
        return [self.P(x + r * math.cos(t), d + r * math.sin(t), z) for t in [2 * math.pi * i / n for i in range(n)]]

    def rrect(self, x0, d0, x1, d1, z, r=3.0, n=6):
        pts = []
        for cx, cd, a0 in [(x1 - r, d0 + r, -90), (x1 - r, d1 - r, 0), (x0 + r, d1 - r, 90), (x0 + r, d0 + r, 180)]:
            for i in range(n + 1):
                a = math.radians(a0 + 90 * i / n)
                pts.append((cx + r * math.cos(a), cd + r * math.sin(a)))
        return [self.P(x, d, z) for x, d in pts]

    def slab(self, z, t, holes=(), slot=False, fill="white", side=GREY, tube_holes=False, label=None):
        top = self.rrect(0, 0, BW, BD, z)
        bot = self.rrect(0, 0, BW, BD, z - t)
        self.poly(bot, fill=side)
        for i in range(len(top)):
            j = (i + 1) % len(top)
            self.poly([bot[i], bot[j], top[j], top[i]], fill=side, stroke=side, sw=0.2)
        xs = [p[0] for p in top]
        il, ir = xs.index(min(xs)), xs.index(max(xs))
        self.line(top[il], bot[il]); self.line(top[ir], bot[ir])
        self.poly(top, fill=fill)
        for x, d in holes:
            self.poly(self.hcircle(x, d, z, 1.7, 20), fill=LIGHT, sw=0.25)
        if slot:
            x0, x1, d0, d1 = SLOT
            self.poly(self.rrect(x0, d0, x1, d1, z, r=0.6, n=2), fill=LIGHT, sw=0.25)
        if tube_holes:
            for x in TUBE_X:
                self.poly(self.hcircle(x, TUBE_D, z, 5.6), fill="#0a0a0a", stroke="#777", sw=0.3)

    def standoff(self, x, d, z0, h, nylon=False, male_down=False):
        f = "white" if nylon else LIGHT
        r = 2.75
        a, b = self.P(x - r, d, z0), self.P(x + r, d, z0)
        c, e = self.P(x + r, d, z0 + h), self.P(x - r, d, z0 + h)
        self.poly([a, b, c, e], fill=f)
        self.line(self.P(x, d, z0), self.P(x, d, z0 + h), sw=0.2)
        self.poly(self.hcircle(x, d, z0 + h, r, 6), fill=f, sw=0.3)
        self.poly(self.hcircle(x, d, z0 + h, 1.4, 12), fill="#888", sw=0.2)
        if male_down:
            self.add(thread(self.P(x, d, z0), self.P(x, d, z0 - 5), self.s))
        if nylon:
            p = self.P(x, d, z0 + h / 2)
            self.add(f'<text x="{p[0]+self.s*4:.1f}" y="{p[1]+1:.1f}" font-size="3" font-weight="700">N</text>')

    def screw(self, x, d, z):
        p = self.P(x, d, z)
        s = self.s
        self.add(thread(p, (p[0], p[1] + 5 * s), s))
        self.poly(self.hcircle(x, d, z, 2.6, 16), fill=LIGHT, sw=0.3)
        q = self.P(x, d, z + 1.6)
        self.poly([self.P(x - 2.6, d, z), self.P(x + 2.6, d, z), self.P(x + 2.6, d, z + 1.6), self.P(x - 2.6, d, z + 1.6)], fill=LIGHT, sw=0.3)
        self.poly(self.hcircle(x, d, z + 1.6, 2.6, 16), fill="white", sw=0.3)
        self.line((q[0] - 1.2 * s, q[1]), (q[0] + 1.2 * s, q[1]), sw=0.45)

    def tube(self, x, d, z0, digit=None, dp=False, leads=0.0, lit=False, rot=0.0, hv=22.0, hole=True):
        """tube standing at (x, d), glass visible from z0 up (z0 = plate top, or the glass bottom if free)."""
        r, s = TUBE_R, self.s
        k = math.sqrt(1 + KX * KX)
        cb = self.P(x, d, z0)
        ct = self.P(x, d, z0 + hv)
        hw = r * k * s * 0.97
        ey = 0.5 * hw * KY / 0.42 * 0.62
        if hole:
            self.add(f'<ellipse cx="{cb[0]:.2f}" cy="{cb[1]:.2f}" rx="{hw*1.08:.2f}" ry="{ey*1.12:.2f}" fill="#111"/>')
        if leads:
            for i in range(11):
                a = math.radians(30 * i - 20)
                p = self.P(x + 2.6 * math.cos(a), d + 2.6 * math.sin(a), z0)
                self.line(p, (p[0], p[1] + leads * s), sw=0.18)
        dome = [(ct[0] - hw * math.cos(math.pi * i / 18), ct[1] - hw * 1.0 * math.sin(math.pi * i / 18)) for i in range(19)]
        path = [(cb[0] - hw, cb[1])] + [(cb[0] - hw * math.cos(math.pi * i / 18), cb[1] + ey * math.sin(math.pi * i / 18)) for i in range(19)]
        path += [(ct[0] + hw, ct[1])] + dome[::-1][1:]
        self.poly(path, fill=GLASS)
        tip = (ct[0], ct[1] - hw)
        self.poly([(tip[0] - 0.5 * s, tip[1] + 0.3), (tip[0] - 0.4 * s, tip[1] - 1.4 * s), (tip[0] + 0.4 * s, tip[1] - 1.4 * s), (tip[0] + 0.5 * s, tip[1] + 0.3)], fill=GLASS, sw=0.25)
        self.add(f'<path d="M{ct[0]-hw*0.6:.2f},{ct[1]-hw*0.2:.2f} q{hw*0.15:.2f},{-hw*0.55:.2f} {hw*0.6:.2f},{-hw*0.7:.2f}" fill="none" stroke="#aaa" stroke-width="0.25"/>')
        f = self.P(x, d - r, z0 + hv * 0.42)
        self.add(seven(f[0], f[1], 4.6 * s, 7.6 * s, digit, dp, lit, skew=rot))

    def svg(self, w, h, x=0, y=0):
        return f'<svg x="{x}" y="{y}" width="{w}" height="{h}" viewBox="0 0 {w} {h}" overflow="visible">{"".join(self.out)}</svg>'


def thread(a, b, s):
    out = [f'<line x1="{a[0]:.2f}" y1="{a[1]:.2f}" x2="{b[0]:.2f}" y2="{b[1]:.2f}" stroke="{INK}" stroke-width="{1.6*s:.2f}" stroke-linecap="butt"/>',
           f'<line x1="{a[0]:.2f}" y1="{a[1]:.2f}" x2="{b[0]:.2f}" y2="{b[1]:.2f}" stroke="white" stroke-width="{1.0*s:.2f}" stroke-dasharray="{0.35*s:.2f} {0.35*s:.2f}"/>']
    return "".join(out)


SEG = {"0": "abcdef", "1": "bc", "2": "abged", "3": "abgcd", "4": "fgbc", "5": "afgcd", "6": "afgedc", "7": "abc",
       "8": "abcdefg", "9": "abcfgd", " ": "", "-": "g"}


def seven(cx, cy, w, h, digit, dp=False, lit=False, skew=0.0, sw=None):
    """7-segment digit centred at cx, cy. Unlit segments are faint outlines, lit ones solid."""
    t = sw or max(w * 0.16, 0.35)
    x0, x1, y0, ym, y1 = cx - w / 2, cx + w / 2, cy - h / 2, cy, cy + h / 2
    segs = {"a": ((x0, y0), (x1, y0)), "b": ((x1, y0), (x1, ym)), "c": ((x1, ym), (x1, y1)), "d": ((x0, y1), (x1, y1)),
            "e": ((x0, ym), (x0, y1)), "f": ((x0, y0), (x0, ym)), "g": ((x0, ym), (x1, ym))}
    on = SEG.get(digit or " ", "")
    out = []
    for k, (a, b) in segs.items():
        sk = lambda p: (p[0] + skew * (cy - p[1]) * 0.12, p[1])
        a, b = sk(a), sk(b)
        if k in on:
            out.append(f'<line x1="{a[0]:.2f}" y1="{a[1]:.2f}" x2="{b[0]:.2f}" y2="{b[1]:.2f}" stroke="{INK if not lit else INK}" stroke-width="{t:.2f}" stroke-linecap="round"/>')
        else:
            out.append(f'<line x1="{a[0]:.2f}" y1="{a[1]:.2f}" x2="{b[0]:.2f}" y2="{b[1]:.2f}" stroke="#ddd" stroke-width="{t*0.6:.2f}" stroke-linecap="round"/>')
    if dp:
        out.append(f'<circle cx="{x1 + t*1.6:.2f}" cy="{y1:.2f}" r="{t*0.6:.2f}" fill="{INK if not lit else INK}"/>')
    return "".join(out)


# ---------- little drawings ----------

def man(x, y, s=1.0, hat=True, mood="happy", arm="down", mug=False, antlers=False):
    """IKEA-style figure, feet at (x, y)."""
    o = []
    hx, hy = x, y - 22 * s
    o.append(f'<path d="M{x-6*s:.2f},{y:.2f} C{x-7*s:.2f},{y-10*s:.2f} {x-6.5*s:.2f},{y-15*s:.2f} {x-4*s:.2f},{y-16.5*s:.2f} '
             f'L{x+4*s:.2f},{y-16.5*s:.2f} C{x+6.5*s:.2f},{y-15*s:.2f} {x+7*s:.2f},{y-10*s:.2f} {x+6*s:.2f},{y:.2f} Z" fill="white" stroke="{INK}" stroke-width="0.45"/>')
    o.append(f'<circle cx="{hx:.2f}" cy="{hy:.2f}" r="{5*s:.2f}" fill="white" stroke="{INK}" stroke-width="0.45"/>')
    if arm == "up":
        o.append(f'<path d="M{x+5*s:.2f},{y-14*s:.2f} L{x+10*s:.2f},{y-22*s:.2f}" stroke="{INK}" stroke-width="{1.6*s:.2f}" stroke-linecap="round" fill="none"/>')
    elif arm == "point":
        o.append(f'<path d="M{x+5*s:.2f},{y-13*s:.2f} L{x+12*s:.2f},{y-15*s:.2f}" stroke="{INK}" stroke-width="{1.6*s:.2f}" stroke-linecap="round" fill="none"/>')
    if mug:
        o.append(f'<rect x="{x+6*s:.2f}" y="{y-15*s:.2f}" width="{4*s:.2f}" height="{4.5*s:.2f}" rx="{0.6*s:.2f}" fill="white" stroke="{INK}" stroke-width="0.4"/>')
        o.append(f'<path d="M{x+10*s:.2f},{y-14*s:.2f} q{2*s:.2f},{1.5*s:.2f} 0,{3*s:.2f}" fill="none" stroke="{INK}" stroke-width="0.4"/>')
        for i in range(2):
            o.append(f'<path d="M{x+(7+i*1.6)*s:.2f},{y-16*s:.2f} q{-0.8*s:.2f},{-1.5*s:.2f} 0,{-3*s:.2f}" fill="none" stroke="#888" stroke-width="0.3"/>')
    e = 1.6 * s
    o.append(f'<circle cx="{hx-e:.2f}" cy="{hy-0.5*s:.2f}" r="{0.45*s:.2f}" fill="{INK}"/><circle cx="{hx+e:.2f}" cy="{hy-0.5*s:.2f}" r="{0.45*s:.2f}" fill="{INK}"/>')
    if mood == "happy":
        o.append(f'<path d="M{hx-2*s:.2f},{hy+1.6*s:.2f} q{2*s:.2f},{1.8*s:.2f} {4*s:.2f},0" fill="none" stroke="{INK}" stroke-width="0.4" stroke-linecap="round"/>')
    elif mood == "sad":
        o.append(f'<path d="M{hx-2*s:.2f},{hy+2.8*s:.2f} q{2*s:.2f},{-1.8*s:.2f} {4*s:.2f},0" fill="none" stroke="{INK}" stroke-width="0.4" stroke-linecap="round"/>')
    else:
        o.append(f'<line x1="{hx-1.6*s:.2f}" y1="{hy+2*s:.2f}" x2="{hx+1.6*s:.2f}" y2="{hy+2*s:.2f}" stroke="{INK}" stroke-width="0.4"/>')
    if hat:
        o.append(f'<path d="M{hx-5.2*s:.2f},{hy-2.6*s:.2f} Q{hx-1*s:.2f},{hy-12*s:.2f} {hx+7.5*s:.2f},{hy-8*s:.2f} L{hx+5.2*s:.2f},{hy-2.6*s:.2f} Z" fill="{HAT}" stroke="{INK}" stroke-width="0.4"/>')
        o.append(f'<rect x="{hx-5.8*s:.2f}" y="{hy-3.6*s:.2f}" width="{11.6*s:.2f}" height="{2*s:.2f}" rx="{1*s:.2f}" fill="white" stroke="{INK}" stroke-width="0.4"/>')
        o.append(f'<circle cx="{hx+8*s:.2f}" cy="{hy-8*s:.2f}" r="{1.4*s:.2f}" fill="white" stroke="{INK}" stroke-width="0.4"/>')
    if antlers:
        for sg in (-1, 1):
            bx = hx + sg * 2.5 * s
            o.append(f'<path d="M{bx:.2f},{hy-4.6*s:.2f} l{sg*1.5*s:.2f},{-4*s:.2f} m{-sg*0.6*s:.2f},{1.6*s:.2f} l{sg*2*s:.2f},{-0.8*s:.2f} m{-sg*1.6*s:.2f},{-1.8*s:.2f} l{-sg*0.4*s:.2f},{-1.8*s:.2f}" fill="none" stroke="#555" stroke-width="{0.7*s:.2f}" stroke-linecap="round"/>')
        o.append(f'<circle cx="{hx:.2f}" cy="{hy+0.8*s:.2f}" r="{0.9*s:.2f}" fill="{RED}"/>')
    return "".join(o)


def elf(x, y, s=1.0):
    o = [man(x, y, s, hat=False, mood="happy")]
    hx, hy = x, y - 22 * s
    o.append(f'<path d="M{hx-5*s:.2f},{hy-2.5*s:.2f} L{hx+1*s:.2f},{hy-15*s:.2f} L{hx+5*s:.2f},{hy-2.5*s:.2f} Z" fill="#9a9a9a" stroke="{INK}" stroke-width="0.4"/>')
    o.append(f'<circle cx="{hx+1*s:.2f}" cy="{hy-15*s:.2f}" r="{1*s:.2f}" fill="{RED}" stroke="{INK}" stroke-width="0.3"/>')
    for sg in (-1, 1):
        o.append(f'<path d="M{hx+sg*4.8*s:.2f},{hy:.2f} l{sg*2.6*s:.2f},{-2.2*s:.2f} l{-sg*1*s:.2f},{3*s:.2f} Z" fill="white" stroke="{INK}" stroke-width="0.35"/>')
    return "".join(o)


def gift(x, y, w, h, dep=6, ribbon=HAT):
    o = [f'<path d="M{x:.2f},{y:.2f} h{w:.2f} v{-h:.2f} h{-w:.2f} Z" fill="white" stroke="{INK}" stroke-width="0.4"/>',
         f'<path d="M{x:.2f},{y-h:.2f} l{dep*0.7:.2f},{-dep*0.45:.2f} h{w:.2f} l{-dep*0.7:.2f},{dep*0.45:.2f} Z" fill="{LIGHT}" stroke="{INK}" stroke-width="0.4"/>',
         f'<path d="M{x+w:.2f},{y:.2f} l{dep*0.7:.2f},{-dep*0.45:.2f} v{-h:.2f} l{-dep*0.7:.2f},{dep*0.45:.2f} Z" fill="{GREY}" stroke="{INK}" stroke-width="0.4"/>',
         f'<rect x="{x+w/2-0.9:.2f}" y="{y-h:.2f}" width="1.8" height="{h:.2f}" fill="{ribbon}"/>',
         f'<path d="M{x+w/2:.2f},{y-h-0.3:.2f} q-4,-4 -3,0 q1,1.5 3,0 q4,-4 3,0 q-1,1.5 -3,0" fill="{ribbon}" stroke="{INK}" stroke-width="0.3"/>']
    return "".join(o)


def snowflake(x, y, r, sw=0.35, color=INK):
    o = []
    for k in range(6):
        a = math.radians(90 + 60 * k)
        ex, ey = x + r * math.cos(a), y - r * math.sin(a)
        o.append(f'<line x1="{x:.2f}" y1="{y:.2f}" x2="{ex:.2f}" y2="{ey:.2f}"/>')
        for f, l in ((0.45, 0.32), (0.75, 0.25)):
            px, py = x + f * r * math.cos(a), y - f * r * math.sin(a)
            for sg in (1, -1):
                b = a + sg * math.radians(55)
                o.append(f'<line x1="{px:.2f}" y1="{py:.2f}" x2="{px + l*r*math.cos(b):.2f}" y2="{py - l*r*math.sin(b):.2f}"/>')
    return f'<g stroke="{color}" stroke-width="{sw}" stroke-linecap="round">{"".join(o)}</g>'


def ok(x, y, r=4.5):
    return (f'<circle cx="{x}" cy="{y}" r="{r}" fill="white" stroke="{INK}" stroke-width="0.5"/>'
            f'<path d="M{x-r*0.45:.2f},{y:.2f} l{r*0.3:.2f},{r*0.35:.2f} l{r*0.6:.2f},{-r*0.7:.2f}" fill="none" stroke="{INK}" stroke-width="0.8" stroke-linecap="round" stroke-linejoin="round"/>')


def no(x, y, r=4.5):
    return (f'<circle cx="{x}" cy="{y}" r="{r}" fill="white" stroke="{INK}" stroke-width="0.5"/>'
            f'<path d="M{x-r*0.4:.2f},{y-r*0.4:.2f} l{r*0.8:.2f},{r*0.8:.2f} M{x+r*0.4:.2f},{y-r*0.4:.2f} l{-r*0.8:.2f},{r*0.8:.2f}" stroke="{INK}" stroke-width="0.8" stroke-linecap="round"/>')


def arrow(pts, sw=0.6, curve=False):
    if curve and len(pts) == 3:
        (a, b), (c, d), (e, f) = pts
        p = f"M{a:.2f},{b:.2f} Q{c:.2f},{d:.2f} {e:.2f},{f:.2f}"
        tail, head = (c, d), (e, f)
    else:
        p = "M" + " L".join(f"{x:.2f},{y:.2f}" for x, y in pts)
        tail, head = pts[-2], pts[-1]
    ang = math.atan2(head[1] - tail[1], head[0] - tail[0])
    L = 2.6
    h1 = (head[0] - L * math.cos(ang - 0.45), head[1] - L * math.sin(ang - 0.45))
    h2 = (head[0] - L * math.cos(ang + 0.45), head[1] - L * math.sin(ang + 0.45))
    return (f'<path d="{p}" fill="none" stroke="{INK}" stroke-width="{sw}" stroke-linecap="round"/>'
            f'<path d="M{head[0]:.2f},{head[1]:.2f} L{h1[0]:.2f},{h1[1]:.2f} L{h2[0]:.2f},{h2[1]:.2f} Z" fill="{INK}"/>')


def detail(cx, cy, r, inner, fx=None, fy=None):
    """magnifier circle with content `inner` (drawn in local coords centred on 0,0); optional pointer to (fx, fy)."""
    o = []
    if fx is not None:
        ang = math.atan2(fy - cy, fx - cx)
        o.append(f'<line x1="{cx + r*math.cos(ang):.2f}" y1="{cy + r*math.sin(ang):.2f}" x2="{fx:.2f}" y2="{fy:.2f}" stroke="{INK}" stroke-width="0.35"/>')
        o.append(f'<circle cx="{fx:.2f}" cy="{fy:.2f}" r="1.6" fill="none" stroke="{INK}" stroke-width="0.35"/>')
    cid = f"c{abs(hash((cx, cy, r))) % 10**8}"
    o.append(f'<clipPath id="{cid}"><circle cx="{cx}" cy="{cy}" r="{r}"/></clipPath>')
    o.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="white"/>')
    o.append(f'<g clip-path="url(#{cid})"><g transform="translate({cx},{cy})">{inner}</g></g>')
    o.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="{INK}" stroke-width="0.6"/>')
    return "".join(o)


def lead_angle(k):
    return math.radians(87 - (k - 9) * 30)   # top view, screen y down = front


def ring_top(s=2.2, tube=False, short_ok=True, mirror=False, solder=None, show_digit=True):
    """Top (or, mirrored, bottom) view of one tube position: 11 pads on a 10 mm ring + the square with the short lead's bare hole."""
    m = -1 if mirror else 1
    o = [f'<circle cx="0" cy="0" r="{6.4*s:.2f}" fill="none" stroke="{INK}" stroke-width="0.35"/>']
    for k in range(1, 12):
        a = lead_angle(k)
        x, y = m * 5 * math.cos(a) * s, 5 * math.sin(a) * s
        fill = "#9a9a9a" if (solder and k in solder) else "white"
        o.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="{0.75*s:.2f}" fill="{fill}" stroke="{INK}" stroke-width="0.35"/>')
        o.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="{0.3*s:.2f}" fill="{INK}"/>')
    a = lead_angle(12)
    x, y = m * 5 * math.cos(a) * s, 5 * math.sin(a) * s
    o.append(f'<rect x="{x-1.2*s:.2f}" y="{y-1.2*s:.2f}" width="{2.4*s:.2f}" height="{2.4*s:.2f}" fill="none" stroke="{INK}" stroke-width="0.4"/>')
    o.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="{0.55*s:.2f}" fill="{INK}"/>')
    if tube:
        o.append(f'<circle cx="0" cy="0" r="{5.1*s:.2f}" fill="none" stroke="#777" stroke-width="0.5" stroke-dasharray="1.2 0.8"/>')
        if show_digit:
            o.append(f'<rect x="{-2.4*s:.2f}" y="{2.8*s:.2f}" width="{4.8*s:.2f}" height="{0.5*s:.2f}" fill="{INK}"/>')
        lx, ly = m * 2.65 * math.cos(a) * s, 2.65 * math.sin(a) * s
        o.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="{0.6*s:.2f}" fill="{RED}"/>')
        o.append(f'<text x="{x-1.7*s:.2f}" y="{y+0.9:.2f}" font-size="2.6" text-anchor="end" fill="{RED}" font-weight="700">short lead</text>')
        o.append(f'<text x="0" y="{7.3*s:.2f}" font-size="2.6" text-anchor="middle" font-weight="700">front</text>')
    return "".join(o)


def page(n, body, footer=True):
    pn = ""
    if footer and n:
        pn = (f'<g transform="translate({W-14},{H-12})">{snowflake(0, 0, 5.2, 0.4, "#bbb")}'
              f'<text x="0" y="1.4" font-size="4" text-anchor="middle" font-weight="700">{n}</text></g>')
    return f'<section class="page"><svg width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">{body}{pn}</svg></section>'


def stepnum(n, x=10, y=24):
    return f'<text x="{x}" y="{y}" font-size="17" font-weight="700">{n}</text>'


def txt(x, y, s, size=3.6, anchor="start", weight=400, fill=INK, italic=False):
    st = ' font-style="italic"' if italic else ""
    return f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" font-weight="{weight}" fill="{fill}"{st}>{s}</text>'


def lines(x, y, rows, size=3.4, gap=1.35, anchor="start", weight=400):
    return "".join(txt(x, y + i * size * gap, r, size, anchor, weight) for i, r in enumerate(rows))


def count(x, y, n):
    return txt(x, y, f"{n}x", 5, "start", 700)


# PAGES
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'pages.py')).read())

css = """
@page { size: 148mm 210mm; margin: 0; }
html, body { margin: 0; padding: 0; background: #888; }
body { font-family: 'Noto Sans', 'DejaVu Sans', Verdana, sans-serif; }
.page { width: 148mm; height: 210mm; background: white; margin: 6mm auto; break-after: page; overflow: hidden; }
@media print { html, body { background: white; } .page { margin: 0; } }
svg text { font-family: "Noto Sans", "DejaVu Sans", Verdana, sans-serif; }
"""
html = f"""<!doctype html><html><head><meta charset="utf-8"><title>JULKLOCKA assembly</title><style>{css}</style></head><body>{''.join(pages)}</body></html>"""
def _grey(mo):
    h = mo.group(1)
    if len(h) == 3:
        h = "".join(ch * 2 for ch in h)
    r, g, b = (int(h[i:i + 2], 16) for i in (0, 2, 4))
    if max(r, g, b) - min(r, g, b) < 6:
        return mo.group(0)
    v = round(0.2126 * r + 0.7152 * g + 0.0722 * b)
    return "#%02x%02x%02x" % (v, v, v)
html = re.sub(r"#([0-9a-fA-F]{6}|[0-9a-fA-F]{3})\b", _grey, html)
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "manual.html")
open(out, "w").write(html)
print(out, len(pages), "pages")
# the single printed sheet that points at the booklet: the same drawing scaled up to A4 (A5 x 1.414)
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "sheet.html")
css_a4 = css.replace("148mm", "210mm").replace("210mm 210mm", "210mm 297mm").replace("height: 210mm", "height: 297mm")
assert "size: 210mm 297mm" in css_a4 and "width: 210mm; height: 297mm" in css_a4, css_a4
sheet_a4 = sheet.replace(f'width="{W}mm" height="{H}mm"', 'width="210mm" height="297mm"')
assert sheet_a4 != sheet
open(out, "w").write(re.sub(r"#([0-9a-fA-F]{6}|[0-9a-fA-F]{3})\b", _grey, f"""<!doctype html><html><head><meta charset="utf-8"><title>JULKLOCKA</title><style>{css_a4}</style></head><body>{sheet_a4}</body></html>"""))
print(out)
