"""v5 placement: every part on the top side (F.Cu), grouped by function, tubes along the front edge.
Absolute KiCad sheet coordinates (mm, +y toward the front edge). `python3 place5.py out.png` draws courtyards, pads
and F.Fab outlines from the real library footprints and lists courtyard overlaps."""
import math
import sys
sys.path.insert(0, "/home/hermann/Documents/iv3-clock/tools")
from design import PARTS, FILR, FILB, LED_TUBES, NT

X0, Y0, W, D = 84.0, 50.0, 118.0, 46.0     # board outline (rear-left corner, width, depth)
CORNER = 3.0
CY = Y0 + D - 9.75                          # tube row, 9.75 mm from the front edge
TX = [97.5 + 13 * i for i in range(NT)]     # N1..N8 left to right, centred on the board
UX, UY = 139.0, CY - 16.45                  # HV5812 between N4 and N5, 5 mm channel to the rings

P = {}
# tubes, and inside each ring the LED with its decoupling cap; filament resistors in the strip in front
for i, x in enumerate(TX):
    P[f"N{i+1}"] = (x, CY, 0)
    P[f"R{FILR[i]}"] = (x - 2.0, CY + 7.6, 180)  # +5 V -> lead 7 (front left): FIL pad on the left, toward lead 7
    P[f"R{FILB[i]}"] = (x + 2.0, CY + 7.6, 0)    # lead 8 -> FIL_LOW: lead-8 pad on the left; the pair is centred
for k, t in enumerate(LED_TUBES):
    x = TX[t - 1]
    P[f"D{2+k}"] = (x, CY, 180)                # SK6812-EC20 turned so DIN faces the right-hand tube, DOUT the left
    P[f"C{14+k}"] = (x - 0.3, CY - 1.9, 0)      # its 100 nF just above, +5 V pad next to VDD (top left)

# HV5812 along the tube row, pin 1 (VPP) at the left next to the boost output, VDD cap at its rear-left pin; the
# four 5 V buffers in a column on its right, one identical cell each (SOT-23-5 + cap on its left), fed straight
# from the ESP32's IO4-IO7 column (top to bottom DIN, STROBE, CLK, BLANK)
P["U6"] = (UX, UY, 90)
P.update({"C12": (UX - 10.6, UY - 4.6, 90), "C11": (UX - 10.6, UY + 4.6, 90), "C22": (UX - 13.0, UY + 4.6, 90)})
for k, (u, c) in enumerate([("U10", "C32"), ("U11", "C33"), ("U9", "C31"), ("U8", "C30")]):
    y = round(UY - 5.7 + 3.8 * k, 2)
    P[u] = (UX + 14.4, y, 180)
    P[c] = (UX + 11.0, round(y + 0.7, 2), 90)
P["R17"] = (UX + 17.4, 76.45, 90)    # BLANK pull-up on the 3.3 V side
# USB-C on the rear edge; TVS + fuse to its left mirrored by ESD array + cap to its right, CC resistors in front
P.update({"J1": (UX, 53.35, 180), "D10": (UX - 11.2, 58.0, 90), "F1": (UX - 8.2, 58.0, 90), "U1": (UX + 8.2, 58.0, 0),
          "C23": (UX + 11.2, 58.0, 90), "R2": (137.25, 60.4, 270), "R1": (140.25, 60.4, 270)})
# SET/UP/DOWN side-push on the right-hand end (rear to front), each with its pull-up beside it
P.update({"SW1": (160.3, 65.4, 0), "SW2": (166.5, 65.4, 0),   # BOOT/RESET mid-board beside the ESP32 EN/IO9 pins
          "SW3": (200.2, 62, 90), "SW4": (200.2, 68, 90), "SW5": (200.2, 74, 90),
          "R7": (196.6, 62.0, 90), "R8": (196.6, 68.0, 90), "R6": (196.6, 74.0, 90)})
# ESP32, antenna over the rear-right slot; 3.3 V regulator behind the buffer column, module decoupling above the
# IO4-IO7 pins (kept clear for the buffer lines), EN RC next to RESET, BOOT pull-up next to BOOT
P["U3"] = (180.5, 65.5, 0)
P.update({"U2": (162.4, 57.9, 0), "C1": (159.0, 57.9, 90), "C2": (161.9, 61.4, 0),
          "C3": (165.4, 60.8, 0), "C4": (168.7, 60.8, 0), "R3": (160.8, 55.3, 0), "C5": (164.0, 55.3, 0),
          "R4": (157.6, 55.3, 0)})
# RTC beside the module's left column, under the IO4-IO7 lines: I2C pins up, backup caps in a row under their
# pins, pull-ups on its left
P.update({"U4": (164.4, 70.0, 180), "C6": (168.0, 70.0, 90), "R11": (160.8, 70.8, 0), "R12": (160.8, 69.2, 0),
          "R10": (159.975, 73.8, 270), "D13": (161.8, 73.8, 90), "C29": (163.6, 73.8, 90), "C28": (165.2, 73.8, 90), "C7": (166.8, 73.8, 90),
          "R9": (168.4, 73.8, 90)})
# LED data buffer in front of the module, next to the first LED (under N8); filament switch at the right end
P.update({"U7": (186.0, 76.2, 0), "C13": (183.0, 76.2, 90), "R39": (190.2, 74.8, 0), "R30": (190.2, 76.6, 0),
          "C24": (180.6, 76.2, 90),
          "Q1": (198.2, 82.0, 0), "R26": (198.2, 78.8, 0), "R27": (198.2, 85.0, 0)})
# coin cell, strap upright, slides in from the left-hand end
P["BT1"] = (97.8, 64.6, 90)
# boost: TPS61170 to HV_MID (~Vout/3), tripler C25/D11 + C34/D14 to +HV (up to 70 V). Small parts in one row above U5
# (COMP RC, FB divider bottom, EN pull-up, VIN cap); D1 flat under U5 with the HF cap C35 on its cathode (tight switch
# loop back to U5 pin 3), the switch node (U5.4, L1.2, D1.2, C25.1, C34.1) under U5's lower right, the pump stages under
# L1, the FB/clamp column (R14, R40, D16, D15, D12) on the left next to the coin cell
P.update({"C10": (110.8, 53.7, 90), "R16": (112.4, 53.7, 90), "R15": (114.0, 53.7, 90), "R40": (111.4, 58.7, 270),
          "R5": (117.2, 53.7, 90), "C8": (119.0, 53.7, 90),
          "U5": (116.7, 57.8, 0), "L1": (122.2, 57.8, 180),
          "D1": (116.6, 60.4, 0), "C35": (113.6, 60.0, 90), "C9": (114.0, 64.0, 270),
          "R14": (111.6, 62.6, 90), "C25": (121.8, 62.6, 270), "C34": (124.2, 62.0, 270),
          "D11": (118.6, 64.5, 0), "D14": (122.6, 66.75, 0), "C26": (119.1, 67.4, 180),
          "D16": (109.2, 59.275, 90), "D15": (109.2, 63.95, 90), "D12": (107.5, 55.8, 0)})
# fiducials
P.update({"FID1": (86.8, 80.0, 0), "FID2": (195.0, 79.6, 0), "FID3": (123.6, 52.4, 0)})
for r, (x, y) in {"H1": (88, 54), "H2": (198, 54), "H3": (88, Y0 + D - 4), "H4": (198, Y0 + D - 4)}.items():
    P[r] = (x, y, 0)

if __name__ == "__main__":
    import pcbnew
    from PIL import Image, ImageDraw
    out = sys.argv[1] if len(sys.argv) > 1 else "/tmp/place5.png"
    S, M = 22, 4                      # px per mm, margin mm
    im = Image.new("RGB", (int((W + 2 * M) * S), int((D + 2 * M) * S)), "white")
    dr = ImageDraw.Draw(im)
    px = lambda x, y: ((x - X0 + M) * S, (y - Y0 + M) * S)
    dr.rounded_rectangle([px(X0, Y0), px(X0 + W, Y0 + D)], radius=CORNER * S, outline="black", width=2)

    GROUPS = [  # (label, x0, y0, x1, y1, colour, label x, label y) drawn behind the parts
        ("COIN CELL", 86.8, 51.2, 108.3, 78.0, (230, 240, 255), 86.4, 51.6), ("BOOST 5 V -> 60 V", 109.2, 52.4, 125.0, 75.2, (255, 232, 225), 110.0, 75.3),
        ("USB-C IN", 126.4, 49.6, 151.8, 62.2, (235, 255, 235), 143.4, 61.0), ("VFD DRIVER", 124.6, 62.6, 149.0, 77.0, (255, 250, 215), 135.0, 66.4),
        ("5 V BUFFERS", 149.0, 61.8, 156.6, 77.6, (255, 240, 190), 146.4, 78.2), ("ESP32-C3 + 3.3 V", 158.0, 49.6, 195.0, 71.4, (232, 245, 255), 175.0, 70.4),
        ("RTC", 159.0, 68.2, 170.0, 75.6, (245, 235, 255), 166.4, 75.7), ("LED DATA", 179.0, 73.4, 192.0, 78.2, (235, 255, 250), 179.3, 78.3),
        ("BUTTONS", 195.6, 58.6, 202.0, 77.0, (240, 240, 240), 195.8, 58.0), ("FIL. SWITCH", 196.0, 77.9, 201.8, 86.4, (255, 240, 225), 195.2, 86.6)]
    from PIL import ImageFont
    try: font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 15)
    except Exception: font = None
    for lab, x0, y0, x1, y1, col, lx, ly in GROUPS:
        dr.rectangle([px(x0, y0), px(x1, y1)], fill=col)
    dr.rounded_rectangle([px(X0, Y0), px(X0 + W, Y0 + D)], radius=CORNER * S, outline="black", width=2)
    dr.rectangle([px(166.25, 49.0), px(194.75, 59.0)], outline=(255, 160, 0), width=1)   # antenna keep-out
    dr.rectangle([px(171.9, 52.0), px(189.1, 58.2)], outline="black", width=1)          # antenna slot CUT1
    LIB = {"iv3-clock": "/home/hermann/Documents/iv3-clock/hardware/lib/iv3-clock.pretty"}
    cache, polys = {}, {}
    missing = [r for r in PARTS if not r.startswith("#") and r not in P]
    for ref, (x, y, rot) in P.items():
        lib, name = PARTS[ref][2].split(":")
        fp = pcbnew.FootprintLoad(LIB.get(lib, f"/usr/share/kicad/footprints/{lib}.pretty"), name)
        fp.SetPosition(pcbnew.VECTOR2I(pcbnew.FromMM(x), pcbnew.FromMM(y)))
        fp.SetOrientationDegrees(rot)
        fp.BuildCourtyardCaches()
        cy = fp.GetCourtyard(pcbnew.F_CrtYd)
        polys[ref] = cy
        for i in range(cy.OutlineCount()):
            for ring in [cy.Outline(i)] + [cy.Hole(i, h) for h in range(cy.HoleCount(i))]:
                pts = [px(pcbnew.ToMM(ring.CPoint(k).x), pcbnew.ToMM(ring.CPoint(k).y)) for k in range(ring.PointCount())]
                if len(pts) > 1: dr.line(pts + [pts[0]], fill=(200, 0, 200), width=1)
        for pad in fp.Pads():
            sps = pcbnew.SHAPE_POLY_SET()
            pad.TransformShapeToPolygon(sps, pcbnew.F_Cu, 0, pcbnew.FromMM(0.01), pcbnew.ERROR_INSIDE)
            for i in range(sps.OutlineCount()):
                o = sps.Outline(i)
                pts = [px(pcbnew.ToMM(o.CPoint(k).x), pcbnew.ToMM(o.CPoint(k).y)) for k in range(o.PointCount())]
                if len(pts) > 2: dr.polygon(pts, fill=(200, 60, 60) if pad.GetNumber() in ("1", "A1") else (190, 150, 60))
        for g in fp.GraphicalItems():
            if g.GetLayer() == pcbnew.F_Fab and g.GetClass() == "PCB_SHAPE":
                sps = pcbnew.SHAPE_POLY_SET()
                g.TransformShapeToPolygon(sps, pcbnew.F_Fab, 0, pcbnew.FromMM(0.02), pcbnew.ERROR_INSIDE)
                for i in range(sps.OutlineCount()):
                    o = sps.Outline(i)
                    pts = [px(pcbnew.ToMM(o.CPoint(k).x), pcbnew.ToMM(o.CPoint(k).y)) for k in range(o.PointCount())]
                    if len(pts) > 1: dr.line(pts + [pts[0]], fill=(120, 120, 120), width=1)
        tx, ty = px(x, y)
        dr.text((tx - 3 * len(ref), ty - 5), ref, fill=(0, 0, 160))
    for lab, x0, y0, x1, y1, col, lx, ly in GROUPS:
        dr.text(px(lx, ly), lab, fill=(60, 60, 60), font=font)
    refs = list(polys)
    bad = []
    for i, a in enumerate(refs):
        for b in refs[i + 1:]:
            A, B = pcbnew.SHAPE_POLY_SET(polys[a]), polys[b]
            A.BooleanIntersection(B)
            if A.OutlineCount() and A.Area() > 1e3: bad.append((a, b, round(A.Area() / 1e12, 3)))
    # outside the board (keep 0.3 mm)
    edge = [r for r, p in polys.items() if r[0] != "H" and (p.BBox().GetLeft() < pcbnew.FromMM(X0 + 0.3) or p.BBox().GetRight() > pcbnew.FromMM(X0 + W - 0.3)
            or p.BBox().GetTop() < pcbnew.FromMM(Y0 + 0.3) or p.BBox().GetBottom() > pcbnew.FromMM(Y0 + D - 0.3))]
    print("unplaced:", missing)
    print("overlaps:", bad)
    print("near/over edge:", edge)
    im.save(out)
