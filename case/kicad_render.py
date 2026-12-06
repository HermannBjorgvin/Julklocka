"""Render the acrylic sandwich with KiCad's own 3D renderer: the plates and hardware from plates.py are written as
VRML meshes and attached to mounting hole H1 of a scratch board copy that already carries the part and tube models
(see ../README and the scratch mkpop.py). usage: .venv-cad/bin/python kicad_render.py POP_BOARD.kicad_pcb OUTDIR"""
import os
import subprocess
import sys
from build123d import import_step

HERE = os.path.dirname(os.path.abspath(__file__))
SRC, OUT = sys.argv[1], sys.argv[2]
U = 1 / 2.54                      # VRML unit = 0.1 inch
DX, DY, DZ = -88.0, 54.0, -1.51   # STEP frame -> H1 model frame (H1 sits at KiCad (88, 54), z = 0 on the board top)

MAT = {
    "acrylic": "diffuseColor 0.02 0.02 0.025 specularColor 0.55 0.55 0.6 shininess 0.85",
    "brass": "diffuseColor 0.72 0.55 0.22 specularColor 1 0.85 0.5 shininess 0.7",
    "nylon": "diffuseColor 0.035 0.035 0.04 specularColor 0.3 0.3 0.32 shininess 0.35",
    "glass": "diffuseColor 0.8 0.84 0.86 specularColor 1 1 1 shininess 0.95 transparency 0.82",
    "getter": "diffuseColor 0.03 0.025 0.02 specularColor 0.35 0.32 0.28 shininess 0.9",
    "getter_fade": "diffuseColor 0.05 0.045 0.04 specularColor 0.2 0.18 0.16 shininess 0.6 transparency 0.6",
    "mesh": "diffuseColor 0.42 0.4 0.35 specularColor 0.35 0.35 0.3 shininess 0.35 transparency 0.3",
    "mica": "diffuseColor 0.7 0.64 0.5 specularColor 0.2 0.2 0.2 shininess 0.3",
    "lit": "diffuseColor 0.35 1 0.75 emissiveColor 0.25 0.85 0.6",
    "unlit": "diffuseColor 0.8 0.82 0.78 shininess 0.1",
    "panel": "diffuseColor 0.3 0.18 0.11 specularColor 0.45 0.3 0.2 shininess 0.4",
    "grid": "diffuseColor 0.15 0.15 0.15 specularColor 0.3 0.3 0.3 shininess 0.3 transparency 0.8",
    "lead": "diffuseColor 0.72 0.72 0.7 specularColor 0.9 0.9 0.9 shininess 0.8",
    "seal": "diffuseColor 0.5 0.25 0.16 specularColor 0.4 0.3 0.2 shininess 0.4",
}


def wrl(parts):
    out = ["#VRML V2.0 utf8"]
    for step, mat in parts:
        shape = import_step(os.path.join(os.environ.get("CASE_OUT", os.path.join(HERE, "out")), step))
        pts, idx = [], []
        for so in shape.solids():
            v, t = so.tessellate(0.02, 0.15)
            o = len(pts)
            pts += [((p.X + DX) * U, (p.Y + DY) * U, (p.Z + DZ) * U) for p in v]
            idx += [(a + o, b + o, c + o) for a, b, c in t]
        p = ", ".join(f"{x:.4f} {y:.4f} {z:.4f}" for x, y, z in pts)
        i = ", ".join(f"{a} {b} {c} -1" for a, b, c in idx)
        out.append(f"Shape {{ appearance Appearance {{ material Material {{ {MAT[mat]} }} }}\n"
                   f"geometry IndexedFaceSet {{ solid FALSE coord Coordinate {{ point [ {p} ] }} coordIndex [ {i} ] }} }}")
    return "\n".join(out)


os.makedirs(OUT, exist_ok=True)
path = os.path.join(OUT, "sandwich.wrl")
open(path, "w").write(wrl([("top_plate.step", "acrylic"), ("bottom_plate.step", "acrylic"), ("hardware.step", os.environ.get("HW_MAT", "nylon")),
                          ] + [(f"tubes_{m}.step", m) for m in
                                  ("glass", "getter", "getter_fade", "mesh", "mica", "panel", "grid", "lit", "unlit", "lead", "seal")]))

# attach it to H1 on a copy of the populated board (system python: pcbnew)
code = f"""
import sys, pcbnew
sys.path.insert(0, {os.path.join(HERE, "..", "tools")!r})
import attach3d
b = pcbnew.LoadBoard({SRC!r})
attach3d.attach(b)   # library models + hardware/3d stand-ins (USB-C, side buttons, clip, LEDs, RTC)
f = b.FindFootprintByReference('H1')
m = pcbnew.FP_3DMODEL(); m.m_Filename = {path!r}
f.Models().push_back(m)
b.Save({os.path.join(OUT, 'case.kicad_pcb')!r})
"""
subprocess.run(["/usr/bin/python3", "-c", code], check=True, stderr=subprocess.DEVNULL)
pro = os.path.splitext(SRC)[0] + ".kicad_pro"
if os.path.exists(pro):
    open(os.path.join(OUT, "case.kicad_pro"), "w").write(open(pro).read())

VIEWS = {
    "case_front_iso": ["--side", "top", "--rotate", "-62,0,-18", "--perspective", "--zoom", "1.05"],
    "case_front": ["--side", "front", "--zoom", "1.3"],
    "case_back_iso": ["--side", "top", "--rotate", "-62,0,160", "--perspective", "--zoom", "1.05"],
    "case_low": ["--side", "top", "--rotate", "-78,0,-25", "--perspective", "--zoom", "1.2"],
}
for name, args in VIEWS.items():
    subprocess.run(["kicad-cli", "pcb", "render", os.path.join(OUT, "case.kicad_pcb"), "-o", os.path.join(OUT, name + ".png"),
                    "--quality", "high", "--floor", "--use-board-stackup-colors", "-w", "2000", "-h", "1200",
                    "--background", "opaque"] + args, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    print("wrote", name)
