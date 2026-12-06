"""PCBWay turnkey BOM (CSV) from design.py. usage: make_bom.py out.csv"""
import csv, sys
from collections import OrderedDict
from design import PARTS, DNP

DESC = {
    "Device:R": "Resistor", "Device:C": "Capacitor MLCC", "Device:L": "Inductor", "Device:Polyfuse": "PTC resettable fuse",
}
# MLCC voltage and dielectric (decoded from the Samsung / Yageo part numbers), so "same value, voltage, dielectric" is on
# the line itself
CAP = {"CL21A106KAYNNNE": "25V X5R", "CL10B104KB8NNNC": "50V X7R", "CL10A105KB8NNNC": "50V X5R", "CL05B104KO5NNNC": "16V X7R",
       "CL21A475KAQNNNE": "25V X5R", "CL32B475KBUYNNE": "50V X7R", "CL31B105KCHNNNE": "100V X7R", "CL32B225KCJSNNE": "100V X7R",
       "CL10B104KC8NNNC": "100V X7R", "CL10B473KB8NNNC": "50V X7R", "CL31B474KCHWPNE": "100V X7R"}
rows = OrderedDict()
for ref, (lib, val, fp, mpn, mfr) in PARTS.items():
    if ref.startswith(("#", "H", "TP", "FID")) or ref in DNP:  # TP = bare test pads, FID = fiducials (copper only)
        continue
    key = (mpn, fp)
    r = rows.setdefault(key, {"refs": [], "lib": lib, "val": val, "fp": fp, "mpn": mpn, "mfr": mfr})
    r["refs"].append(ref)


def sort_key(ref):
    import re
    m = re.match(r"([A-Z]+)(\d+)", ref)
    return (m[1], int(m[2]))


with open(sys.argv[1], "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["Item #", "Designator", "Qty", "Manufacturer", "Mfg Part #", "Description / Value", "Package/Footprint", "Type", "Your Instructions / Notes"])
    for i, r in enumerate(sorted(rows.values(), key=lambda r: sort_key(sorted(r["refs"], key=sort_key)[0])), 1):
        refs = sorted(r["refs"], key=sort_key)
        qty = len(refs)
        pkg = r["fp"].split(":")[1]
        typ = "SMD"
        note = ""
        desc = f'{DESC[r["lib"]]} {r["val"]}' if r["lib"] in DESC else r["val"]
        mpn = r["mpn"]
        if r["lib"] == "Device:R" and r["val"] != "0R":
            desc += " 1 %"  # all resistors are 1 %; R14/R15 set the 70 V tube-supply ceiling
        if r["lib"] == "Device:C":
            desc = f'Capacitor MLCC {r["val"].split()[0]} {CAP[r["mpn"]]}'
        if refs[0] == "SW1": desc = "Tactile switch, top push (BOOT, RESET)"
        if refs[0] == "SW3":
            desc = "Tactile switch, side push (SET, UP, DOWN)"
            note = "Stem points out over the right-hand board edge (it sticks out about 0.3 mm). The two plastic pegs go in the small unplated holes."
        if refs[0] == "BT1":
            desc = "CR2032 retaining clip, SMD (no cell)"
            note = ("MYOUNG MY-2032-16 (LCSC C2902340). The wide leg goes on the long pad, toward the USB-C edge. The round "
                    "pad under the clip is the cell's negative contact: it gets solder paste on purpose, so it ends up higher "
                    "than the solder mask around it.")
        if refs[0] == "U4":
            note = "Epson RX8130CE B6, or B0 / B3 / BB (same part, other reel size). No other RTC."
        if refs[0] == "U6":
            note = "Microchip HV5812WG-G, 28-pin wide SOIC (DigiKey stocks it). Tube or cut tape is fine. No other substitute."
        if refs[0] == "D1":
            note = "Nexperia PMEG6010CEH,115 or Diotec SKL16 (SOD-123FL). No other: it sets the boost switch-pin peak."
        if r["mpn"] == "ERJ-P06F2000V":
            note = ("Must be a 0.5 W anti-surge 0805: Panasonic ERJ-P06 series or Vishay CRCW0805200RFKEAHP. A standard "
                    "0.125 W 0805 is not OK.")
        if r["mpn"] == "CL10A105KB8NNNC":
            note = "Samsung CL10A105KB8NNNC or Murata GRT188R61H105KE13D (both 1 uF 50 V X5R 0603). No other."
        if r["mpn"] in ("CL32B225KCJSNNE", "CL31B105KCHNNNE", "CL10B104KC8NNNC", "CL31B474KCHWPNE"):
            note = "High-voltage supply: this Samsung part, or Murata / TDK X7R with the same value, voltage and size. No other brand."
        if refs[0] == "L1":
            note = "Bourns SRN4018-100M (1.4 A saturation). No substitute."
        if r["lib"] == "Device:R" and not note:
            note = "Or equivalent: same value, tolerance and size."
        if r["lib"] == "Device:C" and not note:
            note = "Or equivalent: same value, voltage, dielectric and size."
        if refs[0] == "J1":
            typ = "SMD + 4 THT shell pins"
            note = "The 4 shell legs are through-hole (no paste): please solder all 4."
        if refs[0] == "D2":
            mpn = "SK6812-EC20"  # distributors list it without OPSCO's internal "-001" serial
            desc = "RGB LED, addressable, top emitting, 2.0 x 2.0 mm (OPSCO SK6812-EC20-001, LCSC C2909058)"
            note = ("VDD (pin 1 in the datasheet's pin table) goes on the pad next to the silkscreen dot. Seen from the "
                    "top, the IC die (dark square under the lens) is on the GND/DIN side, away from the dot, and the three "
                    "LED chips on the DOUT/VDD side; the small notch on the underside is on the DOUT/VDD edge, nearer DOUT.")
        if refs[0] == "D1":
            desc = "Schottky diode 60 V 1 A (band = cathode, see assembly drawing)"
        if refs[0] == "D10":
            desc = "TVS diode 5 V, unidirectional (band = cathode, see assembly drawing)"
        if refs[0] == "D12":
            desc = "Zener diode 30 V 5 % (band = cathode, see assembly drawing)"
        if refs[0] in ("D15", "D16"):
            desc = f"Zener diode {r['val'][:-1]} V 2 % (band = cathode, see assembly drawing)"
            note = ("Taiwan Semiconductor BZT52B39 RHG or Nexperia BZT52H-B39,115" if refs[0] == "D15" else
                    "Nexperia BZT52H-B43,115 or Taiwan Semiconductor BZT52B43 RHG")
            note += " (both 2 %, SOD-123F). No 5 % substitute: it sets the tube-supply over-voltage limit."
        if refs[0] == "D13":
            desc = "Schottky diode 30 V (band = cathode, see assembly drawing)"
        if refs[0] == "D11":
            desc = "Dual switching diode, series pair (charge pump)"
            note = "Nexperia BAV99,215, Diodes BAV99-7-F or onsemi BAV99LT1G (same SOT-23 pinout). No other."
        w.writerow([i, ",".join(refs), qty, r["mfr"], mpn, desc, pkg, typ, note])
print(f"{len(rows)} lines -> {sys.argv[1]}")
