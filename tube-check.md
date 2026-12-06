# IV-3A tube bench check

Fill in the blanks (`___`) and tick the boxes. Most of it needs only a multimeter, calipers, an AA cell, a 9 V battery,
a 22 Ω resistor and clip leads. Sections 4 and 6 use the variable DC bench supply.

Date: ___
Number of tubes on hand: ___ (the board takes 8)

---

## 1. Look at every tube (no tools)

The silver mirror inside the top (the "getter") shows whether the tube is still sealed.
Silver or dark = good. Milky white = air got in, the tube is dead.

| Tube # | Glass OK? | Getter silver (not white)? | All 11 long leads + 1 short lead present? | Notes |
|---|---|---|---|---|
| 1 | | | | |
| 2 | | | | |
| 3 | | | | |
| 4 | | | | |
| 5 | | | | |
| 6 | | | | |
| 7 | | | | |
| 8 | | | | |
| spare | | | | |

## 2. Measure the tube (calipers)

The tubes are soldered straight in (no sockets), so this is just a record. The holes are 0.7 mm (plated) for the 11 leads, 1.1 mm (bare) for the short lead.

| What | Value | Why it matters |
|---|---|---|
| Lead diameter, tinned part (mm) | ___ | Must be under ~0.55 mm to thread the 0.7 mm holes (expected ~0.375 mm). |
| Lead diameter, second tube (mm) | ___ | Check they're all similar |
| Lead length, longest (mm) | ___ | Needs to reach through the 1.6 mm board plus the spacer height. |
| Short (cut) lead length (mm) | ___ | The board has a bare unplated hole (no socket) for the short lead inside a silkscreen square, so it just needs to fit through a 1.1 mm hole. |
| Tube glass diameter, widest point (mm) | ___ | Tubes sit 13 mm apart. Must be under 13 mm. |
| Tube height, glass only (mm) | ___ | For the case design |
| Lead circle diameter, centre to centre (mm) | ___ | Expected about 5.2 mm |

## 3. Pinout check (one tube is enough)

Steps (also in the main README, "Checking one tube"):

1. **Filament:** measure ohms between neighbouring leads. Only one pair reads tens of ohms. That pair is the filament
   (expected: leads 7 and 8).
2. **Heat it:** put the AA cell across those two leads through the 22 Ω resistor.
3. **Light everything:** connect the 9 V battery minus to a filament lead and 9 V plus to all ten other leads twisted
   together. The whole "8." should glow green.
4. **Find the grid:** of the two leads next to the filament pair, unhook one at a time. The one that makes the whole
   digit go dark is the grid (expected lead 9).
5. **Direction:** feed 9 V plus only to the grid and the lead next to it on the side away from the filament.
   Only the bottom-right segment should light (expected segment c, lead 10).

Results:

- [ ] Filament pair found. Cold resistance: ___ Ω
- [ ] Whole digit lights with 9 V
- [ ] Grid lead found
- [ ] With the digit facing me, the grid lead sits: ___ (expected: facing me, just right of centre)
- [ ] Looking down from above, the leads after the grid run: clockwise / counter-clockwise (expected: counter-clockwise)
- [ ] Bottom-right segment lit in step 5: yes / no. If no, which segment lit: ___
- [ ] With the digit facing me, the short lead sits: ___ (expected: right side, slightly to the back)

## 4. Filament current (every tube)

The board feeds each filament from 5 V through a 200 Ω resistor (and a 0 Ω link). That assumes the filament is 36-43 Ω
when hot, giving about 21 mA and 0.76-0.88 V. A tube nearer 28 Ω hot would only get about 0.6 V and look dim.
**Do this for all 8 tubes plus the spare before the boards arrive**: if any read well under 36 Ω, the 200 Ω
resistors for those positions can be swapped for a smaller value.

Use the bench supply on the two filament leads only (no resistor needed):

1. Set the current limit to 60 mA and the voltage to 0 V. Connect to the filament leads.
2. Turn the voltage up slowly to each value below. Wait 30 s at each one, then read the current from the supply.
   If the supply's current display is coarse, put the multimeter in series on its mA range.
3. Don't go above 1.2 V.

| Filament voltage (V) | Tube A current (mA) | Tube B current (mA) |
|---|---|---|
| 0.60 | ___ | ___ |
| 0.70 | ___ | ___ |
| 0.85 (datasheet value) | ___ | ___ |
| 1.00 | ___ | ___ |

Then, for every tube, set exactly 0.85 V and read the current after 30 s:

| Tube # | Current at 0.85 V (mA) | Hot resistance = 0.85 / current (Ω) |
|---|---|---|
| 1 | 23.1 | 36.8 |
| 2 | 21.85 | 38.9 |
| 3 | 21.8 (vertical; 24.9 horizontal before a tap, clip contact) | 39 |
| 4 | | |
| 5 | | |
| 6 | | |
| 7 | | |
| 8 | | |
| spare | | |

| What | Tube A | Tube B |
|---|---|---|
| In a dark room at 0.85 V, does the filament glow orange? (should be barely visible or not at all) | ___ | ___ |

Measured 2026-10-29 (3 of 40 tubes): 37-40 Ω hot, so R31-R38 stay 200 Ω (0.78-0.83 V on the board).

## 5. All segments, every tube (9 V test)

Same hookup as step 3. Tick if every segment and the dot light evenly.

| Tube # | All segments + dot light? | Even brightness? | Any flicker or dark spots? |
|---|---|---|---|
| 1 | | | |
| 2 | | | |
| 3 | | | |
| 4 | | | |
| 5 | | | |
| 6 | | | |
| 7 | | | |
| 8 | | | |
| spare | | | |

## 6. Brightness and current vs voltage (bench supply)

This tells us how much current a lit tube draws, which sets the load on the 60 V supply and the driver chip.

Hookup: heat the filament with the AA cell + 22 Ω resistor (step 2), because the bench supply is needed for the
high side. Bench supply minus to the filament lead that goes to the AA cell's minus. Supply plus to the grid and
all segments twisted together. Set the current limit to 20 mA first, start at 0 V and turn it up.
Keep it at or below 27 V. This is steady DC; the clock pulses the tubes at higher voltage for 1/8 of the time.

| Voltage (V) | Current, whole "8." lit (mA) | Brightness (dim / OK / bright) |
|---|---|---|
| 9 | ___ | ___ |
| 12 | ___ | ___ |
| 18 | ___ | ___ |
| 24 | ___ | ___ |
| 27 | ___ | ___ |

At 24 V, one segment only (grid + that segment on the supply plus, all other segments left loose):

| What | Value |
|---|---|
| One segment lit, current (mA) | ___ |
| Grid only, no segments, current (mA) | ___ (should be about 0) |
| Room light: is 24 V steady easy to read? | ___ |

## 7. Anything else noticed

___
