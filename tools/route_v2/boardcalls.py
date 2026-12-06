"""every track and via on a finished copy -> Konnect calls for the real (track-free) board. usage: boardcalls.py BOARD out.json"""
import json, sys, pcbnew
mm = pcbnew.ToMM; B = "/home/hermann/Documents/iv3-clock/hardware/iv3-clock.kicad_pcb"
b = pcbnew.LoadBoard(sys.argv[1]); calls = [["load_toolset", {"name": ["pcb_routing", "project"]}]]
r = lambda v: round(mm(v), 4)
for t in b.GetTracks():
    if t.GetClass() == "PCB_VIA":
        calls.append(["add_via", {"board": B, "net_name": t.GetNetname(), "x": r(t.GetPosition().x), "y": r(t.GetPosition().y),
                                  "pad_size": r(t.GetWidth(pcbnew.F_Cu)), "drill": r(t.GetDrillValue())}])
    elif t.GetClass() == "PCB_TRACK":
        calls.append(["route_trace", {"board": B, "net_name": t.GetNetname(), "layer": b.GetLayerName(t.GetLayer()), "width": r(t.GetWidth()),
                                      "x1": r(t.GetStart().x), "y1": r(t.GetStart().y), "x2": r(t.GetEnd().x), "y2": r(t.GetEnd().y)}])
    else:
        sys.exit(f"unhandled {t.GetClass()}")
calls.append(["save_project", {}])
json.dump(calls, open(sys.argv[2], "w")); print(len(calls) - 2, "items")
