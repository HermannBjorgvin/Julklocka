"""remove tracks/vias of the given nets that appear in DRC violations (copy only). usage: ripdrc.py drc.json BOARD OUT NET,NET"""
import json, sys, pcbnew
d = json.load(open(sys.argv[1])); b = pcbnew.LoadBoard(sys.argv[2]); nets = set(sys.argv[4].split(","))
ids = {i['uuid'] for v in d['violations'] if v['type'] in ('clearance', 'copper_edge_clearance', 'shorting_items') for i in v['items']}
gone = []
for t in list(b.GetTracks()):
    if t.m_Uuid.AsString() in ids and t.GetNetname() in nets:
        gone.append(t); b.Remove(t); print("rip", t.GetClass(), t.GetNetname(), b.GetLayerName(t.GetLayer()))
b.Save(sys.argv[3])
