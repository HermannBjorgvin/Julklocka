"""Tiny 3-layer maze router (F.Cu / In2.Cu / B.Cu) with rip-up, for the last few connections the autorouter leaves
open. Rasterises every other net's copper (inflated by clearance + half track width), the board edge band, LED
cut-outs, antenna, mounting-hole and MAZE_KEEP keepouts, then runs A* with vias where all three layers are free.
If no clean path exists, other nets' tracks become passable at a high cost; the tracks the path crosses are ripped
up and re-routed point to point afterwards (recursively, a few levels deep).
Works on a scratch copy and writes Konnect calls (delete_trace by UUID, route_trace, add_via).
usage: maze.py BOARD calls.json NET A B [--rip uuid,...] [--then NET:A:B[:WIDTH] ...]   A/B = REF.PAD or x,y,Layer"""
import heapq
import json
import math
import os
import sys
import numpy as np
import pcbnew
from PIL import Image, ImageDraw

BOARD = "/home/hermann/Documents/iv3-clock/hardware/iv3-clock.kicad_pcb"
TW, CLR, VIA_D, VIA_DRILL = 0.2, 0.2, 0.6, 0.3
MARGIN = 0.03  # raster rounding allowance for tracks
HV_NETS = {"/+HV", "/HV_MID", "/HV_PUMP", "/HV_CLAMP"} | {f"/SEG_{c}" for c in ("A", "B", "C", "D", "E", "F", "G", "DP")} | {f"/GRID{i}" for i in range(1, 9)}
RES = float(__import__("os").environ.get("MAZE_RES", "0.05"))  # mm per cell
VIA_MARGIN = float(__import__("os").environ.get("MAZE_VIA_MARGIN", 1.2 * RES))  # PIL fills polygons ~one cell short
LAYERS = os.environ.get("MAZE_LAYERS", "F.Cu,In2.Cu,B.Cu").split(",")  # e.g. B.Cu only for decoupling stubs
LCOST = [float(v) for v in os.environ.get("MAZE_LAYER_COST", ",".join("1" * len(LAYERS))).split(",")]  # per-layer step cost
ANT_Y = float(os.environ.get("MAZE_ANT_Y", "59.3"))  # no copper above this y right of x = 166.25 (WROOM-02 antenna)
VIA_COST, SOFT_COST = 40, 60
DIRS = [(1, 0, 1), (-1, 0, 1), (0, 1, 1), (0, -1, 1), (1, 1, 1.414), (1, -1, 1.414), (-1, 1, 1.414), (-1, -1, 1.414)]
mm, FM = pcbnew.ToMM, pcbnew.FromMM

b = pcbnew.LoadBoard(sys.argv[1])
_bb = b.GetBoardEdgesBoundingBox(); X0, Y0, X1, Y1 = round(mm(_bb.GetLeft())), round(mm(_bb.GetTop())), round(mm(_bb.GetRight())), round(mm(_bb.GetBottom()))
NX, NY = int((X1 - X0) / RES) + 1, int((Y1 - Y0) / RES) + 1
ys, xs = np.mgrid[0:NY, 0:NX]
GX, GY = X0 + xs * RES, Y0 + ys * RES
calls = []
NEW = set()  # UUIDs of tracks added in this run (their board UUIDs differ after Konnect applies them)
FIXED_NETS = {"/GND", "/BOOST_SW", "/VBUS", "/+HV", "/HV_MID", "/HV_PUMP"} | set(filter(None, os.environ.get("MAZE_FIXED", "").split(",")))  # never ripped
POWER_NETS = {"/+5V", "/+3V3"}  # ripped only as a last resort (re-routed at their own width)


def to_px(x, y):
    return (x - X0) / RES, (y - Y0) / RES


def raster(items_polys):
    im = Image.new("1", (NX, NY), 0)
    dr = ImageDraw.Draw(im)
    for sps in items_polys:
        for i in range(sps.OutlineCount()):
            o = sps.Outline(i)
            pts = [to_px(mm(o.CPoint(k).x), mm(o.CPoint(k).y)) for k in range(o.PointCount())]
            if len(pts) > 2:
                dr.polygon(pts, fill=1)
    return np.array(im, dtype=bool)


def poly(item, lid, infl):
    sps = pcbnew.SHAPE_POLY_SET()
    item.TransformShapeToPolygon(sps, lid, infl, FM(0.005), pcbnew.ERROR_OUTSIDE)
    return sps


def static_mask():
    """edge band, LED cut-outs, mounting holes, antenna (all layers); MAZE_KEEP boxes (per layer)"""
    e = 0.5 + TW / 2
    m = np.zeros((NY, NX), bool)
    for f in b.GetFootprints():  # a footprint's Edge.Cuts (LED light hole): mask the whole box, inside included
        bbs = [g.GetBoundingBox() for g in f.GraphicalItems() if g.GetLayerName() == "Edge.Cuts"]
        if bbs:
            l, t = min(mm(q.GetLeft()) for q in bbs), min(mm(q.GetTop()) for q in bbs)
            r, u = max(mm(q.GetRight()) for q in bbs), max(mm(q.GetBottom()) for q in bbs)
            m |= (GX > l - e) & (GX < r + e) & (GY > t - e) & (GY < u + e)
    for d in b.GetDrawings():
        if d.GetLayerName() == "Edge.Cuts":
            bb = d.GetBoundingBox()
            if mm(bb.GetWidth()) < 10 and mm(bb.GetHeight()) < 10:
                m |= (GX > mm(bb.GetLeft()) - e) & (GX < mm(bb.GetRight()) + e) & (GY > mm(bb.GetTop()) - e) & (GY < mm(bb.GetBottom()) + e)
    ob = b.GetBoardEdgesBoundingBox()
    m |= (GX < mm(ob.GetLeft()) + e) | (GX > mm(ob.GetRight()) - e) | (GY < mm(ob.GetTop()) + e) | (GY > mm(ob.GetBottom()) - e)
    for f in b.GetFootprints():
        if f.GetReference().startswith("H"):
            m |= np.hypot(GX - mm(f.GetPosition().x), GY - mm(f.GetPosition().y)) < 3.75 + TW / 2
    ant = (GX > 166.25 - TW / 2) & (GY < ANT_Y + TW / 2)  # the planes are cut out to y = 59.0 here as well
    for box in filter(None, os.environ.get("MAZE_KEEP", "").split(";")):  # extra keepouts: x0,y0,x1,y1,Layer|Layer
        x0, y0, x1, y1, ls = box.split(",")
        k = (GX > float(x0) - TW / 2) & (GX < float(x1) + TW / 2) & (GY > float(y0) - TW / 2) & (GY < float(y1) + TW / 2)
        for L in ls.split("|"):
            if L in LAYERS:
                KEEP[LAYERS.index(L)] |= k
    return m, ant


KEEP = np.zeros((len(LAYERS), NY, NX), bool)
STATIC, ANT = static_mask()


def grids(net, soft):
    """hard[l], soft_owner[l] (index into tracks list, -1 = none)"""
    hv = net in HV_NETS

    def infl(item, lid):  # the larger of the two nets' clearances (HV = 0.25), plus a raster margin
        c = max(CLR, item.GetOwnClearance(lid), 0.25 * FM(1) if hv else 0)
        c = c if c > 1 else FM(c)
        return int(c + FM(TW / 2 + MARGIN))
    hard, owner, tracks = [], [], [t for t in b.GetTracks() if t.GetNetname() != net and t.GetClass() == "PCB_TRACK"]
    for L in LAYERS:
        lid = b.GetLayerID(L)
        h = raster([poly(p, lid, infl(p, lid)) for f in b.GetFootprints() for p in f.Pads() if p.GetNetname() != net and p.IsOnLayer(lid)]
                   + [poly(v, lid, infl(v, lid)) for v in b.GetTracks() if v.GetClass() == "PCB_VIA" and v.GetNetname() != net])
        h |= STATIC | ANT | KEEP[LAYERS.index(L)]
        im = Image.new("I", (NX, NY), 0)
        dr = ImageDraw.Draw(im)
        for k, t in enumerate(tracks):
            if t.IsOnLayer(lid):
                sps = poly(t, lid, infl(t, lid))
                for i in range(sps.OutlineCount()):
                    ol = sps.Outline(i)
                    dr.polygon([to_px(mm(ol.CPoint(q).x), mm(ol.CPoint(q).y)) for q in range(ol.PointCount())], fill=k + 1)
        o = np.array(im, dtype=np.int32) - 1
        keep = [k for k, t in enumerate(tracks) if t.m_Uuid.AsString() in NEW or t.GetNetname() in FIXED_NETS]
        if keep:  # our own fresh copper and power nets are never ripped up
            h |= np.isin(o, keep)
            o[np.isin(o, keep)] = -1
        if not soft:
            h |= o >= 0
            o[:] = -1
        else:
            o[h] = -1
        hard.append(h)
        owner.append(o)
    return np.stack(hard), np.stack(owner), tracks


def HOLES():
    out = [(mm(v.GetPosition().x), mm(v.GetPosition().y), mm(v.GetDrillValue()) / 2) for v in b.GetTracks() if v.GetClass() == "PCB_VIA"]
    for f in b.GetFootprints():
        for p in f.Pads():
            if p.HasHole():
                out.append((mm(p.GetPosition().x), mm(p.GetPosition().y), mm(max(p.GetDrillSize().x, p.GetDrillSize().y)) / 2))
    return out


def open_end(hard, end, net):
    """make the endpoint enterable: own pad area, or a disc at a point"""
    if isinstance(end, pcbnew.PAD):
        for li, L in enumerate(LAYERS):
            lid = b.GetLayerID(L)
            if end.IsOnLayer(lid):
                sps = pcbnew.SHAPE_POLY_SET()
                end.TransformShapeToPolygon(sps, lid, 0, FM(0.005), pcbnew.ERROR_INSIDE)
                hard[li][raster([sps])] = False
        x, y = mm(end.GetPosition().x), mm(end.GetPosition().y)
        lays = [li for li, L in enumerate(LAYERS) if end.IsOnLayer(b.GetLayerID(L))]
    else:
        x, y, L = end
        lays = [LAYERS.index(L)]
        if any(v.GetClass() == "PCB_VIA" and v.GetNetname() == net and abs(mm(v.GetPosition().x) - x) < 0.05
               and abs(mm(v.GetPosition().y) - y) < 0.05 for v in b.GetTracks()):
            lays = list(range(len(LAYERS)))  # an existing via: reach it on any layer, no second via next to it
        for li in lays:
            hard[li][np.hypot(GX - x, GY - y) < 0.15] = False
    return x, y, lays


def clear_line(m, a, c):
    """every cell on the straight line a -> c (same layer) is free in mask m"""
    n = max(abs(c[1] - a[1]), abs(c[2] - a[2])) * 2 + 1
    for i in range(n + 1):
        x = round(a[1] + (c[1] - a[1]) * i / n)
        y = round(a[2] + (c[2] - a[2]) * i / n)
        if m[y, x]:
            return False
    return True


def smooth(path, hard):
    """string-pull each same-layer run: jump to the farthest point visible in a straight line, but keep
    soft-crossing cells as they were (the rip-up list is computed from the result)"""
    out, i = [path[0]], 0
    while i < len(path) - 1:
        j = i + 1
        if path[j][0] == path[i][0]:
            k = j
            while k + 1 < len(path) and path[k + 1][0] == path[i][0]:
                k += 1
            for j2 in range(k, i, -1):
                if clear_line(hard[path[i][0]], path[i], path[j2]):
                    j = j2
                    break
        out.append(path[j])
        i = j
    return out


def astar(net, A, B, soft):
    hard, owner, tracks = grids(net, soft)
    cost_of = np.array([SOFT_COST * (5 if t.GetNetname() in POWER_NETS else 1) for t in tracks] + [0])
    anyb = hard.any(axis=0) | (owner >= 0).any(axis=0)  # before the endpoints are opened: no via inside a pad's keep-out
    ax, ay, la = open_end(hard, A, net)
    bx, by, lb = open_end(hard, B, net)
    k = int(math.ceil((VIA_D / 2 - TW / 2 + VIA_MARGIN) / RES))
    via_ok = ~anyb.copy()
    for hx, hy, hr in HOLES():  # hole-to-hole (any net, the via's own net included)
        via_ok &= np.hypot(GX - hx, GY - hy) >= hr + VIA_DRILL / 2 + 0.25 + MARGIN
    for dy in range(-k, k + 1):
        for dx in range(-k, k + 1):
            if dx * dx + dy * dy <= k * k:
                via_ok &= ~np.roll(np.roll(anyb, dy, 0), dx, 1)
    if "MAZE_PROBE" in __import__("os").environ:
        px, py = (int(round((float(v) - o) / RES)) for v, o in zip(__import__("os").environ["MAZE_PROBE"].split(","), (X0, Y0)))
        hh = hard[2]; ys_, xs_ = np.nonzero(hh[py - 40:py + 41, px - 40:px + 41])
        dd = np.hypot(ys_ - 40, xs_ - 40) * RES
        print("nearest hard B.Cu", dd.min() if len(dd) else None, "k", k, "TW", TW)
        print("probe", net, soft, "via_ok", via_ok[py, px], "hard", hard[:, py, px], "owner", owner[:, py, px], "anyb", anyb[py, px])
    sx, sy = int(round((ax - X0) / RES)), int(round((ay - Y0) / RES))
    tx, ty = int(round((bx - X0) / RES)), int(round((by - Y0) / RES))
    goals = {(li, tx, ty) for li in lb}  # states carry the last direction (turn penalty), goal test ignores it
    hfun = lambda x, y: math.hypot(x - tx, y - ty)
    dist, prev, pq = {}, {}, []
    for li in la:
        dist[(li, sx, sy)] = 0
        heapq.heappush(pq, (hfun(sx, sy), 0, (li, sx, sy)))
    found = None
    while pq:
        f, g, n = heapq.heappop(pq)
        if g > dist.get(n, 1e18):
            continue
        if n in goals:
            found = n
            break
        li, x, y = n
        nb = [((li, x + dx, y + dy), c * LCOST[li]) for dx, dy, c in DIRS]
        if via_ok[y, x]:
            nb += [((lj, x, y), VIA_COST) for lj in range(len(LAYERS)) if lj != li]
        for m, c in nb:
            lj, mx, my = m
            if not (0 <= mx < NX and 0 <= my < NY) or hard[lj, my, mx]:
                continue
            if lj == li and abs(mx - x) + abs(my - y) == 2 and (hard[li, y, mx] or hard[li, my, x]):
                continue  # no corner cutting on diagonals
            if owner[lj, my, mx] >= 0:
                c += cost_of[owner[lj, my, mx]]
            ng = g + c
            if ng < dist.get(m, 1e18):
                dist[m] = ng
                prev[m] = n
                heapq.heappush(pq, (ng + hfun(mx, my), ng, m))
    if not found:
        if soft:
            rgb = np.zeros((NY, NX * 3 + 20, 3), np.uint8) + 255
            for li in range(len(LAYERS)):
                sl = rgb[:, li * (NX + 10): li * (NX + 10) + NX]
                sl[owner[li] >= 0] = (200, 200, 120)
                sl[hard[li]] = (90, 90, 90)
            for (li, x, y) in dist:
                rgb[y, li * (NX + 10) + x] = (0, 160, 255)
            for li, x, y in goals | {(l, sx, sy) for l in la}:
                rgb[max(0, y - 6):y + 7, li * (NX + 10) + x - 6: li * (NX + 10) + x + 7] = (255, 0, 0)
            Image.fromarray(rgb).save("maze_fail.png")
        return None
    path = [found]
    while path[-1] in prev:
        path.append(prev[path[-1]])
    path.reverse()
    ks = sorted({int(owner[li, y, x]) for li, x, y in path if owner[li, y, x] >= 0})
    crossed = [tracks[k] for k in ks]
    path = smooth(path, hard | ((owner >= 0) & ~np.isin(owner, ks)))
    return path, (ax, ay), (bx, by), crossed


def emit(net, path, a, bb):
    """add the path to the in-memory board and to the call list"""
    N = b.GetNetsByName()
    segs, i = [], 0
    while i < len(path) - 1:
        li, x, y = path[i]
        if path[i + 1][0] != li:
            vx, vy = round(X0 + x * RES, 3), round(Y0 + y * RES, 3)
            v = pcbnew.PCB_VIA(b); v.SetPosition(pcbnew.VECTOR2I(FM(vx), FM(vy))); v.SetWidth(FM(VIA_D)); v.SetDrill(FM(VIA_DRILL))
            v.SetNet(N[net]); b.Add(v)
            calls.append(["add_via", {"board": BOARD, "net_name": net, "x": vx, "y": vy, "pad_size": VIA_D, "drill": VIA_DRILL}])
            i += 1
            continue
        d = (path[i + 1][1] - x, path[i + 1][2] - y)
        j = i + 1
        while j + 1 < len(path) and path[j + 1][0] == li and (path[j + 1][1] - path[j][1], path[j + 1][2] - path[j][2]) == d:
            j += 1
        segs.append([LAYERS[li], X0 + x * RES, Y0 + y * RES, X0 + path[j][1] * RES, Y0 + path[j][2] * RES])
        i = j
    segs[0][1:3] = a
    segs[-1][3:5] = bb
    for L, x1, y1, x2, y2 in segs:
        x1, y1, x2, y2 = (round(v, 3) for v in (x1, y1, x2, y2))
        if (x1, y1) == (x2, y2):
            continue
        t = pcbnew.PCB_TRACK(b); t.SetStart(pcbnew.VECTOR2I(FM(x1), FM(y1))); t.SetEnd(pcbnew.VECTOR2I(FM(x2), FM(y2)))
        t.SetWidth(FM(TW)); t.SetLayer(b.GetLayerID(L)); t.SetNet(N[net]); b.Add(t)
        NEW.add(t.m_Uuid.AsString())
        calls.append(["route_trace", {"board": BOARD, "net_name": net, "layer": L, "width": TW, "x1": x1, "y1": y1, "x2": x2, "y2": y2}])
    return len(segs)


def trace_run(t):
    """same-net, same-layer tracks chained to t up to the first pad, via or branch at each end"""
    net, lid = t.GetNetname(), t.GetLayer()
    key = lambda p: (round(mm(p.x), 3), round(mm(p.y), 3))
    segs = [u for u in b.GetTracks() if u.GetClass() == "PCB_TRACK" and u.GetNetname() == net and u.GetLayer() == lid]
    at = {}
    for u in segs:
        for p in (u.GetStart(), u.GetEnd()):
            at.setdefault(key(p), []).append(u)
    anchors = {key(v.GetPosition()) for v in b.GetTracks() if v.GetClass() == "PCB_VIA" and v.GetNetname() == net}
    anchors |= {key(p.GetPosition()) for f in b.GetFootprints() for p in f.Pads() if p.GetNetname() == net}

    def anchor(pt):
        return pt in anchors or len(at.get(pt, [])) != 2 or any(
            abs(pt[0] - q[0]) < 0.3 and abs(pt[1] - q[1]) < 0.3 for q in anchors)

    run, ends = [t], []
    for start in (key(t.GetStart()), key(t.GetEnd())):
        cur, pt = t, start
        while not anchor(pt):
            nxt = [u for u in at[pt] if u is not cur and u not in run]
            if not nxt:
                break
            cur = nxt[0]
            run.append(cur)
            s0, e0 = key(cur.GetStart()), key(cur.GetEnd())
            pt = e0 if s0 == pt else s0
        ends.append((pt[0], pt[1], b.GetLayerName(lid)))
    return run, ends


def connect(net, A, B, depth=0, width=0.2):
    global TW
    TW = width
    r = astar(net, A, B, soft=False)
    if r is None and depth < 3 and not os.environ.get("MAZE_NORIP"):  # MAZE_NORIP: clean paths only, never rip others
        r = astar(net, A, B, soft=True)
    if r is None and depth == 0:  # skip it, keep the rest (a ripped net that can't be put back is still fatal)
        print(f"{net}: no path even with rip-up, SKIPPED")
        return
    if r is None and os.environ.get("MAZE_LENIENT"):  # keep going; the gap shows up as unconnected in DRC
        print(f"{net}: ripped net could not be put back, LOST")
        return
    if r is None:
        sys.exit(f"{net}: no path even with rip-up")
    path, a, bb, crossed = r
    ripped, seen = [], set()
    for t in crossed:  # rip the whole run (pad / via / junction to pad / via / junction), remember its two anchors
        if t.m_Uuid.AsString() in seen:
            continue
        run, ends = trace_run(t)
        for u in run:
            seen.add(u.m_Uuid.AsString())
            calls.append(["delete_trace", {"board": BOARD, "uuid": u.m_Uuid.AsString()}])
            b.Remove(u)
            GONE.append(u)
        ripped.append((t.GetNetname(), ends[0], ends[1], round(mm(t.GetWidth()), 3)))
    n = emit(net, path, a, bb)
    print("  " * depth + f"{net}: {n} segments, ripped {len(ripped)} ({', '.join(sorted({r[0] for r in ripped}))})")
    for rn, ra, rb, rw in ripped:  # filament feeds carry 30 mA: 0.3 mm is plenty when they have to make way
        connect(rn, ra, rb, depth + 1, min(rw, 0.3) if rn.startswith("/FIL") else rw)


def end(s):
    if "." in s and "," not in s:
        ref, num = s.split(".")
        return next(p for f in b.GetFootprints() if f.GetReference() == ref for p in f.Pads() if p.GetNumber() == num)
    x, y, L = s.split(",")
    return float(x), float(y), L


SPECS = [sys.argv[3:6]] + ([a.split(":") for a in sys.argv[sys.argv.index("--then") + 1:]] if "--then" in sys.argv else [])
SPECS = [(sp[0], end(sp[1]), end(sp[2]), float(sp[3]) if len(sp) > 3 else 0.2) for sp in SPECS]  # resolve pads first; optional width
GONE = []  # keep removed items alive (pcbnew/SWIG ownership)
if "--rip" in sys.argv:  # remove these items first (UUID prefixes), e.g. a via sitting in a pad's escape
    pre = sys.argv[sys.argv.index("--rip") + 1].split(",")
    for t in list(b.GetTracks()):
        if any(t.m_Uuid.AsString().startswith(p) for p in pre):
            calls.append(["delete_trace", {"board": BOARD, "uuid": t.m_Uuid.AsString()}])
            b.Remove(t)
            GONE.append(t)
for n, a, c, w in SPECS:
    connect(n, a, c, width=w)
json.dump(calls, open(sys.argv[2], "w"))
b.Save(sys.argv[2].replace(".json", ".kicad_pcb"))
print(len(calls), "calls")
