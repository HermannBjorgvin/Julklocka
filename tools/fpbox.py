"""Courtyard bounding boxes of the footprints used in design.py (read-only parse of library files)."""
import re, math
from design import PARTS
LIBS = {"iv3-clock": "/home/hermann/Documents/iv3-clock/hardware/lib/iv3-clock.pretty"}
def path(fp):
    lib, name = fp.split(":")
    d = LIBS.get(lib, f"/usr/share/kicad/footprints/{lib}.pretty")
    return f"{d}/{name}.kicad_mod"
def box(fp):
    s = open(path(fp)).read()
    xs, ys = [], []
    for m in re.finditer(r'\((fp_line|fp_rect|fp_circle|fp_poly|fp_arc)(.*?)\(layer "F\.CrtYd"\)', s, re.S):
        body = m.group(2)
        pts = [tuple(map(float, p)) for p in re.findall(r'\((?:start|end|xy|mid) ([-\d.]+) ([-\d.]+)\)', body)]
        if m.group(1) == "fp_circle":
            c = re.search(r'\(center ([-\d.]+) ([-\d.]+)\)', body); e = re.search(r'\(end ([-\d.]+) ([-\d.]+)\)', body)
            cx, cy = float(c[1]), float(c[2]); r = math.hypot(float(e[1]) - cx, float(e[2]) - cy)
            pts = [(cx - r, cy - r), (cx + r, cy + r)]
        for x, y in pts: xs.append(x); ys.append(y)
    return (min(xs), min(ys), max(xs), max(ys)) if xs else None
if __name__ == "__main__":
    seen = {}
    for ref, p in PARTS.items():
        if p[2] and p[2] not in seen:
            b = box(p[2]); seen[p[2]] = b
            print(f"{p[2]:75s} {b and tuple(round(v,2) for v in b)}  w={b and round(b[2]-b[0],2)} h={b and round(b[3]-b[1],2)}")
