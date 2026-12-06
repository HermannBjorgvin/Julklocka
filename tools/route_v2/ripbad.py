"""drop SES calls for tracks flagged in DRC (clearance) and a co-located duplicate via. usage: ripbad.py BOARD drc.json in.json out.json"""
import sys, json, pcbnew
b = pcbnew.LoadBoard(sys.argv[1]); mm = pcbnew.ToMM
d = json.load(open(sys.argv[2])); calls = json.load(open(sys.argv[3]))
bad = set(); vias = []
for v in d["violations"]:
    if v["type"] in ("clearance",):
        for i in v["items"]: bad.add(i["uuid"])
    if v["type"] == "holes_co_located": vias.append((v["items"][0]["pos"]["x"], v["items"][0]["pos"]["y"]))
segs = []
for t in b.GetTracks():
    if t.m_Uuid.AsString() in bad and t.GetClass() == "PCB_TRACK":
        segs.append((t.GetNetname(), round(mm(t.GetStart().x), 3), round(mm(t.GetStart().y), 3), round(mm(t.GetEnd().x), 3), round(mm(t.GetEnd().y), 3)))
def hit(c):
    a = c[1]
    if c[0] == "route_trace":
        for n, x1, y1, x2, y2 in segs:
            if a["net_name"] == n and ({(round(a["x1"], 1), round(a["y1"], 1)), (round(a["x2"], 1), round(a["y2"], 1))} == {(round(x1, 1), round(y1, 1)), (round(x2, 1), round(y2, 1))}):
                return True
    if c[0] == "add_via":
        return any(abs(a["x"] - x) < 0.05 and abs(a["y"] - y) < 0.05 for x, y in vias)
    return False
out = [c for c in calls if not hit(c)]
print(len(segs), "bad segs,", len(calls) - len(out), "calls dropped:", [ (c[1].get("net_name")) for c in calls if hit(c)])
json.dump(out, open(sys.argv[4], "w"))
