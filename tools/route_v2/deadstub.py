"""remove dangling vias plus the stub track(s) leading only to them (copy only). usage: deadstub.py drc.json BOARD OUT"""
import json, sys, pcbnew
mm = pcbnew.ToMM
d = json.load(open(sys.argv[1])); b = pcbnew.LoadBoard(sys.argv[2])
bad = {i['uuid'] for v in d['violations'] if v['type'] == 'via_dangling' for i in v['items']}
keep = []
for v in [t for t in b.GetTracks() if t.m_Uuid.AsString() in bad]:
    p = v.GetPosition(); stub = [t for t in b.GetTracks() if t.GetClass() == "PCB_TRACK" and t.GetNetname() == v.GetNetname() and (t.GetStart() == p or t.GetEnd() == p)]
    print("drop via", v.GetNetname(), round(mm(p.x), 2), round(mm(p.y), 2), "+", len(stub), "stub")
    for t in stub + [v]:
        keep.append(t); b.Remove(t)
b.Save(sys.argv[3])
