"""drop SES calls that re-create copper already on the board (protected pre-routes). usage: dedupe.py BOARD in.json out.json"""
import sys, json, pcbnew
b = pcbnew.LoadBoard(sys.argv[1]); mm = pcbnew.ToMM
K = lambda x, y: (round(x, 2), round(y, 2))
segs, vias = set(), set()
for t in b.GetTracks():
    if t.GetClass() == "PCB_VIA": vias.add((t.GetNetname(), K(mm(t.GetPosition().x), mm(t.GetPosition().y))))
    else:
        a, c = K(mm(t.GetStart().x), mm(t.GetStart().y)), K(mm(t.GetEnd().x), mm(t.GetEnd().y))
        segs.add((t.GetNetname(), b.GetLayerName(t.GetLayer()), frozenset((a, c))))
out, drop = [], 0
for c in json.load(open(sys.argv[2])):
    a = c[1]
    if c[0] == "route_trace" and (a["net_name"], a["layer"], frozenset((K(a["x1"], a["y1"]), K(a["x2"], a["y2"])))) in segs: drop += 1; continue
    if c[0] == "add_via" and (a["net_name"], K(a["x"], a["y"])) in vias: drop += 1; continue
    out.append(c)
json.dump(out, open(sys.argv[3], "w")); print("kept", len(out), "dropped", drop)
