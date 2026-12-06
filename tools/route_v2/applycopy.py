import json, sys, pcbnew
b = pcbnew.LoadBoard(sys.argv[1]); N = b.GetNetsByName(); F = pcbnew.FromMM; gone = []
for k, a in json.load(open(sys.argv[2])):
    if k == "delete_trace":
        for t in list(b.GetTracks()):
            if t.m_Uuid.AsString() == a["uuid"]: b.Remove(t); gone.append(t)
    elif k == "route_trace":
        t = pcbnew.PCB_TRACK(b); t.SetStart(pcbnew.VECTOR2I(F(a["x1"]), F(a["y1"]))); t.SetEnd(pcbnew.VECTOR2I(F(a["x2"]), F(a["y2"])))
        t.SetWidth(F(a["width"])); t.SetLayer(b.GetLayerID(a["layer"])); t.SetNet(N[a["net_name"]]); b.Add(t)
    elif k == "add_via":
        v = pcbnew.PCB_VIA(b); v.SetPosition(pcbnew.VECTOR2I(F(a["x"]), F(a["y"]))); v.SetWidth(F(a["pad_size"])); v.SetDrill(F(a["drill"])); v.SetNet(N[a["net_name"]]); b.Add(v)
b.Save(sys.argv[3])
