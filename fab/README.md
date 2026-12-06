# IV-3A clock: PCBWay order files (v5, 31 Oct 2026)

| File | Use |
|---|---|
| `iv3-clock-gerbers.zip` | Gerbers (2 copper layers, silkscreen both sides) + Excellon drill (PTH and NPTH separate) |
| `iv3-clock-bom.csv` | Turnkey BOM, 43 lines, MPNs for every part |
| `iv3-clock-pos.csv` | Pick and place, 108 placements, mm, all top side, origin at the board's bottom-left corner (fiducials, holes and the empty tube rings are not in it) |
| `iv3-clock-schematic.pdf` | Schematic for their review |
| `iv3-clock-assembly-top.pdf` | Top assembly drawing: part outlines with pad numbers, the silkscreen marks (pin 1, diode bands, LED dots) and one label on or next to each part |

## Board options

- 2 layers, FR-4, 1.6 mm, 1 oz copper, 118 × 46 mm, 3 mm corner radius
- F.Cu (top, all parts) and B.Cu (bottom), ground pour on both
- Min track / space 0.2 / 0.2 mm (the 6/6 mil option is fine). Vias 0.6/0.3 mm (208), all tented, none in SMD pads
- For the quote: 43 unique parts, 108 SMD placements on the top side, 1 part with through-hole legs (J1, 4 shell legs)
- Smallest hole 0.2 mm: only the 12 vias inside the ESP32 module's ground pad (part of the module's footprint)
- Surface finish: ENIG. Black solder mask, white silkscreen
- Silkscreen on both sides, with no part labels (kept clean, it is a gift). Top: the SET / UP / DOWN button names and
  the part outlines. Bottom: a snowflake with "Christmas 2026" / "From: Hermann" under it, "Designed for IV-3A VFD
  tubes" and "Power: USB-C 5V 1A".
- One cut-out: a 17 × 6.2 mm slot under the ESP32 antenna (CUT1), 0.5 mm corner radius.

## Assembly

- Top side: all SMD parts (turnkey), one reflow pass. Bottom side: nothing.
- The eight tube rings (11 plated 0.7 mm holes, 1.5 mm pads each) stay empty; Hermann solders the tubes (0.375 mm
  leads) in himself.
- Not fitted: tubes, coin cell.
- LEDs D2-D9 (SK6812-EC20, 2.0 × 2.0 mm, top emitting) sit in the middle of each tube ring. VDD (pin 1 in the
  datasheet's pin table) goes on the pad next to the silkscreen dot. Seen from the top, the IC die is on the GND/DIN
  side and the three LED chips on the DOUT/VDD side; the small notch on the underside is on the DOUT/VDD edge, nearer
  DOUT.
- BT1 (coin cell clip): the wide leg goes on the long pad, toward the USB-C edge. The round pad under the clip (the
  cell's negative contact) gets solder paste on purpose: the solder makes it stand above the solder mask around it.
- Side buttons SW3-SW5 (Alps SKRTLAE010): the stem points out over the right-hand edge and sticks out about 0.3 mm;
  the two plastic pegs go in the small unplated holes.
- Diodes D1, D10, D12, D13, D15, D16: cathode = pad 1 = the closed end of the silkscreen outline.
- Each ring also has a 12th, unplated 1.1 mm hole inside a silkscreen square: the tube's short lead (an unconnected
  index wire) goes there, unsoldered.
- Three fiducials (FID1-FID3, 1 mm copper, 2 mm mask opening) on the top side for the placement camera.

## Notes for the order form

PCB:

> The antenna slot and the small holes next to SW3-SW5 are intentional. Tracks run 0.7 mm from both long edges, so
> please keep any tabs clear of them.

Assembly:

> No part labels on the silkscreen: polarity is in iv3-clock-assembly-top.pdf. Tubes and battery are not fitted.

## Known DRC items (accepted)

- Side buttons SW3–SW5 (Alps SKRTLAE010): the peg holes sit 0.1 mm from the pads (hole clearance, mask bridge) and
  the mounting pads are 0.3 mm from the right-hand edge. This is Alps' land pattern; the stem sticks out past the edge.
- H2 (mounting hole) courtyard overlaps the ESP32 module's antenna keep-out courtyard. The hole is outside the module
  body; use a nylon screw there.
- CUT1 (antenna slot) is a board-only footprint with no schematic symbol ("extra footprint" in the parity check).
- Footprint fields (MPN) are not copied onto the board (library mismatch warnings); the BOM comes from `tools/design.py`.
- Black mask: PCBWay needs 0.22 mm between pads for a mask bridge on black (0.2 mm on green). J1 signal pads and
  U5 pads next to its thermal pad are 0.2 mm apart, so those gaps get no bridge. That is normal for these packages.
- Silkscreen overlap / over copper warnings: part labels are left out and silk is clipped by the mask at export
  (`--exclude-refdes --subtract-soldermask`).

## How these were made

`tools/make_fab.sh` (Gerbers, drill and pick and place from a throw-away copy with the drill/place origin at the
board's bottom-left corner and ENIG in the stackup; Gerbers F.Cu, B.Cu, F.Paste, both silkscreens, both masks, Edge.Cuts with `--no-x2
--subtract-soldermask --exclude-refdes --check-zones`; Excellon drill; pick and place without H, FID, CUT1 and
N1-N8, with the LED and RTC angles moved to the standard zero (their footprints' 0 deg differs) and U3 at its body
centre; BOM from `tools/make_bom.py`; schematic PDF; top assembly PDF from F.Fab + F.Silkscreen + Edge.Cuts, labelled by `tools/asm_copy.py` on a throw-away copy).
The bottom silkscreen art is made by `tools/silkart.py` (mirrored outlines, see `art/v5/`).

Zones were refilled and saved before export. DRC at export: 0 unconnected, 0 clearance errors. ERC 0, netlist matches tools/design.py.
