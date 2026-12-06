"""Turn a Freerouting .ses session into Konnect MCP calls (route_trace / add_via) so the board is only
ever modified through Konnect.  usage: ses_apply.py route/iv3-clock.ses > calls.json"""
import json, re, sys

BOARD = "/home/hermann/Documents/iv3-clock/hardware/iv3-clock.kicad_pcb"


def parse(text):
    toks = re.findall(r'"[^"]*"|\(|\)|[^\s()]+', text)
    stack, cur = [], []
    for t in toks:
        if t == "(":
            stack.append(cur); cur = []
        elif t == ")":
            done = cur; cur = stack.pop(); cur.append(done)
        else:
            cur.append(t.strip('"'))
    return cur[0]


def find(node, key):
    for c in node:
        if isinstance(c, list) and c and c[0] == key:
            yield c


def main(path):
    ses = parse(open(path).read())
    routes = next(find(ses, "routes"))
    res = next(find(routes, "resolution"))
    unit, per = res[1], float(res[2])
    scale = {"um": 1e-3, "mil": 0.0254, "mm": 1.0, "inch": 25.4}[unit] / per  # file units -> mm
    vias = {}
    lib = next(find(routes, "library_out"), [])
    for ps in find(lib, "padstack"):
        m = re.search(r"_(\d+):(\d+)_um", ps[1])
        if m: vias[ps[1]] = (int(m[1]) / 1000, int(m[2]) / 1000)
    calls = [["load_toolset", {"name": ["pcb_routing", "project"]}]]
    nseg = nvia = 0
    for net in find(next(find(routes, "network_out")), "net"):
        name = net[1]
        for w in find(net, "wire"):
            p = next(find(w, "path"))
            layer, width = p[1], float(p[2]) * scale
            xy = [float(v) for v in p[3:]]
            pts = [(round(xy[i] * scale, 4), round(-xy[i + 1] * scale, 4)) for i in range(0, len(xy), 2)]
            for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
                if (x1, y1) == (x2, y2): continue
                calls.append(["route_trace", {"board": BOARD, "net_name": name, "layer": layer, "width": round(width, 4),
                                              "x1": x1, "y1": y1, "x2": x2, "y2": y2}])
                nseg += 1
        for v in find(net, "via"):
            size, drill = vias.get(v[1], (0.6, 0.3))
            calls.append(["add_via", {"board": BOARD, "net_name": name, "x": round(float(v[2]) * scale, 4),
                                      "y": round(-float(v[3]) * scale, 4), "pad_size": size, "drill": drill}])
            nvia += 1
    calls.append(["save_project", {}])
    print(json.dumps(calls))
    print(f"{nseg} segments, {nvia} vias", file=sys.stderr)


if __name__ == "__main__":
    main(sys.argv[1])
