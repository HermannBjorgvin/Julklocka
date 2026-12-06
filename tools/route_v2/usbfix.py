"""clean USB-C escape on a copy (pcbnew edits on scratch only). usage: usbfix.py IN OUT"""
import sys, pcbnew
mm, FM = pcbnew.ToMM, pcbnew.FromMM
b = pcbnew.LoadBoard(sys.argv[1])
near = lambda p, x, y: abs(mm(p.x) - x) < 0.03 and abs(mm(p.y) - y) < 0.03
DROP_VIA = [("/GND", 138.95, 58.39), ("/GND", 139.89, 58.66), ("/GND", 146.11, 58.66), ("/GND", 140.6, 59.05), ("/GND", 145.4, 59.05)]
DROP_TRK = {"/USB_DN": [(143.25, 57.395), (143.293, 57.352), (143.293, 56.879), (143.318, 56.854)], "/VBUS": [(140.55, 57.395)]}
gone = []
for t in list(b.GetTracks()):
    n = t.GetNetname()
    if t.GetClass() == "PCB_VIA":
        p = t.GetPosition()
        if any(n == dn and abs(mm(p.x) - x) < 0.06 and abs(mm(p.y) - y) < 0.06 for dn, x, y in DROP_VIA):
            vp = p; gone.append(t); b.Remove(t)
            for u in list(b.GetTracks()):  # its stub
                if u.GetClass() == "PCB_TRACK" and u.GetNetname() == n and (u.GetStart() == vp or u.GetEnd() == vp):
                    gone.append(u); b.Remove(u)
    elif n in DROP_TRK and any(near(t.GetStart(), x, y) or near(t.GetEnd(), x, y) for x, y in DROP_TRK[n]):
        gone.append(t); b.Remove(t)
print(len(gone), "removed")
net = lambda n: b.FindNet(n)
def tr(n, w, L, *pts):
    for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
        t = pcbnew.PCB_TRACK(b); t.SetStart(pcbnew.VECTOR2I(FM(x1), FM(y1))); t.SetEnd(pcbnew.VECTOR2I(FM(x2), FM(y2)))
        t.SetWidth(FM(w)); t.SetLayer(b.GetLayerID(L)); t.SetNet(net(n)); b.Add(t)
def via(n, x, y):
    v = pcbnew.PCB_VIA(b); v.SetPosition(pcbnew.VECTOR2I(FM(x), FM(y))); v.SetWidth(FM(0.6)); v.SetDrill(FM(0.3)); v.SetNet(net(n)); b.Add(v)
# ground pins straight to the shell tabs (shell is grounded through its plated tabs)
tr("/GND", 0.3, "B.Cu", (139.75, 57.2), (138.68, 57.2)); tr("/GND", 0.3, "B.Cu", (146.25, 57.2), (147.32, 57.2))
# CC pull-down grounds to the J1 ground pins
tr("/GND", 0.25, "B.Cu", (140.6, 60.08), (139.75, 59.23), (139.75, 57.6)); tr("/GND", 0.25, "B.Cu", (145.4, 60.08), (146.25, 59.23), (146.25, 57.6))
# VBUS: a via beside each VBUS pin, joined on F.Cu and run to the TVS (D10) / fuse
via("/VBUS", 141.0, 58.9); via("/VBUS", 145.6, 58.85)
tr("/VBUS", 0.4, "B.Cu", (140.55, 57.8), (141.0, 58.9)); tr("/VBUS", 0.4, "B.Cu", (145.45, 57.8), (145.6, 58.85))
tr("/VBUS", 0.4, "F.Cu", (145.6, 58.85), (145.2, 58.45), (141.45, 58.45), (141.0, 58.9))
tr("/VBUS", 0.4, "F.Cu", (141.0, 58.9), (140.7, 58.6), (135.75, 58.6), (135.3, 59.05))  # to the existing via beside D10
# USB D-: the two DN pins joined above the pads
tr("/USB_DN", 0.2, "B.Cu", (143.25, 57.395), (143.25, 56.358))
b.Save(sys.argv[2])
