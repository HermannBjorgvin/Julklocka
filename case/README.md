# Acrylic sandwich (3 mm black acrylic, laser cut)

`out/top_plate.dxf|svg` and `out/bottom_plate.dxf|svg`: 118 × 46 mm, 3 mm corner radius, same outline as the PCB.
Cut lines are red 0.1 mm in the SVGs; seen from above with the front edge at the bottom.

- Top plate: 8 × Ø11.2 tube holes (IV-3A glass is 10.8 mm max), 4 × Ø3.4 screw holes, 2 × Ø2.2 holes over BOOT and
  RESET (poke with a paper clip).
- Bottom plate: 4 × Ø3.4 screw holes.

Hardware, at the four M3 holes, all black nylon (one M3 standoff kit):

- Above the board: 4 × M3 × 6 mm female-female hex standoffs (E).
- Below the board: 4 × M3 × 3 mm female-female hex standoffs (F).
- Top: 4 × M3 × 6 mm pan-head screws (H) through the top plate, 3 mm into E.
- Bottom: 4 × M3 × 10 mm screws (I) up through the bottom plate (3), F (3) and the board (1.5), 2.5 mm into E. E is
  6 mm deep and takes both screws: 3 + 2.5 = 5.5 mm, so M3 × 10 is the longest that fits (M3 × 12 meets the top screw).
- From the 580-piece kit: E is its M3*6 standoff, H its PM3*6 screw, G its M3*15+6. The kit has no 3 mm standoff and
  no 10 mm screw, so F is an M3*6 standoff cut to 3 mm and I a PM3*12 screw cut to 10 mm, both cut before the clocks
  are handed out. The booklet lists them at their cut lengths.
- For soldering only: 4 × M3 × 15 + 6 male-female standoffs (G) and 4 more M3 × 6 screws. G goes through the top plate
  3 mm into E in place of the top screw and carries the bottom plate 15 mm above the top plate as a tube guide (its
  tube holes over the tubes, top face 1.8 mm below the end of the straight glass), held by 4 screws H. While G is in
  E, the long screws don't fit (they would go 5.5 mm into E without the bottom plate), so 4 screws H hold F and E from
  underneath instead: 6 mm through F and the board leaves 1.5 mm in E. Afterwards the plate goes underneath turned
  180°, tube holes at the back. See the booklet, steps 4, 5 and 11–13.
- Final assembly goes from the bottom plate up, so no screw has to be driven through F and E at once: the 4 screws I
  up through the bottom plate with F tightened down on each, the board dropped onto the screws, E turned onto each
  screw above the board, then the top plate and its 4 screws H (booklet step 13).

The top plate's upper face ends 10.5 mm above the board's underside. The tubes sit with the glass bottom about 4.5 mm
up; their height is set by eye, the bottoms of the eight digits in one line (the glass varies from tube to tube).
Nothing is fitted under the board. The 3 mm under it has to clear the trimmed tube leads (solder + 1 mm, about 2 mm)
and J1's shell legs. Bottom of the bottom plate to the top of the top plate is 16.5 mm.

The coin cell is fitted before the clocks are handed out (see ../README.md, bring-up step 5), so it's in before the standoffs.

Laser-cutting the whole set from one 300 × 300 sheet, with a calibration strip first: see `laser/README.md`.

Regenerate with `../../keyboards/.venv-cad/bin/python plates.py` (reads `tools/place5.py`, so it follows the board;
the tubes come from `iv3a.py`). Renders: `../../keyboards/.venv-cad/bin/python kicad_render.py
../hardware/iv3-clock.kicad_pcb OUTDIR` (KiCad's renderer on a throw-away copy of the board).
