"""Hang 3D models on a throw-away copy of the board (system python, pcbnew). Most footprints on the board carry no
model: give each the KiCad library model when one exists (<lib>.3dshapes/<footprint>.step), and the stand-ins from
hardware/3d (make_models.py) for the five parts the library has none for. Never run this on the real board file.
usage (script): /usr/bin/python3 attach3d.py SRC.kicad_pcb OUT.kicad_pcb    or import attach3d; attach3d.attach(board)"""
import os
import sys
import pcbnew

LIB3D = "/usr/share/kicad/3dmodels"
OWN = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "hardware", "3d")
STANDIN = {
    "USB_C_Receptacle_HRO_TYPE-C-31-M-12": "USB_C_HRO_TYPE-C-31-M-12.step",
    "SW_Push_1P1T-MP_NO_Horizontal_Alps_SKRTLAE010": "SW_Alps_SKRT.step",
    "BatteryClip_MYOUNG_MY-2032-16_CR2032": "BatteryClip_MY-2032-16.step",
    "LED_SK6812-EC20_2.0x2.0mm": "LED_SK6812-EC20.step",
    "Epson_RX8130CE_3.2x2.5mm": "Epson_RX8130CE.step",
}


def attach(board):
    n = 0
    for f in board.GetFootprints():
        if len(f.Models()):
            continue
        fid = f.GetFPID()
        name = str(fid.GetLibItemName())
        p = os.path.join(LIB3D, f"{fid.GetLibNickname()}.3dshapes", f"{name}.step")
        if name in STANDIN:
            p = os.path.abspath(os.path.join(OWN, STANDIN[name]))
        if os.path.exists(p):
            m = pcbnew.FP_3DMODEL()
            m.m_Filename = p
            f.Models().push_back(m)
            n += 1
    return n


if __name__ == "__main__":
    src, dst = sys.argv[1], sys.argv[2]
    if os.path.abspath(dst) == os.path.abspath(src):
        sys.exit("attach3d: refusing to overwrite the source board")
    b = pcbnew.LoadBoard(src)
    print(attach(b), "models attached")
    b.Save(dst)
