"""tubes_*.step as plates.py would write them (plates.py can't import tools/place5.py right now: design.py lost FILR).
Tube centres in the KiCad STEP frame: X = 84 + 13.5 + 13 i, Y = -(50 + 36.25); glass bottom 4.5, PCB top 1.51."""
import os, sys
sys.path.insert(0, "/home/hermann/Documents/iv3-clock/case")
import iv3a
from build123d import Compound, export_step
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
parts = {}
for i in range(8):
    for m, shapes in iv3a.tube(84 + 13.5 + 13 * i, -86.25, 4.5, 1.51, digit="21-45-37"[i]).items():
        parts.setdefault(m, []).extend(shapes)
for m, shapes in parts.items():
    export_step(Compound(shapes), os.path.join(out, f"tubes_{m}.step"))
    print("wrote", m, len(shapes))
