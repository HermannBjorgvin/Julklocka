"""remove dangling track fragments of the given nets (copy only). usage: deadfrag.py drc.json BOARD OUT NETS"""
import json, sys, pcbnew
d = json.load(open(sys.argv[1])); b = pcbnew.LoadBoard(sys.argv[2]); nets = set(sys.argv[4].split(","))
ids = {i['uuid'] for v in d['violations'] if v['type'] == 'track_dangling' for i in v['items']}
g = []
for t in list(b.GetTracks()):
    if t.m_Uuid.AsString() in ids and t.GetNetname() in nets: g.append(t); b.Remove(t)
print(len(g), "fragments removed"); b.Save(sys.argv[3])
