# IV-3A eight-tube VFD clock
<img width="1600" height="840" alt="image" src="https://github.com/user-attachments/assets/309857a7-d89b-45f8-b176-d368aeeaaf19" />

2-layer board, 118 × 46 mm, every part on the top side. Bottom silkscreen: a snowflake with "Christmas 2026" /
"From: Hermann" under it (behind the coin cell), "Designed for IV-3A VFD tubes" and "Power: USB-C 5V 1A". Top
silkscreen: part outlines and the SET / UP / DOWN names, no part labels.

A USB-C powered clock for eight Soviet IV-3A (ИВ-3А) 7-segment VFD tubes, with the tubes soldered
straight into the board (no sockets, to save ~$66 a board). PCBWay assembles everything else; Hermann solders the tubes.

| Folder | What |
|---|---|
| `hardware/` | KiCad 10 project (`iv3-clock.kicad_pro`), custom library in `hardware/lib/`, autorouter files in `hardware/route/` |
| `firmware/` | PlatformIO / Arduino firmware for the ESP32-C3 |
| `case/` | The acrylic case: build123d scripts, the plates as DXF / SVG / STEP, the laser sheet ([case/README.md](case/README.md)) |
| `manual/` | The assembly booklet (`julklocka-assembly.pdf`) and the scripts that build it |
| `art/` | The silkscreen art (the snowflake and the lettering on the bottom of the board) |
| `fab/` | PCBWay order files (Gerbers, BOM, pick and place, schematic PDF, top assembly drawing) and order notes |
| `tools/` | `design.py` (parts and nets, single source of truth), `place5.py` (placement), `ses_apply.py` (Freerouting result to Konnect calls), `maze.py` (maze router for the last few connections), `make_bom.py`, `make_fab.sh` (order files), `asm_copy.py` (labels for the assembly drawing), `silkart.py` (bottom silkscreen art), `konnect_mcp.py` |

## Circuit

- **Power:** USB-C (5 V only, 5.1 kΩ on CC1/CC2), 1.1 A polyfuse (F1) then an SMF5.0A TVS (D10) on its output, so an
  over-voltage charger trips the fuse instead of cooking the diode; USBLC6 ESD on D+/D-. Worst case about 0.5 A: filaments ~170 mA, tube supply ~130 mA at full brightness, ESP32 ~25 mA, LEDs up to ~0.15 A at the firmware's half-brightness cap.
- **Logic:** AP2112K 3.3 V regulator, ESP32-C3-WROOM-02-N4 (native USB: flash and serial over the same USB-C port).
- **Radio:** the module's PCB antenna hangs over a 17 × 6.2 mm board cut-out (CUT1, a board-only footprint) with no
  copper on any layer within 5 mm either side (ANTENNA rule area). That is less than Espressif's 15 mm and the slot has
  a 2 mm strip of board above it, so Wi-Fi added later should work across a room but with less range than a module at
  the board edge. Keep metal (screws, standoffs, a metal case) away from that corner: use a nylon standoff and screw in hole H2.
- **Tube supply:** set in firmware, 50 to 70.3 V and 70 V by default (60 V until the first finished clock: 70 V at full brightness looked best), the top of the IV-3A datasheet's 50-70 V for pulsed
  (multiplexed) drive (20-30 V when lit continuously). Noritake gives brightness ∝ V^2.5 × duty; on a real tube 17 V
  steady looked OK and 24 V brilliant, and 60 V at our 1/8 duty lands in that range (brightness level 7 of 9 ≈ 22 V
  steady). A TPS61170 boosts 5 V to HV_MID (about a third of the output: C35 100 nF right at the diode, C9 1 µF;
  PMEG6010CEH 60 V diode D1) and a two-stage charge pump on its switch node triples that: C25 1 µF and BAV99 D11 make
  HV_X2 (C26 100 nF), C34 100 nF and BAV99 D14 make +HV (C22 470 nF at the driver, C11 100 nF). So the chip's 40 V
  switch only sees ~24 V plus ringing even at 70 V out. Feedback: 1.229 V × (1 + 562 k / 10 k) = 70.3 V at full scale;
  the firmware lowers it with a 100 kHz PWM on HV_EN (IO8), which the TPS61170 uses to scale its reference (+HV =
  70.3 V × duty), ramping changes slowly (an ESP32 reset lets R5 pull CTRL high, a step back to full scale through
  the chip's 180 µs reference filter). Serial command "V 65" sets 65 V (50-70.3 V, saved). Switch-pin peak 28-34 V
  in running, start-up, ESP32 reset and replug (hand analysis from the datasheets; cycle-by-cycle ngspice with
  DC-bias-derated caps and the layout's switch loop, 8.5 nH, pessimistic 10 nH with 2 ns edges, gives ~33 V);
  dip when a digit lights ~2-3 %. The switch loop
  is kept short on the board: D1 lies under U5 and C35 sits on its cathode with its ground 1.5 mm from U5's ground pin.
  Over-voltage clamps (the TPS61170 has none): D15 + D16 (39 V + 43 V, 2 %) from +HV and D12 (30 V) from HV_MID feed
  the feedback pin through R40 (1 kΩ). If R14 fails open, +HV stops at 82-85 V (HV5812: 80 V, 90 V absolute
  maximum; 100 V capacitors); if a pump diode or the +HV path opens, HV_MID stops at 29-33.4 V instead of climbing
  until the switch breaks down. In
  normal running the zeners sit ≥ 4.6 V below their minimum and their leakage is well under a microamp (each µA would
  lower +HV by 0.56 V). Compensation 22 kΩ + 47 nF (zero 154 Hz, crossover about 15-30 kHz): it keeps
  margin with the error amplifier's own roll-off (500 kHz crossover with 5 pF on COMP) and the pump's output pole. Brightness is set by how long each digit is lit
  (BLANK); the supply voltage sets the ceiling.
- **Driver:** HV5812 (20 outputs, 80 V), multiplexed. Its logic runs on 5 V and needs 3.5 V for a high, so the
  ESP32's DIN, CLK, STROBE and BLANK go through four 74AHCT1G125 buffers on 5 V (U8-U11, TTL inputs). R17 holds BLANK
  high (all outputs off) while the ESP32 resets. Segments a..g, dp on HVOUT2-9, grids of tubes 1-8 on HVOUT19-12 (the
  tube-facing row, picked for clean routing); the other outputs are unused. Firmware: `GRID_OUT` and `segWord()`. The
  firmware never lights a grid with no segments. The multiplexing interrupt and everything it reads run from RAM, so the display keeps
  running while settings are written to flash. Brightness level 9 is 10.4 % duty per tube (IV-3A pulsed rating: duty
  1/10). The segment and grid nets have their own
  netclass (HVsig, 0.25 mm clearance).
- **Filaments:** each tube has its own pair: a 0 Ω link from 5 V to lead 7 and 200 Ω (0.5 W anti-surge 0805) from
  lead 8 to the common return, which an AO3400 (FIL_EN, IO21) switches to ground. Two real tubes measured 20 and
  23.5 mA at 0.85 V (36-43 Ω hot), so 5 V / (~40 + 200) Ω ≈ 21 mA and 0.76-0.88 V per tube whatever the number of
  tubes plugged in (a shared return resistor would overdrive the remaining tubes when some are missing).
  Ghosting: putting all the drop below the filament lifts lead 8 to ~4.15 V above ground, the most a 5 V-only board
  can give. A switched-off grid or anode (HV5812 output low, ~0 V) is then ~4.15 V negative to the cathode. Futaba
  quotes ~2 V cut-off at 28 V anodes, which scales to ~4 V at our ~58 V, so unlit digits should stay dark. Timing
  ghosting is ruled out by design: new digits are shifted in while BLANK is high and every slot ends with a dark 50 µs
  tick, while the driver's outputs settle in ~2 µs.
- **Clock:** Epson RX8130CE (built-in crystal, 5 ± 23 ppm at 25 °C: worst case about a minute a month, trimmable in
  3 ppm steps with its digital offset register) with CR2032 backup (MYOUNG MY-2032-16 clip) through 1 kΩ, charging off. VDD is fed
  from +5 V through 8.2 kΩ (R10) and Schottky D13 into its own 1 µF (C29): at unplug it must fall slower than 1 ms/V
  (behind D13 it only drains at the RTC's 1.5 µA), and at power-up and every replug it must rise slower than 1 ms/V yet
  reach the detector within 10 ms/V. R10 · C29 = 8.2 ms gives 1.25 ms/V at the fastest corner and ≤7.8 ms/V at the detector;
  a 3.3 V feed can't meet both at the tolerance corners. VDD sits at ~4.9 V, VIO on 3.3 V (Epson allows either
  order); RSVSEL=1 (2.7 V detector). Chosen over the RV-3028-C7 (±1 ppm) because that had no stock anywhere in Oct 2026.
- **LEDs:** eight SK6812-EC20 RGB LEDs (2.0 × 2.0 mm, top emitting), one in the middle of each tube ring, shining up
  into the tube base. Chained right to left (the first LED is under the right-hand tube, next to the ESP32), data from
  IO20 through a 74AHCT1G125 (3.3 V to 5 V) and 33 Ω. Firmware caps them at half brightness. A 4.7 kΩ pull-down holds
  the data line low (idle) while the ESP32 is in reset; each LED has its own 100 nF (0402, inside the ring), plus 10 µF
  for the chain.
- **Buttons:** SET / UP / DOWN on the right-hand edge (side-push, metal tabs grounded), BOOT and RESET in the middle
  of the board, between the driver buffers and the ESP32.

ESP32-C3 pins: IO0 SET, IO1 UP, IO2 DOWN, IO3 SCL, IO4 DIN, IO5 STROBE, IO6 CLK, IO7 BLANK, IO8 HV_EN (tube-supply PWM, pulled up,
it is a strapping pin), IO9 BOOT, IO10 SDA, IO18/19 USB, IO20 LED data, IO21 FIL_EN. The RTC interrupt pin is not wired to the ESP32 (the firmware polls the RTC).

## Tube pinout (from the ИВ-3А datasheet drawing)

| Lead | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Function | b | a | g | f | e | d | filament | filament | grid | c | dp | none |

Leads sit on a 5.3 mm circle at 30° steps. The board fans them out to a 10 mm ring: 11 plated holes (1.5 mm pads, 0.7 mm
holes: lead 0.375 mm + the usual ~0.3 mm, snug but easy to thread; the leads solder in directly) plus a bare 1.1 mm unplated hole for the short lead 12, marked by a
square on the silkscreen; tubes are 13 mm apart and numbered N1-N8 left to right. Checked on
real tubes (Oct 2026): filament leads 7/8 are front-left of centre and the short lead (12, about 7 mm long) is on the
right, so the numbering runs counter-clockwise seen from above. The digit faces almost straight at the grid lead (9),
so the footprint's lead pattern is drawn 12° clockwise (seen from above) from the datasheet layout, putting lead 9
about 3° right of dead front and the digits square to the viewer. The footprint sits at 0° on the board.

Lead 12 is the tube's index wire: not connected inside (the datasheet table and Russian pinout pages say "не
подключен, обрезан", not connected, cut short), cut at the factory to show orientation. It is not soldered: hole 12 is a
bare unplated hole inside a silkscreen square, so the assembly guide can say "short lead into the square". A tube turned one position
off would put a filament lead on a grid or segment, so check the short lead before soldering.
Soldering the tubes: fit all eight, set them to the same height with a spacer (a strip of card or a printed jig
between board and glass; the LED under each tube shines into the glass base, so leave a few mm), solder one lead per
tube, check they stand straight and level, then solder the rest from the bottom and trim. The 0.7 mm holes hold
the leads fairly straight; let the solder flow through to the top. The LED and its 0402 cap sit inside each ring on the top side,
under the tube: solder from the bottom and keep the iron off them. The leads carry up to 70 V when running.

Tube measurements: glass 10.15 mm diameter, 33 mm tall including the tip, first segment ~9 mm above the glass bottom,
digit about 9.5 × 6.5 mm, leads 0.375 mm, about 36 mm long.

### Checking one tube (10 minutes: a 1.5 V AA cell, a 9 V battery, a 22 Ω resistor, a multimeter, clip leads)

1. **Filament:** measure between neighbouring leads. The only pair that reads a few tens of ohms is the filament
   (leads 7 and 8). Every other pair reads open.
2. **Heat it:** connect the AA cell across those two leads through the 22 Ω resistor (about 30 mA).
3. **Light everything:** connect the 9 V battery minus to a filament lead, and the 9 V plus to all ten other
   leads twisted together. The whole digit "8." should glow green.
4. **Find the grid:** the two leads next to the filament pair are the grid (9) and segment d (6). Unhook them one
   at a time. The one that makes the whole digit go dark is the grid, lead 9.
5. **Check direction:** reconnect everything, then feed 9 V plus only to the grid and to the lead next to the grid
   on the side away from the filament. Only the bottom-right segment (c, lead 10) should light.
6. **Tell me two things:** where lead 9 sits relative to the side you read the digit from, and whether, looking
   down on the top of the tube, the numbers 9, 10, 11 run clockwise or counter-clockwise. The board currently
   assumes lead 9 faces the reader (just right of centre) and 9, 10, 11 run counter-clockwise seen from above.

The holes are 0.7 mm, sized for soldering the leads directly; Mill-Max sockets would not fit them.

## Firmware

```
cd firmware
pio run -t upload      # flashes over the clock's USB-C port
pio device monitor     # 115200: "?" prints the date, time and every setting
```

A short press on SET steps through the pages; UP / DOWN act on the page that is showing.

| Page | Shows | UP / DOWN |
|---|---|---|
| time | `HOUrS` for a moment, then `HH-MM-SS` | move the clock one second forwards or back (drift trim) |
| datetime | `dAtE`, then the time, with the date for two seconds in every ten | the same |
| countdown | "Seconds until Christmas 2026" passes through, then the seconds left for 20 s, and again | |
| `SEt tIME` | `SEt tIME` and `And dAtE`, turn about: setting the clock | start (the same as holding SET) |
| effects | light show, sparkle, fireworks, wave, rain, snake, slots, the grand show, the Christmas show, A Christmas Carol, The Little Match Girl, The Grinch, The Nutcracker | in the shows: skip 10 s forwards / back |
| `HEArtH` | a fire; the time glows in its embers as each minute turns | throw a log on / look at the embers |
| `SnO.GLObE` | snow that settles in the shape of the time | shake it |
| `CAndLES` | the Advent candles, and the time by their light | light one more / put one out |
| `FrOSt` | the time behind a pane that frosts over | thaw it |
| `SLEIGH` | a sleigh over a street of eight houses | |

The first three are the faces: the one in use is saved and comes back at power-on and after `SEt tIME` has been
left alone for 30 s.

Hold SET for 1 s (or press UP or DOWN on `SEt tIME`) to set the clock. SET goes to the next step, UP / DOWN change
what is showing:

| Step | The tubes show | UP / DOWN |
|---|---|---|
| zone | one of thirty, west to east round the world: `EAStErn`, `ICELAnd`, `LOndOn`, `PArIS`, `tOKYO` | UP: the next one to the east. DOWN: to the west. Hold to keep going |
| hours | `24 H` or `12 H` (12-hour: no leading zero, the last decimal point is PM) | the other one |
| year, month, day | the date, the part being set blinking | change it (hold to repeat) |
| hours, minutes | the time, the part being set blinking | change it (hold to repeat) |

After the minutes it is all saved. If the date or the time was changed, the clock starts from it at seconds = 0; if
only the zone or the hour format was, it runs on undisturbed. 30 s without a button leaves without saving.

The zones are a world-time watch's ring: a well-known place for each hour, the half hours a traveller meets, North
America's zones by their own names, UTC, and Iceland (London's time without its summer time). By their offset from
UTC in winter:

| | | | |
|---|---|---|---|
| −11 `PAGOPAGO` | −4 `AtLAntIC` (Halifax) | 0 `UtC` | +5:30 `dELHI` |
| −10 `HOnOLULU` | −4 `CArACAS` | 0 `ICELAnd` | +6 `dHAKA` |
| −9 `ALASKA` | −3:30 `St JOHnS` | 0 `LOndOn` | +7 `bAnGKOK` |
| −8 `PACIFIC` | −3 `rIO` | +1 `PArIS` | +8 `bEIJInG` |
| −7 `MOUntAIn` | −2 `GrEEnLAnd` | +2 `AtHEnS` | +9 `tOKYO` |
| −6 `CEntrAL` | −1 `AZOrES` | +3 `IStAnbUL` | +9:30 `AdELAIdE` |
| −5 `EAStErn` | | +4 `dUbAI` | +10 `SYdnEY` |
| | | +5 `KArACHI` | +11 `nOUMEA` |
| | | | +12 `AUCKLAnd` |

Each is a zone of the IANA tz database (`PArIS` is Europe/Paris) with that zone's summer time, so there is no
summer-time setting. A place that is not in the ring takes the entry that keeps its time: `PArIS` for Stockholm
or Berlin, `bEIJInG` for Singapore. `GrEEnLAnd`, the one name longer than the eight tubes, stands still for a second,
moves along to its end, stands there and starts again; names do not blink (the lights under them do). The date and
time offered after the zone are the clock's own, as that zone has them: a clock that was right needs only SET
pressed through. The zone also decides the order of the date and the countdown: in the zones of the USA (`PAGOPAGO`
to `EAStErn`) `12-24-26` and Christmas Day 00:00, everywhere else `24-12-26` and Christmas Eve 18:00.

The RTC runs on UTC and the zone's offset is added for the display, so a change of zone or of season never rewrites
the clock and a power cut cannot apply one twice. The zones are in `firmware/src/tzdata.h`, which
`firmware/tools/make_tzdata.py` writes from its list and the tz database on the computer it runs on (now 2026f):
each zone's rule as numbers, the spans of time in which the database's tables differ from the rule, worked out
twelve years ahead, and for every other zone of the database the entry whose time is closest to its own (a clock
saved as Europe/Stockholm comes up as `PArIS`). `sim tz | firmware/tools/check_tz.py` checks every zone's offset, day by day for those twelve years, against
Python's `zoneinfo`.

**Christmas.** From the countdown's target until the end of 26 December (in the USA zone: Christmas Day) the clock
celebrates. The moment the countdown reaches zero, and on every hour after it, the 43-second Christmas show plays in
place of the strike: snow that piles up in the decimal points, eight candles, "Merry Christmas", candy-cane stripes,
a tree with baubles and a star, fireworks, then the time. In between, the time and datetime faces wear red and green
lights with a gold twinkle and snow in the decimal points, and every five minutes one of the scenes plays for a few
seconds. The countdown face plays the scenes in a loop, then aims at the next year. `J 1` makes the clock behave as
if it were Christmas until the next power-on (with a scene every minute), `P 17` plays the show once.

**A Christmas Carol** (the page that opens with `CHr.CArOL`, or `P 18`; seventeen minutes) tells Dickens's story,
all five staves, the way a magic lantern would. A narrator's sentences pass through the tubes, some hundred and ten
of them, many close to the book ("Old Marley is dead as a doornail", "secret and solitary as an oyster", "Are there
no prisons", "and decrease the surplus population", "I forged this chain in life yard by yard", "Be happy in the life
you chose", "Go buy coal before you dot another i Bob Cratchit"); between them stand pictures made of segments and
light, and what is said aloud stands still as a title card (`bAH`, `HUMbUG`, `bLESS US`). A match lights the two
candles at the ends. Scrooge's coins pile up while Bob has one coal, a single red point; Marley's eyes look out of
the door; he drags his chain in under candles turned blue. The clock then plays the clock: 00-59-58, 00-59-59,
01-00-00, and it strikes. One stroke brings the Ghost of Christmas Past (the boy alone, his sister Fan, a dance,
Belle's name going out letter by letter), two the Present (a giant two tubes wide with Scrooge a small stroke beside
him, the eight Cratchits as eight upright strokes with Tiny Tim a decimal point over one gold light, Ignorance and
Need under the robe), three, each fainter, the last: the darkness itself coming in from the right, a dead man who is
a level line where the living are upright, Tim's place empty, a name cut into a stone, `tOO LAtE` guttering out.
After the longest dark of the show: `nOt` `tOO LAtE` at the first full brightness of the evening, bells, `HA HA HA`,
the prize bird, Bob late by the clock, the small light back in its place, `GOd` `bLESS US` `EVErYOnE`, and last the
seconds left until Christmas, counting down. The sentences use no V, W, X or Z (Fred is "his sister's son", Want is
Need). The scenes and what each motif stands for are in `firmware/src/carol.h`.

**The Little Match Girl** (the page that opens with `MAtCH.GrL`, or `P 19`; ten minutes) is Andersen's
tale told the same way, nearly all of it, in sixty sentences. The street is dim and frost-blue, with snow falling
through the segments; she is a small upright stroke who walks in from the left, loses her slippers to two coaches,
is passed by people who do not stop, and sits in the one unlit place between houses whose windows glow. Each match
is struck with Andersen's own `rItSCH` and a white flare under the two middle tubes, and whatever is on the tubes
while it burns is seen by its light: bright in the middle, dim towards the ends, flickering, drawing in as the match
burns down. In that light come the iron hearth, the roast goose (a 2, which hops off its dish and comes to her), the
Christmas tree; its candles rise up through the tubes the way the snow fell and stay at the top as stars, and one
falls across the whole display. The fourth match shows her grandmother, a tall stroke beside the small one; she
lights the whole bundle, the lights turn white and the tubes reach full brightness for the only time, and the two
strokes rise out of the top of the display. Night and its stars, a red sunrise that goes out from the middle and brings the houses out of the dark, people standing round, what no one saw, and last the seconds left of the old
year, counting down. The
sentences use no K, V, W, X or Z, so the grandmother is Granny and nothing is "warm" or "dark". See
`firmware/src/match.h`.

In all four shows (the grand show, the Christmas show and the two stories) UP and DOWN skip ten seconds forwards and
back; holding one keeps going.

At power-on a 30-second ceremony runs: an ember beats under the middle tubes, three attempts to catch (the third
holds), the glow spreads outwards, a spin-up that accelerates into racing digits, black, then the time in a flash of
white light, with a coda in which the lights pulse more softly with each tick (any button skips it). `W 2` plays the
92-second grand show at power-on instead: the same story with fireflies on the decimal points, a rope wave, rain and
lightning, a snake, a rave and fireworks in the middle; `W 1` is the ceremony, `W 0` nothing. On the hour the clock
strikes: the time spins in, then one pulse of gold light per hour (`C 0` never, `C 1` on the hour, `C 2` every minute
for showing it off).

Serial commands (115200): `T hh:mm:ss` and `D yyyy-mm-dd` set the local time and date, `Z PArIS` or `Z Europe/Paris` the
zone (`Z` alone prints it, `Z ?` lists them; another zone of the tz database gets the entry closest to it), `M 12` / `M 24` the hour format, `B 1..9` tube brightness, `V volts` the tube supply,
`G 0..25` and `H 0..359` the lights, `U 1..4` every light that many times up the brightness scale until the next
power cycle (for trying them behind a cover), `L tube r g b` one light's colour, `F tube r g b seconds` a flashing light,
`N from to` the hours the tubes are off, `C`, `W`, `J` as above, `P n` jumps to a page, `K 1` / `K -1` press UP / DOWN,
`K 0` presses SET and `K 2` holds it, `R` prints what the tubes and lights show
as hex, `X hh` lights a segment pattern on all tubes for 5 s, `?` prints everything.

**Leaving things out.** `firmware/features.json` lists what a build can do without: two of the faces, the
`SEt tIME` page, each effect, story and Christmas page, the strike, the power-on show and Christmas on the faces.
`firmware/tools/make_features.py` writes `firmware/src/features.h` from `firmware/picks.json`, the choices this
firmware is built from (`{"keep": {"sparkle": false}}`; what it does not name is kept; `make_features.py all`
keeps everything). What is left out is not compiled in: SET passes over its page, `P n` refuses it, and `?` lists
it. Left out now: Sparkle, Slots, the Christmas show, The Grinch, The Nutcracker, the snow globe, the candles, the
frosted pane, the sleigh and the strike on the hour. `firmware/tools/picker/` holds the
page on which the choices are made: `build.py` records a few seconds of every feature from the simulator and writes
the page, which saves each choice as it is made and gives them as that JSON.

Defaults: tube brightness 9, 70 V, lights 15 at hue 139; why, the brightness limits of the lights and how text is
drawn on seven segments are in [TUNING.md](TUNING.md). The tubes can rest at night: `N 1 6` switches them off from 01:00 to 06:00 (`N 0 0` = never,
the default); during those hours the first button press only wakes the display for 30 s. Until the time has been set once (or after the coin
cell is removed with USB unplugged) the display blinks.

**The Grinch** (the page that opens with `GrInCH`, or `P 20`; nine and a half minutes) retells Dr. Seuss's story of
the Grinch who stole Christmas in the clock's own plain words, with none of the book's verse. The hill is the two
tubes on the left, cold blue; the city is the six on the right, faint houses. The Grinch is a tall stooped figure in
a sour green light that turns red once he has cut his coat, and in his own tube, in every picture of him, his heart
is a faint point beating twice. While he robs, an ember glows under each house he has not come to and it is black
behind him; everything goes up and out of the top of its tube, the tree last. Cindy Lou is a very small rose light,
and as it goes out his heart beats once, aloud. On the hilltop he listens until the display is black. Then, with no
word from the narrator, one very small light comes out, hers; the others gather round it, the song goes along them
as light, climbs
the hill, and when it reaches him his heart answers. Its light grows from his tube out over the city, and the tubes
reach full brightness for the first time. He rides down blasting a toy horn; the tree comes back first, with the
small light behind him and his heart beating aloud again; at the feast his dog and Cindy Lou sit next to him. "This year it has to stop" returns as "No
one can stop it", over the seconds left until Christmas. No K, V, W, X or Z in any sentence.

**The Nutcracker** (the page that opens with `nUt.CrACK`, or `P 21`; ten and a half minutes) is the ballet. Clara is
an upright stroke in a rose light, the gift a small faint one in a red coat. At twelve the clock plays the clock
(23-59-57 to 00-00-00) and counts its strokes; the tree rises round the two of them, she becomes small, and the toy
is as tall as she is, and still a toy. Red eyes in the dark; he comes alive and fights at the front of the line,
with the March's fanfare over the soldiers, and is pushed back until he stands almost alone; her shoe; then,
unannounced, the rose of her ribbon flares under him and his red turns to gold. He is a prince only until the bell
tolls 7, and Clara asks for a long night. The flurries waltz in three; in the Land of Sugar the clock strikes before
every dance, the two of them stand in what is left of the gold, and one tube of it goes out with a flicker of red.
The dances have cards (`COCOA`, `COFFEE`, `tEA`, `CAndY`), then the Fairy. At six nothing goes out: her rose comes
up under both of them, and she begs for one last dance, the Waltz of the Flowers. From four o'clock on, morning
comes in under the right-hand tubes. At seven the room's last gold goes, and then his coat's; she wakes in the
plainest light of the show with "a little painted soldier" in her lap, as the gift was first called, and one of her
shoes is gone. It ends on the seconds left until the bell tolls twelve again.
The clock has no voice, so the music is played as light. The eight tubes are a keyboard, three keys to a tube on
its bottom, middle and top bar; the note being played is bright with a light under it, and the notes still ringing
are faint. Notes are the level bars, which leaves the uprights for dancers: tin soldiers step under the March, the
Fairy is one small stroke standing on whichever key is sounding, and the flowers sway in three. The March, the Dance
of the Sugar Plum Fairy and the Waltz of the Flowers are played note for note in their own time (the tubes are at
full brightness only once, when the strings come in); the other dances are their rhythm, their register and a
colour each. The music is in `firmware/src/nut.h` as lists of notes. The Sugar Plum Fairy,
the Trepak and the Waltz do not keep a metronome's time: each has a table of where the beats fall in one orchestral
performance, and the lights follow it, so that recording laid under a film of the clock stays in step.

**The five Christmas pages** (the last five on SET, `P 22` to `P 26`) have no end; each stays until SET. They are
drawn in two brightnesses per tube: the firmware loads a tube a second time within its slot, so some of its segments
go out early and are fainter than the rest (`ghost[]` in `main.cpp`, `faint()` in the shows). That gives a picture a
near and a far.

- `HEArtH`: a fire, highest in the middle, with bright roots, faint tongues and sparks over a bed of coals, and its
  light under the tubes. It keeps the minutes. As each one turns the flames sink and the time glows in the embers,
  every tube breathing by itself; then a new log lands with a thud and a burst of sparks, catches, blazes, and burns
  down again. UP throws a log on, DOWN looks at the embers.
- `SnO.GLObE`: faint snow falls through all eight tubes. Where it settles it turns bright and stays, and it only
  settles in the shape of the hours and minutes, each digit building from the bottom up. When a digit changes, its
  snow slides off and the new one snows in. UP or DOWN shakes the globe, and so does the full hour.
- `CAndLES`: the four Advent candles on the end tubes, wax faint and flame bright, as many burning as the calendar
  says: one from the first Sunday of Advent, one more each Sunday, all four from the fourth and for the rest of the
  year. Those that have burned on three Sundays are short. The time stands between them and is only as bright as the
  candlelight that reaches it, so it is dim and lopsided with one candle and bright with four. A draught bends the
  flames now and then. UP lights one more, DOWN puts one out, with a wisp of smoke.
- `FrOSt`: the time behind a window pane. Ferns of frost creep in from both ends, crystal by crystal, while the
  digits behind them dim and disappear; as the minute turns, a warm coin is pressed to the glass, as Kay and Gerda
  do in The Snow Queen, and the pane thaws from the middle with a copper light and a drop of meltwater on each
  decimal point. UP or DOWN presses the coin.
- `SLEIGH`: a street of eight houses, every other one with a chimney, a lit window under each. The windows go dark
  one by one; stars; a sleigh and two reindeer cross the roofs behind a red light, gold dust after them, and
  something drops down every chimney and lies by the door. Dawn, and the street wakes in red, green and gold. 46 s,
  round and round.

**Filming the clock.** The tubes are lit one after the other 208 times a second, which a video camera shows as
flicker. Serial `Y 1` adds four dark ticks to every refresh so it is exactly 5 ms (200 Hz); with the camera's shutter at
1/100 or 1/50 s every frame then holds a whole number of refreshes and the tubes are steady, at any frame rate. `Y 0`
(or a power cycle) goes back. While filming before Christmas Day, the Match Girl counts the seconds left of the year as
if it were Christmas Day.

## When the boards arrive (bring-up checklist)

1. Before fitting tubes: USB-C in. Unflashed, the supply sits at its full scale: +HV ~70 V (C22), HV_X2 ~47 V (C26),
   HV_MID ~24 V (C9). Nothing gets warm. With a scope (≥ 500 MHz, ground spring at U5's GND): the SW pin (U5 pin
   4) should peak at ≤ ~34 V, at plug-in, and when re-plugged 3-8 s after unplugging.
2. Flash the firmware: +HV goes to the saved setting, 70 V by default ("V" in the serial monitor or the `U` page changes it). Check the LEDs show the right colours with no flicker (the LED timing is
   900/300 ns for a 1 and 300/900 ns for a 0, from the SK6812-EC20 datasheet). If no serial port shows up, hold
   BOOT, tap RESET, release BOOT, flash, then tap RESET.
3. Solder one tube first and check it in the power-up test, then solder the other seven. Every segment and the dot
   must light on every tube. Clean the flux off the tube joints with IPA (the segment and grid pads sit 0.25 mm from
   other copper at up to 70 V). In a dark room, with one digit lit, the other tubes must stay fully dark: the cathode
   bias (~4.15 V) is only just above the ~4 V cut-off estimate at 60 V, and the cut-off rises with the supply. Try
   higher settings ("V 65", "V 70") the same way; if unlit segments glow faintly, go back down until they stay dark.
4. Filaments: with tubes fitted, measure the voltage across each filament (leads 7-8). Expect 0.76-0.88 V. If one is
   much lower, that tube's filament is lower in resistance than planned (see tube-check.md section 4).
5. Clock battery: set the time, fit a CR2032 (+ side up; wipe the flux off the round contact pad with IPA first). Parts next to the clip
   block the planned slide-in from the board end: lift the clip's strap just enough and fit the cell from the other
   side (Hermann fits the cells before the clocks are handed out; the booklet has no coin-cell step). The clip has no end stop: centre
   the cell over the round pad and don't push it on against D15/D16 just past the clip (+HV, 70 V). Unplug USB for a few minutes, plug back in. The time must have kept
   going. If not, type "?" in the serial monitor: it prints RTC registers 1Dh-1Fh, 31h and 1Dh as it was at boot. 1Fh
   must read 14 (INIEN on: battery switchover; RSVSEL), 1Eh 00 (clock running), and "coin cell low" at the end means
   the CR2032 is below 2.4 V. 31h (low-cell check) is write-only in Epson's manual: 01 or 00 are both fine. In the boot
   value, bit 04 (RSF) set with bit 02 (VLF) clear means USB power dropped and the cell kept the clock going; bit 02
   set means the clock stopped (cell missing or flat). 20 and 08 are flags the clock doesn't use, 80 means the cell
   was below 2.4 V, and "--" means the RTC never answered at boot.
