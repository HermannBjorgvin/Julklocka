#!/bin/bash
# v5 (2-layer, all SMD on top) PCBWay outputs. Run from anywhere; zones must be filled and saved first.
set -e
R=/home/hermann/Documents/iv3-clock; P=$R/hardware/iv3-clock.kicad_pcb; F=$R/fab
rm -rf $F/gerbers; mkdir -p $F/gerbers
# Gerbers, drill and pick and place come from a throw-away copy with the drill/place origin at the board's bottom-left
# corner (PCBWay's KiCad guide) and ENIG in the stackup, so the Gerber job file says so; the board itself is not touched
X=$(mktemp -d); cp $R/hardware/iv3-clock.kicad_pro $X/iv3-clock.kicad_pro
python3 - $P $X/iv3-clock.kicad_pcb 2> >(grep -v -e assert -e Debug >&2) <<'PY'
import sys, pcbnew
b = pcbnew.LoadBoard(sys.argv[1]); o = pcbnew.SHAPE_POLY_SET(); b.GetBoardPolygonOutlines(o, False); bb = o.BBox()
b.GetDesignSettings().SetAuxOrigin(pcbnew.VECTOR2I(bb.GetLeft(), bb.GetBottom()))  # the outline's corner, not the line's
for f in b.GetFootprints():  # value "DNP ..." (C27): Konnect can't set the flag, so set it here and take its paste away
    if f.GetValue().startswith("DNP"):
        f.SetDNP(True)
        for p in f.Pads():
            ls = p.GetLayerSet(); ls.RemoveLayer(pcbnew.F_Paste); p.SetLayerSet(ls)
b.Save(sys.argv[2])
PY
sed -i 's/(copper_finish "None")/(copper_finish "ENIG")/' $X/iv3-clock.kicad_pcb  # the stackup finish has no Python binding
grep -q '(copper_finish "ENIG")' $X/iv3-clock.kicad_pcb || { echo "make_fab: could not set ENIG in the stackup" >&2; exit 1; }
kicad-cli pcb export gerbers --no-x2 --subtract-soldermask --exclude-refdes --check-zones --use-drill-file-origin \
  -l F.Cu,B.Cu,F.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts -o $F/gerbers/ $X/iv3-clock.kicad_pcb >/dev/null   # no B.Paste: no bottom SMD
kicad-cli pcb export drill --format excellon --excellon-separate-th --excellon-units mm --drill-origin plot \
  -o $F/gerbers/ $X/iv3-clock.kicad_pcb >/dev/null
(cd $F/gerbers && rm -f ../iv3-clock-gerbers.zip && zip -q ../iv3-clock-gerbers.zip *)
kicad-cli pcb export pos --format csv --units mm --side both --exclude-dnp --use-drill-file-origin -o $F/pos-all.csv \
  $X/iv3-clock.kicad_pcb >/dev/null
# drop bare holes (H), fiducials (bare copper), the antenna cut-out, the tube rings (soldered by hand later) and parts
# whose value starts with DNP (C27: Konnect can't set the DNP flag, so the value carries it); give the
# two custom footprints' angles against the standard zero (pin 1 top left) and the ESP32 module at its body centre
python3 - $F/pos-all.csv $F/iv3-clock-pos.csv $X/iv3-clock.kicad_pcb 2> >(grep -v -e assert -e Debug >&2) <<'PY'
import csv, re, sys, pcbnew
ZERO = {"LED_SK6812-EC20_2.0x2.0mm": 180,  # footprint 0 deg has VDD (pin 1) bottom right
        "Epson_RX8130CE_3.2x2.5mm": 90}    # footprint 0 deg is Epson's drawing turned 90 deg counter-clockwise
b = pcbnew.LoadBoard(sys.argv[3]); o = b.GetDesignSettings().GetAuxOrigin(); mm = pcbnew.ToMM
u3 = pcbnew.BOX2I()
for g in b.FindFootprintByReference("U3").GraphicalItems():
    if g.GetLayer() == pcbnew.F_Fab: u3.Merge(g.GetBoundingBox())
rows = list(csv.reader(open(sys.argv[1])))
keep = [rows[0]] + [r for r in rows[1:] if not re.match(r"^(H|FID|CUT|N)\d", r[0]) and not r[1].startswith("DNP")]
for r in keep[1:]:
    r[5] = f"{(float(r[5]) + ZERO.get(r[2], 0)) % 360:.6f}"
    if r[0] == "U3":
        r[3], r[4] = f"{mm(u3.GetCenter().x - o.x):.6f}", f"{mm(o.y - u3.GetCenter().y):.6f}"
csv.writer(open(sys.argv[2], "w", newline="")).writerows(keep)
print(len(keep) - 1, "placements, sides:", sorted({r[-1] for r in keep[1:]}))
PY
rm -r $F/pos-all.csv $X
(cd $R/tools && python3 make_bom.py $F/iv3-clock-bom.csv)
kicad-cli sch export pdf -o $F/iv3-clock-schematic.pdf $R/hardware/iv3-clock.kicad_sch >/dev/null
# assembly drawing: fab outlines with pad numbers, silkscreen marks (pin-1 dots, diode bands, LED dots) and one label on or
# next to each part, plotted from a throw-away copy (tools/asm_copy.py) so the board itself is not touched
A=$(mktemp -d); python3 $R/tools/asm_copy.py $P $A/asm.kicad_pcb 2>/dev/null; cp $R/hardware/iv3-clock.kicad_pro $A/asm.kicad_pro
kicad-cli pcb export pdf --mode-single --black-and-white --scale 2.3 --sketch-pads-on-fab-layers --crossout-DNP-footprints-on-fab-layers \
  --layers F.Fab,F.Silkscreen,Edge.Cuts -o $F/iv3-clock-assembly-top.pdf $A/asm.kicad_pcb >/dev/null
rm -r $A
ls -la $F $F/gerbers
