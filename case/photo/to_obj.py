"""STEP parts from plates.py -> OBJ meshes in mm (same frame as KiCad's STEP export). usage: to_obj.py STEP_DIR OUT_DIR"""
import os, sys
from build123d import import_step
src, dst = sys.argv[1], sys.argv[2]
for fn in sorted(os.listdir(src)):
    if not fn.endswith(".step"):
        continue
    shape = import_step(os.path.join(src, fn))
    fine = fn.startswith("tubes_glass") or fn.startswith("tubes_getter")
    v_all, f_all = [], []
    for so in shape.solids():
        v, t = so.tessellate(0.005 if fine else 0.02, 0.08 if fine else 0.15)
        o = len(v_all)
        v_all += [(p.X, p.Y, p.Z) for p in v]
        f_all += [(a + o + 1, b + o + 1, c + o + 1) for a, b, c in t]
    with open(os.path.join(dst, fn[:-5] + ".obj"), "w") as f:
        f.write("".join(f"v {x:.5f} {y:.5f} {z:.5f}\n" for x, y, z in v_all))
        f.write("".join(f"f {a} {b} {c}\n" for a, b, c in f_all))
    print(fn, len(v_all), "verts")
