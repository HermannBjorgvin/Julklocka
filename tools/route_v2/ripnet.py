"""remove all tracks/vias of nets (copy only). usage: ripnet.py IN OUT NET,NET"""
import sys, pcbnew
b = pcbnew.LoadBoard(sys.argv[1]); nets = set(sys.argv[3].split(",")); g = []
for t in list(b.GetTracks()):
    if t.GetNetname() in nets: g.append(t); b.Remove(t)
print(len(g), "items removed"); b.Save(sys.argv[2])
