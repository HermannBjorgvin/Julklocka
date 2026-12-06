"""keepouts + protect pre-routes in a KiCad-exported DSN. usage: prep_dsn.py in.dsn out.dsn"""
import sys
sys.path.insert(0, "/home/hermann/Documents/iv3-clock/tools")
from place import P, X0, Y0, W, D
s = open(sys.argv[1]).read()
ko = ""
for L in ("F.Cu", "B.Cu"):  # antenna rule area (+0.3 mm)
    ko += f'    (keepout "antenna" (rect {L} 166250 -59300 194750 -49000))\n'
for k in range(2, 10):  # LED light cut-outs 3.85 x 3.45 incl. arcs (+0.5 mm edge clearance), and the gap between the LED's pad pairs
    x, y = X0 + P[f"D{k}"][0], Y0 + P[f"D{k}"][1]
    for hx, hy in ((2.45, 2.25), (2.6, 0.3)):
        for L in ("F.Cu", "B.Cu"):
            ko += f'    (keepout "led" (rect {L} {round((x-hx)*1000)} {round(-(y+hy)*1000)} {round((x+hx)*1000)} {round(-(y-hy)*1000)}))\n'
for L in ("F.Cu", "B.Cu"):  # 0.5 mm copper-free band along the board edge
    for a, b, c, d in ((0, 0, W, 0.5), (0, D - 0.5, W, D), (0, 0, 0.5, D), (W - 0.5, 0, W, D)):
        ko += f'    (keepout "edge" (rect {L} {round((X0+a)*1000)} {round(-(Y0+d)*1000)} {round((X0+c)*1000)} {round(-(Y0+b)*1000)}))\n'
for h in ("H1", "H2", "H3", "H4"):  # standoffs / screw heads
    x, y = X0 + P[h][0], Y0 + P[h][1]
    for L in ("F.Cu", "B.Cu"):
        ko += f'    (keepout "mh" (circle {L} 7500 {round(x*1000)} {round(-y*1000)}))\n'
i = s.find("    (via "); s = s[:i] + ko + s[i:]
w = s.find("(wiring"); s = s[:w] + s[w:].replace("(type route)", "(type protect)")
open(sys.argv[2], "w").write(s)
