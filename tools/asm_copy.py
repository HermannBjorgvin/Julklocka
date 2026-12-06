"""Temporary board copy for the assembly drawing: every part gets one F.Fab label, placed where it covers no pad, outline
or polarity mark (in the part's middle if that is free, else just beside it); silkscreen refs/values are hidden, the
tube rings, holes, fiducials and the antenna cut-out get no label, and a title goes under the board.
usage: asm_copy.py IN.kicad_pcb OUT.kicad_pcb  (the real board is only read)"""
import sys, pcbnew
import numpy as np

b = pcbnew.LoadBoard(sys.argv[1]); mm, F = pcbnew.ToMM, pcbnew.FromMM
PX = 20  # raster resolution, px per mm
bb = b.GetBoardEdgesBoundingBox()
X0, Y0 = mm(bb.GetLeft()) - 5, mm(bb.GetTop()) - 5
busy = np.zeros((int((mm(bb.GetHeight()) + 10) * PX), int((mm(bb.GetWidth()) + 10) * PX)), bool)

def mark(item, layer, grow):
    """rasterise the item's outline into busy (scanline fill)"""
    s = pcbnew.SHAPE_POLY_SET(); item.TransformShapeToPolygon(s, layer, F(grow), F(0.02), pcbnew.ERROR_OUTSIDE)
    for i in range(s.OutlineCount()):
        ol = s.Outline(i); pts = np.array([[mm(ol.CPoint(k).x), mm(ol.CPoint(k).y)] for k in range(ol.PointCount())])
        if len(pts) < 3: continue
        r0, r1 = int((pts[:, 1].min() - Y0) * PX), int((pts[:, 1].max() - Y0) * PX) + 1
        for r in range(max(r0, 0), min(r1, busy.shape[0])):
            y = Y0 + (r + 0.5) / PX; xs = []
            for (xa, ya), (xb, yb) in zip(pts, np.roll(pts, -1, 0)):
                if (ya <= y) != (yb <= y): xs.append(xa + (y - ya) * (xb - xa) / (yb - ya))
            xs.sort()
            for xa, xb in zip(xs[::2], xs[1::2]):
                busy[r, max(int((xa - X0) * PX), 0):max(int((xb - X0) * PX) + 1, 0)] = True

def box(px, py, w, h):
    return int((py - h / 2 - Y0) * PX), int((py + h / 2 - Y0) * PX) + 1, int((px - w / 2 - X0) * PX), int((px + w / 2 - X0) * PX) + 1

def cost(px, py, w, h):
    r0, r1, c0, c1 = box(px, py, w, h)
    if c0 < 0 or r0 < 0 or c1 > busy.shape[1] or r1 > busy.shape[0]: return 10 ** 9
    return int(busy[r0:r1, c0:c1].sum())

# obstacles: every pad, every fab/silkscreen line and mark, the board edge
for f in b.GetFootprints():
    for p in f.Pads(): mark(p, pcbnew.F_Cu if p.IsOnLayer(pcbnew.F_Cu) else pcbnew.B_Cu, 0.1)
    for g in f.GraphicalItems():
        if g.GetClass() != "PCB_TEXT" and g.GetLayer() in (pcbnew.F_Fab, pcbnew.F_SilkS): mark(g, g.GetLayer(), 0.08)
for g in b.GetDrawings():
    if g.GetLayer() not in (pcbnew.F_SilkS, pcbnew.Edge_Cuts): continue
    if g.GetClass() == "PCB_TEXT":  # the button names
        r = g.GetBoundingBox(); r0, r1, c0, c1 = box(mm(r.GetCenter().x), mm(r.GetCenter().y), mm(r.GetWidth()) + 0.2, mm(r.GetHeight()) + 0.2)
        busy[max(r0, 0):r1, max(c0, 0):c1] = True
    else:
        mark(g, g.GetLayer(), 0.08)

parts = []
for f in list(b.GetFootprints()):
    ref = f.GetReference()
    for fld in (f.Reference(), f.Value()): fld.SetLayer(pcbnew.User_9)  # not plotted
    for t in f.GraphicalItems():
        if t.GetClass() == "PCB_TEXT" and t.GetLayer() in (pcbnew.F_Fab, pcbnew.F_SilkS): t.SetLayer(pcbnew.User_9)
    if f.GetValue().startswith("DNP"): f.SetDNP(True)  # crossed out on the drawing (see make_fab.sh)
    if ref.startswith(("N", "H", "CUT", "FID")): continue
    crt = f.GetCourtyard(pcbnew.F_CrtYd)
    cb = crt.BBox() if crt.OutlineCount() else f.GetBoundingBox(False)
    parts.append((mm(cb.GetWidth()) * mm(cb.GetHeight()), f, cb))

# big parts first, so they get their middle; small ones then find room next to themselves. Per size, the first free
# spot wins (middle, right, left, above, below, corners); if none is free, the least covered one at the smallest size
for _, f, cb in sorted(parts, key=lambda p: -p[0]):
    ref = f.GetReference()
    x0, y0, x1, y1 = mm(cb.GetLeft()), mm(cb.GetTop()), mm(cb.GetRight()), mm(cb.GetBottom())
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    best = None
    for size in ((1.6, 1.2, 0.8, 0.6) if min(x1 - x0, y1 - y0) > 4 else (0.6,)):
        n = len(ref) + (4 if f.GetValue().startswith("DNP") else 0)  # "C27 DNP": not fitted
        w, h, g = n * size * 0.78 + 0.1, size * 1.05 + 0.1, 0.12  # stroke font: ~0.78 em per glyph
        cands = [(cx, cy, 0), (x1 + g + w / 2, cy, 0), (x0 - g - w / 2, cy, 0), (cx, y0 - g - h / 2, 0),
                 (cx, y1 + g + h / 2, 0), (x1 + g + w / 2, y0 - g - h / 2, 0), (x0 - g - w / 2, y0 - g - h / 2, 0),
                 (x1 + g + w / 2, y1 + g + h / 2, 0), (x0 - g - w / 2, y1 + g + h / 2, 0),
                 # turned 90 degrees, for rows of small upright parts with no room for a flat label
                 (cx, y1 + g + w / 2, 90), (cx, y0 - g - w / 2, 90), (x1 + g + h / 2, cy, 90), (x0 - g - h / 2, cy, 90)]
        for px, py, rot in cands:
            bw, bh = (h, w) if rot else (w, h)
            c = cost(px, py, bw, bh)
            if best is None or c < best[0]: best = (c, px, py, size, bw, bh, rot)
            if c == 0: break
        if best[0] == 0: break
    c, px, py, size, w, h, rot = best
    t = pcbnew.PCB_TEXT(f); t.SetText(f"{ref} DNP" if f.GetValue().startswith("DNP") else ref); t.SetLayer(pcbnew.F_Fab)
    t.SetTextSize(pcbnew.VECTOR2I(F(size), F(size))); t.SetTextThickness(F(size * 0.15))
    t.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_CENTER); t.SetVertJustify(pcbnew.GR_TEXT_V_ALIGN_CENTER)
    t.SetPosition(pcbnew.VECTOR2I(F(px), F(py))); t.SetTextAngleDegrees(rot)
    f.Add(t)
    r0, r1, c0, c1 = box(px, py, w + 0.3, h + 0.3)  # keep the next label a little away
    busy[max(r0, 0):r1, max(c0, 0):c1] = True
    if c: print(f"asm_copy: {ref} label covers {c / PX / PX:.2f} mm2 of other marks", file=sys.stderr)

t = pcbnew.PCB_TEXT(b); t.SetLayer(pcbnew.F_Fab)
t.SetText("IV-3A clock v5, top side, seen from the top")
t.SetTextSize(pcbnew.VECTOR2I(F(1.5), F(1.5))); t.SetTextThickness(F(0.22))
t.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_LEFT); t.SetVertJustify(pcbnew.GR_TEXT_V_ALIGN_TOP)
t.SetPosition(pcbnew.VECTOR2I(bb.GetLeft(), bb.GetBottom() + F(2.0)))
b.Add(t)
b.Save(sys.argv[2])
