"""Export cad/board.step and cad/full.step for the booklet from a throw-away copy of the board. Most footprints on
the board carry no 3D model, so the copy gets them from tools/attach3d.py (KiCad library models, plus the stand-ins in
hardware/3d for USB-C, side buttons, coin-cell clip, LEDs and RTC).
usage: /usr/bin/python3 export_cad.py   (system python: pcbnew)"""
import os
import subprocess
import tempfile
import sys
import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
import attach3d  # noqa: E402
SRC = os.path.join(HERE, "..", "hardware", "iv3-clock.kicad_pcb")
ORIGIN = "84x96mm"   # board rear-left corner is (84, 50) and it is 46 deep: front-left corner -> X right, Y back

tmp = tempfile.mkdtemp()
b = pcbnew.LoadBoard(SRC)
attach3d.attach(b)
copy = os.path.join(tmp, "b.kicad_pcb")
b.Save(copy)
common = ["--no-dnp", "--user-origin", ORIGIN, "-f"]
subprocess.run(["kicad-cli", "pcb", "export", "step", "--board-only", "--include-pads", "--include-silkscreen", *common,
                "-o", os.path.join(HERE, "cad", "board.step"), copy], check=True, stdout=subprocess.DEVNULL)
subprocess.run(["kicad-cli", "pcb", "export", "step", *common, "-o", os.path.join(HERE, "cad", "full.step"), copy],
               check=True, stdout=subprocess.DEVNULL)
print("wrote cad/board.step, cad/full.step (delete cad/cache and cad/board_clean.brep before rebuilding)")
