# Tuning findings

What looked right on the first finished clock (2026-12-05), so nobody has to find it again. The firmware defaults in
`firmware/src/main.cpp` follow these.

## Tubes

- **Supply 70 V, brightness 9 of 9.** Tried from 60 V up on the `U` page: 70 V at full brightness looked best and is
  the default (`VDEFAULT`, `level`). Both are the top of the range: 70 V is the top of the IV-3A's 50–70 V pulsed
  range and level 9 is its 1/10 duty rating.
- At 70 V the margin against ghosting is at its smallest (see the bring-up notes in the README): in a dark room, with
  one digit lit, unlit segments must stay dark. If they glow, step the voltage down on the `U` page.
- At power-on the digits take a little under a second to reach full brightness while the filaments warm up. Normal.

- A 9 is an 8 without its lower left segment. Fireworks drew random sparks over the tubes that were flashing the
  level, and every spark that landed on that one segment turned a 9 into a dim 8: "99" read "88". It looked like
  ghosting in the tube and was the software. In a show about a number, sparks on a tube use only the segments of
  that tube's digit (`acts::spark()`).

## Dim lights and flicker

The lights run at a few counts of the LED's 255, so a dim colour is often less than one count on some channel. That
fraction is made by switching the last count on for one, two or three frames in four (`updateLeds()`). With a frame
every 5 ms the pattern repeated 50 times a second and dim colours (a black cape's body, the faint part of an effect)
visibly flickered. The frames now come as fast as the main loop turns, about 640 a second, so the pattern repeats
about 160 times a second; `?` prints the measured rate. The LED's own PWM is inside the LED and cannot be changed.
If a colour still flickers: take the `delay(1)` out of `loop()` (about 1000 frames a second), or keep that colour at
whole counts.

## Tube life

- Catalogue data for the IV-3A give a minimum operating life of 10,000 h (eandc.ru and rudatasheet.ru, citing
  СД3.031.002ТУ; one shop lists 3,000 h). That is a guaranteed floor, not an expected life. Common green VFDs are
  quoted at about 30,000 h to half brightness, newer ones 40,000–100,000 h.
- A clock running 24/7 does 8,760 h a year, about 6,900 h with the 01:00–06:00 night-off window.
- VFDs fade rather than fail, and segments that are lit most fade first (here the two dashes and the tens-of-hours
  tube). 70 V at level 9 is the fastest-ageing setting; a lower level or a longer night-off window stretches it.

## Lights under the tubes

The tubes are not bright, so the lights compete with them for attention at any ordinary LED level. Light brightness
is set on the `L` scale: level n drives the LEDs at (n / 100)² of `LED_MAX` (128 of 255 counts).

| L level | LED counts (of 255) | Use |
|---|---|---|
| 15 | about 3 | default: the steady glow for a clock that sits on a desk all day (`LED_DEFAULT`) |
| 20 | about 5 | ideal for anything you watch for a while: effects, the set-mode blink (`LED_FX`) |
| 25 | 8 | absolute cap, short peaks only; nothing in the firmware goes above it (`LED_CAP`) |

- **Colour: hue 139**, a green with a little cyan, close to the VFD phosphor (`ledHue`). The first tries were a warm
  orange (0x401800 at half scale: far too bright, wrong colour) and a cyan of r 0, g 28, b 16 (still too bright, too
  blue).
- At 3–8 counts an 8-bit LED has almost no steps left, so the firmware works in quarter counts and spreads the
  fraction over four 5 ms frames. Without that, hue and brightness can only move in coarse jumps at these levels.
- Effects are written against the cap: a full-scale colour in an effect is level 25, steady parts are scaled to
  level 20 (`FX_STEADY`).

## Clock

- The RX8130 gained about 5 s in 8 days on the coin cell (about 7 ppm) with its digital offset off. Within the part's
  tolerance; the offset register can trim it.

## Text on seven segments

Letters come from David Madison's LED-Segment-ASCII table (MIT licence), copied into `firmware/src/seg7_ascii.h`: one
byte per printable ASCII character, bit 0 = segment a ... bit 6 = g. `glyph(c)` looks a character up, `textFrame()`
centres up to eight characters, `marqueeFrame()` shows a longer text.

**How well each letter reads** (10 = unmistakable, 1 = unreadable without context), in its better case:

| Grade | Letters | Why |
|---|---|---|
| 10 | E H L P U | Exactly the printed letter |
| 9 | A C F J b d c h o u | The printed letter, or its small form |
| 8 | n r t Y | Small forms everyone knows from calculators and clocks |
| 7 | G S O I i | Readable, but G lacks its bar, S is a 5, O is a 0, I is the left half of a 1 |
| 6 | q | Close to a 9 |
| 4 | Z g | Z is a 2; a small g is a 9 (so `glyph()` always draws the capital) |
| 3 | K V | K is an h with a roof; V is identical to U |
| 2 | M W X | M is a roof over two feet, W a floor under two posts, X is identical to H |

Identical shapes: U = V, H = X, S = 5, Z = 2, O = 0, I = l, g = 9, and small m = small w.
`glyph()` picks the better case by itself for g, l, e, a, R, N, Q, m and w, whatever the source text says, so a
sentence written normally ("Hello Falador") comes out as `HELLO FALAdor`.

**Choosing words.** The clock's own words (labels, alerts, tags) are picked from letters graded 7 and up:
`HOUrS`, `dAtE`, `tO GO`, `tOtAL`, `EtA`, `SLAYEr`, `bAG FULL`, `HUSH`, `GrAtS`, `Only 10 left`. A word with K, M,
V, W or X is replaced by one without where a natural one exists: `tIME` became `HOUrS`, `tASK` `SLAYEr`, `QUIEt`
`HUSH`, `Gz` `GrAtS`, `XP WAStE` `0 PEr HOUr`, "more to go" "left", "complete" "done". What stays as it is: names
(the skills, places, bosses, Christmas), lines quoted from the game, and `LEVEL`, which every seven-segment display
spells `LEUEL` and everybody reads.

- Case picks the shape, so mixed case is deliberate: c, h, n, o, r, u read better small; A, E, F, H, L, P, U as
  capitals.
- Scrolling at 250 ms a tube is about as fast as it stays readable.
- Text longer than eight characters scrolls, but never from the first instant: its first eight characters stand still
  for a second so the eyes can find the text and start reading, then it moves, and its end stands still again
  (`marqueeFrame()`). Text that enters from a dark display at full speed is read too late.
- A sentence reads better than a lone word with a weak letter in it: the eye gets a run-up.
- `R` on the serial port prints the eight bytes on the tubes, which is how texts are checked without watching the
  clock.
- A 9 is an 8 without its lower left segment. Fireworks drew random sparks over the tubes that were flashing the
  level, and every spark that landed on that one segment turned a 9 into a dim 8: "99" read "88". It looked like
  ghosting in the tube and was the software. In a show about a number, sparks on a tube use only the segments of
  that tube's digit (`acts::spark()`).
