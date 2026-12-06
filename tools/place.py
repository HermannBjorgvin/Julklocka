"""Board placement (board-relative mm, origin = rear-left corner, +y toward the front edge).
Everything SMD sits on B.Cu; tubes, header and holes are THT/NPTH on top."""
import math
from design import FILR, FILB, LED_TUBES
X0, Y0 = 84.0, 50.0           # board origin on the KiCad sheet
W, D, CORNER = 118.0, 39.0, 3.0
TUBE_Y, TUBE_PITCH = 30.25, 13.0
TOP = {"N1","N2","N3","N4","N5","N6","N7","N8","H1","H2","H3","H4"}
C = W / 2                     # USB-C sits on the centre line
EX = 96.5                     # ESP32 module centre; antenna overhangs the rear edge on the right
P = {  # ref: (x, y, rot)
 # rear edge, left to right: coin cell, DOWN/UP/SET (side push, clear of a USB-C plug's moulding), USB-C,
 # BOOT/RESET (pressed from below through the bottom plate), ESP32 antenna
 "BT1": (17.5, 11.8, 0),
 "SW5": (36.9, 1.8, 0), "SW4": (42.9, 1.8, 0), "SW3": (48.9, 1.8, 0),
 "J1": (C, 3.35, 0),
 "SW1": (70.0, 2.4, 0), "SW2": (76.3, 2.4, 0),
 "U3": (EX, 15.5, 180),
 # tube supply: boost to HV_MID, doubler (C25 + D11) to +HV; the switch node (U5.4, L1.2, D1.2, C25.1) is kept tiny
 "U5": (38.2, 10.8, 0), "C8": (38.2, 13.6, 180), "L1": (43.1, 11.3, 180), "D1": (40.8, 7.0, 180), "C25": (41.0, 15.4, 270),
 "D11": (44.1, 16.0, 180), "C9": (44.9, 6.6, 90), "C26": (47.8, 16.0, 90),
 "R15": (35.6, 10.9, 90), "R14": (35.6, 14.0, 90), "R16": (35.6, 7.6, 90), "C10": (37.3, 7.6, 90),
 # USB: TVS and fuse next to the VBUS pins, ESD array between the connector and the ESP32, CC resistors at the pins
 "D10": (51.6, 7.2, 90), "F1": (52.0, 12.0, 90),
 "R1": (56.6, 10.9, 90), "R2": (61.4, 10.9, 90), "U1": (64.8, 11.0, 0), "C23": (67.9, 11.0, 90),
 # driver, turned so VCC (7) and VBB (8) face the caps behind it
 "U6": (C, 19.5, 270), "C12": (57.9, 14.0, 90), "C11": (60.1, 14.0, 90), "C22": (63.4, 14.3, 0), "R17": (66.4, 17.0, 90),
 # LED data buffer, its decoupling right at pin 5, the pull-up and the LED bulk cap
 "U7": (50.0, 20.6, 90), "C13": (52.6, 19.2, 90), "R30": (50.0, 23.4, 0), "R39": (47.4, 20.8, 90), "C24": (43.6, 20.4, 0),
 # RTC
 "R11": (70.0, 7.0, 90), "R12": (71.8, 7.0, 90), "R13": (73.6, 7.0, 90),
 "R9": (70.0, 11.2, 90), "U4": (73.4, 11.2, 0), "C7": (75.9, 9.0, 90), "C6": (75.9, 12.3, 270), "R10": (76.4, 15.5, 90),
 # filament return switch
 "Q1": (79.6, 10.8, 0), "R26": (82.8, 10.8, 90), "R27": (84.6, 10.8, 90),
 # 3V3 regulator and ESP32 support: C4/C3 right at module pin 1, C5 at EN (pin 2)
 "C4": (EX + 10.7, 10.6, 270), "C3": (EX + 12.6, 11.0, 270), "C5": (EX + 10.7, 13.9, 270),
 "U2": (EX + 15.6, 10.8, 270), "C2": (EX + 15.1, 14.6, 0), "C1": (EX + 19.3, 11.5, 270),
 "R3": (107.3, 21.8, 90), "R4": (109.1, 21.8, 90), "R5": (110.9, 21.8, 90), "R6": (112.7, 21.8, 90),
 "R7": (114.5, 21.8, 90), "R8": (116.3, 21.8, 90),
 # test pads
 "TP1": (69.5, 21.0, 0), "TP2": (111.0, 17.6, 0), "TP3": (54.6, 10.4, 0), "TP4": (55.2, 14.3, 0),
 "TP5": (108.9, 16.9, 0), "TP6": (113.6, 17.6, 0), "TP7": (112.5, 27.0, 0),
}
# tubes left to right: N7, N1..N6, N8. Inside each ring on the underside: the RGB LED in the middle (it shines up
# through its cut-out into the tube base) with its decoupling cap in front, right next to its VDD pad (3).
# Filament: FILR (+5 V -> lead 7) stands in the gap behind and left of the ring, FILB (lead 8 -> common return) lies
# in the strip in front of the ring, beside lead 8.
for pos, n in enumerate(LED_TUBES):
    x = C + (pos - 3.5) * TUBE_PITCH
    P[f"N{n}"] = (x, TUBE_Y, 0)
    P[f"D{2+pos}"] = (x, TUBE_Y, 0)
    P[f"C{14+pos}"] = (x + 0.9, TUBE_Y + 2.75, 180)
    P[f"R{FILR[n-1]}"] = (x - TUBE_PITCH / 2, TUBE_Y - 5.0, 90)
    P[f"R{FILB[n-1]}"] = (x - 1.7, TUBE_Y + 7.1, 0)
P.update({"H1": (4, 4, 0), "H2": (W-4, 4, 0), "H3": (4, D-4, 0), "H4": (W-4, D-4, 0)})

def placements():
    out = []
    for ref, (x, y, r) in P.items():
        out.append({"reference": ref, "x": round(X0 + x, 4), "y": round(Y0 + y, 4), "rotation": r})
    return out

if __name__ == "__main__":
    import sys
    sys.path.insert(0, ".")
    from design import PARTS
    from fpbox import box
    from PIL import Image, ImageDraw
    missing = [r for r in PARTS if not r.startswith("#") and r not in P]
    print("unplaced:", missing)
    S = 8
    im = Image.new("RGB", (int((W + 20) * S), int((D + 20) * S)), "white"); dr = ImageDraw.Draw(im)
    o = 10
    dr.rectangle([o*S, o*S, (o+W)*S, (o+D)*S], outline="black", width=2)
    rects = {}
    items = []
    for ref, (x, y, r) in P.items():
        if ref == "U3":  # module courtyard is an L: wide antenna keep-out at the rear, narrower body
            assert r == 180
            items.append(("U3", (x, y, 0), (-14.25, -18.35, 14.25, -6.86)))
            items.append(("U3b", (x, y, 0), (-9.75, -6.86, 9.75, 7.15)))
        else:
            items.append((ref, (x, y, r), box(PARTS[ref][2])))
    for ref, (x, y, r), b in items:
        bottom = ref not in TOP
        pre = ref in ("U3", "U3b")  # already in board frame
        pts = [(b[0], b[1]), (b[2], b[1]), (b[2], b[3]), (b[0], b[3])]
        a = math.radians(r); q = []
        for px, py in pts:
            if bottom and not pre: py = -py  # KiCad flips B.Cu parts top-to-bottom
            qx = px * math.cos(a) + py * math.sin(a); qy = -px * math.sin(a) + py * math.cos(a)
            q.append((x + qx, y + qy))
        xs = [p[0] for p in q]; ys = [p[1] for p in q]
        rects[ref] = (min(xs), min(ys), max(xs), max(ys), bottom)
        dr.rectangle([(o+min(xs))*S, (o+min(ys))*S, (o+max(xs))*S, (o+max(ys))*S], outline="blue" if bottom else "red", width=1)
        dr.text(((o+x)*S - 8, (o+y)*S - 5), ref, fill="black")
    bad = []
    refs = list(rects)
    for i, a in enumerate(refs):
        for b_ in refs[i+1:]:
            A, B = rects[a], rects[b_]
            if A[0] < B[2] and B[0] < A[2] and A[1] < B[3] and B[1] < A[3]:
                both_smd_same = A[4] == B[4]
                tht = any(r in TOP for r in (a, b_))
                if both_smd_same or tht: bad.append((a, b_))
    print("overlaps:", bad)
    im.save(sys.argv[1] if len(sys.argv) > 1 else "/tmp/place.png")
