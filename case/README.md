# Acrylic sandwich (3 mm black acrylic, laser cut)

`out/top_plate.dxf|svg` and `out/bottom_plate.dxf|svg`: 118 × 46 mm, 3 mm corner radius, same outline as the PCB.
Cut lines are red 0.1 mm in the SVGs; seen from above with the front edge at the bottom.

- Top plate: 8 × Ø11.2 tube holes (IV-3A glass is 10.8 mm max), 4 × Ø3.4 screw holes, 2 × Ø2.2 holes over BOOT and
  RESET (poke with a paper clip).
- Second plate (`bottom_plate` in the file names): the same outline and screw holes, with tube holes. It is the tube
  guide of the soldering jig and is not part of the finished clock, which has no bottom plate.

Hardware, at the four M3 holes: black nylon parts from one 580-piece M3 kit, used as they come.

The finished clock, at each corner from the top:

- a PM3*20 screw (I) down through the top plate,
- an M3*6*1 washer (J), an M3 nut (F) and a second washer (J) between the top plate and the board,
- the board,
- an M3 nut (F) under the board, then an M3*6 female-female standoff (E), which is the foot.

The top plate stands about 5 mm above the board, 1 mm lower than on a 6 mm standoff, so the lights under the tubes are
hidden from the front and what shows is the lit glass. The screw's end sits just inside the foot, a little below its
underside, so the clock stands on the four standoffs. Under the board there is about 9 mm of room: the trimmed tube
leads (solder + 1 mm, about 2 mm) and J1's shell legs are well clear of the table.

For soldering only (the jig): E on the board and F under it, held by a PM3*6 screw (H) up through F and the board,
about 1.5 mm into E. The top plate lies on E. An M3*15+6 male-female standoff (G) goes through the top plate 3 mm into
E and carries the second plate 15 mm above the top plate as a tube guide (its tube holes over the tubes, top face
1.8 mm below the end of the straight glass), held by 4 more screws H. Per clock: 4 E, 8 F, 4 G, 8 H, 4 I, 8 J. The
second plate, G and H are left over at the end. See the booklet, steps 4, 5 and 11 to 13.

Final assembly never drives one screw through two threaded parts at once: I through the top plate with J and F
tightened under it, a washer J on each corner hole of the board, the plate down over the tubes with its screws through
the board, then F and E from underneath (booklet step 13).

The tubes sit with the glass bottom about 4.5 mm above the board's underside; their height is set by eye in the jig,
the bottoms of the eight digits in one line (the glass varies from tube to tube).

The coin cell is fitted before the clocks are handed out (see ../README.md, bring-up step 5), so it's in before the standoffs.

Laser-cutting the whole set from one 300 × 300 sheet, with a calibration strip first: see `laser/README.md`.

Regenerate with `../../keyboards/.venv-cad/bin/python plates.py` (reads `tools/place5.py`, so it follows the board;
the tubes come from `iv3a.py`). Renders: `../../keyboards/.venv-cad/bin/python kicad_render.py
../hardware/iv3-clock.kicad_pcb OUTDIR` (KiCad's renderer on a throw-away copy of the board).
