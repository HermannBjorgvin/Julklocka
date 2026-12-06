"""Power fanout for the 4-layer board: give every SMD pad on /GND and /+5V a short stub and a via down to its inner
plane (In1 = GND, In2 = +5V), before autorouting. Reads a board file (read-only), writes Konnect calls.
usage: fanout.py BOARD.kicad_pcb calls.json [REF,REF,...]"""
import json
import math
import sys
import pcbnew

BOARD = "/home/hermann/Documents/iv3-clock/hardware/iv3-clock.kicad_pcb"
NETS = tuple(sys.argv[4].split(",")) if len(sys.argv) > 4 else ("/GND", "/+5V")
VIA_D, VIA_DRILL, STUB_W = 0.6, 0.3, 0.3
CLR, EDGE_CLR = 0.2, 0.5


def mm(v):
    return pcbnew.ToMM(v)


def seg_pt_dist(ax, ay, bx, by, px, py):
    dx, dy = bx - ax, by - ay
    L = dx * dx + dy * dy
    t = 0 if L == 0 else max(0, min(1, ((px - ax) * dx + (py - ay) * dy) / L))
    return math.hypot(ax + t * dx - px, ay + t * dy - py)


def rect_pt_dist(r, px, py):  # r = (x0, y0, x1, y1)
    dx = max(r[0] - px, 0, px - r[2])
    dy = max(r[1] - py, 0, py - r[3])
    return math.hypot(dx, dy)


def seg_rect_dist(ax, ay, bx, by, r):
    if r[0] <= ax <= r[2] and r[1] <= ay <= r[3]:
        return 0.0
    n = 12
    return min(rect_pt_dist(r, ax + (bx - ax) * i / n, ay + (by - ay) * i / n) for i in range(n + 1))


b = pcbnew.LoadBoard(sys.argv[1])
pads = []  # (rect, net, smd, layers set, pad)
for f in b.GetFootprints():
    for p in f.Pads():
        bb = p.GetBoundingBox()
        r = (mm(bb.GetLeft()), mm(bb.GetTop()), mm(bb.GetRight()), mm(bb.GetBottom()))
        cu = {b.GetLayerName(l) for l in p.GetLayerSet().CuStack()}
        pads.append((r, p.GetNetname(), p.GetAttribute() == pcbnew.PAD_ATTRIB_SMD, cu, p))
edges = []  # segments on Edge.Cuts (board outline + LED cut-outs), arcs approximated by their bbox corners
for d in list(b.GetDrawings()) + [g for f in b.GetFootprints() for g in f.GraphicalItems()]:
    if d.GetLayerName() != "Edge.Cuts":
        continue
    bb = d.GetBoundingBox()
    edges.append((mm(bb.GetLeft()), mm(bb.GetTop()), mm(bb.GetRight()), mm(bb.GetBottom())))
cutouts = []  # a footprint's own Edge.Cuts outline (LED light holes) as one box: nothing inside it either
for f in b.GetFootprints():
    bbs = [g.GetBoundingBox() for g in f.GraphicalItems() if g.GetLayerName() == "Edge.Cuts"]
    if bbs:
        cutouts.append((min(mm(q.GetLeft()) for q in bbs), min(mm(q.GetTop()) for q in bbs),
                        max(mm(q.GetRight()) for q in bbs), max(mm(q.GetBottom()) for q in bbs)))
outline = b.GetBoardEdgesBoundingBox()
OX0, OY0, OX1, OY1 = mm(outline.GetLeft()), mm(outline.GetTop()), mm(outline.GetRight()), mm(outline.GetBottom())
ANTENNA = (166.25, 49.0, 194.75, 59.3)  # matches the ANTENNA rule area (y < 59.0) plus margin
HOLES = [(mm(f.GetPosition().x), mm(f.GetPosition().y)) for f in b.GetFootprints() if f.GetReference().startswith("H")]
vias = []  # placed (x, y)
stubs = []  # (x0, y0, x1, y1, net, layer)


def via_ok(x, y, net, own):
    rv = VIA_D / 2
    if not (OX0 + EDGE_CLR + rv <= x <= OX1 - EDGE_CLR - rv and OY0 + EDGE_CLR + rv <= y <= OY1 - EDGE_CLR - rv):
        return False
    if rect_pt_dist(ANTENNA, x, y) < rv + 0.3:
        return False
    for hx, hy in HOLES:  # standoff / screw head area
        if math.hypot(x - hx, y - hy) < 3.75 + rv:
            return False
    for e in cutouts:
        if rect_pt_dist(e, x, y) < rv + EDGE_CLR:
            return False
    for e in edges:  # LED cut-outs (the outline itself is covered above)
        if e[2] - e[0] < 10 and rect_pt_dist(e, x, y) < rv + EDGE_CLR:
            return False
    for r, n, smd, cu, p in pads:
        if p is own:
            if rect_pt_dist(r, x, y) < rv + 0.05:  # no via in the pad
                return False
            continue
        need = rv + (0.05 if (n == net and not smd) else 0.4 if n in ("/+30V", "/BOOST_SW") else CLR)
        if rect_pt_dist(r, x, y) < need:
            return False
    for vx, vy in vias:
        if math.hypot(vx - x, vy - y) < VIA_D + CLR:
            return False
    for s in stubs:
        if s[4] != net and seg_pt_dist(*s[:4], x, y) < rv + STUB_W / 2 + CLR:
            return False
    return True


def seg_seg_dist(a, b):
    """distance between segments a and b ((x0, y0, x1, y1)); 0 when they cross"""
    def cross(p, q, r):
        return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
    p1, p2, p3, p4 = a[:2], a[2:4], b[:2], b[2:4]
    d1, d2, d3, d4 = cross(p3, p4, p1), cross(p3, p4, p2), cross(p1, p2, p3), cross(p1, p2, p4)
    if d1 * d2 < 0 and d3 * d4 < 0:
        return 0.0
    return min(seg_pt_dist(*a, *p3), seg_pt_dist(*a, *p4), seg_pt_dist(*b, *p1), seg_pt_dist(*b, *p2))


def stub_ok(ax, ay, bx, by, net, own, layer):
    for r, n, smd, cu, p in pads:
        if p is own or n == net or layer not in cu:
            continue
        if seg_rect_dist(ax, ay, bx, by, r) < STUB_W / 2 + CLR:
            return False
    for s in stubs:
        if s[4] != net and s[5] == layer and seg_seg_dist(s[:4], (ax, ay, bx, by)) < STUB_W / 2 + s[6] / 2 + CLR:
            return False
    return True


for t in b.GetTracks():  # copper already on the board (when fanning out into a routed board)
    if t.GetClass() == "PCB_VIA":
        vias.append((mm(t.GetPosition().x), mm(t.GetPosition().y)))
    else:
        stubs.append((mm(t.GetStart().x), mm(t.GetStart().y), mm(t.GetEnd().x), mm(t.GetEnd().y), t.GetNetname(),
                      b.GetLayerName(t.GetLayer()), mm(t.GetWidth())))
ONLY = set(sys.argv[3].split(",")) if len(sys.argv) > 3 and sys.argv[3] else None  # optional: only these footprints
calls = [["load_toolset", {"name": ["pcb_routing", "project"]}]]
missed = []
for r, net, smd, cu, p in pads:
    if net not in NETS or not smd or (ONLY and p.GetParentFootprint().GetReference() not in ONLY):
        continue
    layer = "F.Cu" if "F.Cu" in cu else "B.Cu"
    px, py = (r[0] + r[2]) / 2, (r[1] + r[3]) / 2
    fp = p.GetParentFootprint().GetPosition()
    out = math.atan2(py - mm(fp.y), px - mm(fp.x))  # prefer pointing away from the part
    hw = max(r[2] - r[0], r[3] - r[1]) / 2
    done = False
    for dist in [hw + VIA_D / 2 + 0.25 + 0.15 * k for k in range(12)]:
        for k in range(24):
            a = out + (math.pi / 12) * ((k + 1) // 2) * (1 if k % 2 else -1)
            x, y = px + dist * math.cos(a), py + dist * math.sin(a)
            if via_ok(x, y, net, p) and stub_ok(px, py, x, y, net, p, layer):
                vias.append((x, y))
                stubs.append((px, py, x, y, net, layer, STUB_W))
                calls.append(["route_trace", {"board": BOARD, "net_name": net, "layer": layer, "width": STUB_W,
                                              "x1": round(px, 4), "y1": round(py, 4), "x2": round(x, 4), "y2": round(y, 4)}])
                calls.append(["add_via", {"board": BOARD, "net_name": net, "x": round(x, 4), "y": round(y, 4),
                                          "pad_size": VIA_D, "drill": VIA_DRILL}])
                done = True
                break
        if done:
            break
    if not done:
        missed.append(f"{p.GetParentFootprint().GetReference()} pad {p.GetNumber()} {net}")
calls.append(["save_project", {}])
json.dump(calls, open(sys.argv[2], "w"))
print(f"{len(vias)} vias placed, {len(missed)} pads without a spot: {missed}")
