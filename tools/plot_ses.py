"""Plot a Freerouting session (wires + vias) over the placement courtyards. usage: plot_ses.py ses out.png [net]"""
import sys, json, math
from PIL import Image, ImageDraw
from ses_apply import parse, find
from place import P, TOP, X0, Y0, W, D
from design import PARTS
from fpbox import box
ses = parse(open(sys.argv[1]).read()); hl = sys.argv[3] if len(sys.argv) > 3 else None
routes = next(find(ses, "routes")); res = next(find(routes, "resolution")); sc = 1e-3 / float(res[2])
S = 14; o = 5
im = Image.new("RGB", (int((W + 10) * S), int((D + 10) * S)), "white"); dr = ImageDraw.Draw(im)
def T(x, y): return ((x - X0 + o) * S, (y - Y0 + o) * S)
dr.rectangle([*T(X0, Y0), *T(X0 + W, Y0 + D)], outline="black")
for ref, (x, y, r) in P.items():
    b = box(PARTS[ref][2]); dr.rectangle([*T(X0 + x - 0.5, Y0 + y - 0.5), *T(X0 + x + 0.5, Y0 + y + 0.5)], fill="gray")
    dr.text(T(X0 + x + 0.6, Y0 + y - 0.6), ref, fill="black")
for net in find(next(find(routes, "network_out")), "net"):
    for w in find(net, "wire"):
        p = next(find(w, "path")); xy = [float(v) * sc for v in p[3:]]
        pts = [T(xy[i], -xy[i + 1]) for i in range(0, len(xy), 2)]
        col = ("red" if p[1] == "F.Cu" else "blue")
        if hl and net[1] == hl: col = "lime"
        dr.line(pts, fill=col, width=max(1, int(float(p[2]) * sc * S)))
    for v in find(net, "via"):
        x, y = T(float(v[2]) * sc, -float(v[3]) * sc); dr.ellipse([x - 4, y - 4, x + 4, y + 4], outline="black")
im.save(sys.argv[2])
