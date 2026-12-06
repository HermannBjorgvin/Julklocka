"""hardware.step (standoffs + slotted heads, as plates.py now builds it) and the USB-C plug parts, without plates.py
(tools/place5.py doesn't import right now). STEP frame: holes at (88|198, -54|-92); USB-C at X 139, back edge Y -50."""
import os, sys
sys.path.insert(0, "/home/hermann/Documents/iv3-clock/case")
from build123d import Compound, export_step, Pos, extrude, RegularPolygon
from hardware import screw_head, usb_plug
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
PCB_T, T, TOP, BOT = 1.51, 3.0, 6.0, 6.0
z_top, z_bot = PCB_T + TOP, -BOT - T
hw = []
for i, (X, Y) in enumerate(((88, -54), (198, -54), (88, -92), (198, -92))):
    hw.append(Pos(X, Y, PCB_T) * extrude(RegularPolygon(5.5 / 2, 6, major_radius=False), TOP))
    hw.append(Pos(X, Y, -BOT) * extrude(RegularPolygon(5.5 / 2, 6, major_radius=False), BOT))
    hw.append(screw_head(X, Y, z_top + T, slot_deg=(20, 75, -40, 110)[i]))
    hw.append(screw_head(X, Y, z_bot, up=False, slot_deg=(60, -15, 35, 95)[i]))
export_step(Compound(hw), os.path.join(out, "hardware.step"))
for k, v in usb_plug(139.0, -50.0, PCB_T + 1.63).items():
    export_step(v, os.path.join(out, k + ".step"))
print("ok")
