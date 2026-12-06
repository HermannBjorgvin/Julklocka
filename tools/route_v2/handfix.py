"""small hand-drawn tracks on a copy. usage: handfix.py IN OUT"""
import sys, pcbnew
FM = pcbnew.FromMM; b = pcbnew.LoadBoard(sys.argv[1])
def tr(n, w, L, *pts):
    for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
        t = pcbnew.PCB_TRACK(b); t.SetStart(pcbnew.VECTOR2I(FM(x1), FM(y1))); t.SetEnd(pcbnew.VECTOR2I(FM(x2), FM(y2)))
        t.SetWidth(FM(w)); t.SetLayer(b.GetLayerID(L)); t.SetNet(b.FindNet(n)); b.Add(t)
tr("/LED_CHAIN5", 0.2, "B.Cu", (151.4438, 77.5334), (152.2, 78.29), (152.225, 79.5))  # via -> D6 DIN, clear of the light hole
b.Save(sys.argv[2])
