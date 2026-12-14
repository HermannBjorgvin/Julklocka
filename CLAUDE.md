# Working on this clock

Notes for Claude Code and other coding agents. [README.md](README.md) is the map of the project (folders, circuit,
buttons, serial commands); [TUNING.md](TUNING.md) holds what was learned on the finished clock (brightness limits,
colours, text on seven segments). This file is the rules.

## The board (`hardware/`)

- KiCad's files (`.kicad_sch`, `.kicad_pcb`, `.kicad_pro`, the libraries in `hardware/lib/`, the library tables) are
  not text to edit. They are object graphs with UUIDs and cross-references, and a text edit breaks them. Every change
  goes through the Konnect MCP server's tools; `tools/konnect_mcp.py` is a small client for sending it a batch of
  calls from a script. Reading the files and exporting from them (`kicad-cli`) is fine.
- Ask the owner before anything that writes into `hardware/`. The board may be open in KiCad, or another agent may be
  working on it.
- `tools/design.py` is the single source of truth for parts and nets. The schematic and the board are generated and
  checked against it; a change starts there.
- This is one-shot hardware: boards are ordered assembled and cannot be patched cheaply. A doubt about the design is
  settled before ordering, from datasheets, by calculation or by simulation. "Check it at bring-up" is not an answer.
- The order files in `fab/` come from `tools/make_fab.sh`. The order notes (`fab/README.md`) state facts about the
  board. They do not tell the manufacturer how to do their work, and they do not ask for paid extras (inspections,
  special processes) unless the owner asked for them. Only the owner talks to the manufacturer.

## Firmware (`firmware/`)

- Build and flash from `firmware/` with PlatformIO: `pio run -t upload` (the board's own USB-C port).
- The serial commands are listed at the top of `firmware/src/main.cpp`. `R` prints what the tubes show, the lights and
  each tube's brightness, and `?` the settings: a change to what the clock displays is checked by reading it back,
  not by assuming.
- A show can be watched without the clock: `firmware/sim/` builds the firmware itself against stand-ins for the
  hardware and steps its clock by hand. `g++ -std=gnu++17 -w -Ifirmware/sim/stubs -o sim firmware/sim/sim.cpp`, then
  `./sim carol | python3 firmware/sim/sheet.py out/carol` writes contact sheets (a frame every 150 ms: segments, each
  tube's brightness, the lights) and a transcript. The pages without an end take a length and a clock:
  `./sim fireside 20 78 52` runs the hearth for 78 s from second 52 of a minute (the usage is at the top of `sim.cpp`).
- The whole clock runs there too: `./sim ui < script` runs `setup()` and `loop()` against a pretended RTC, a
  settings store, the three buttons and the serial port, and prints the tubes as text (the commands are at `ui()` in
  `sim.cpp`). Setting the clock and stepping through the pages are tried there before they are flashed.
- `firmware/src/tzdata.h` (the time zones) and `firmware/src/features.h` (what a build includes) are generated:
  `firmware/tools/make_tzdata.py` (the list of zones is at its top) and `firmware/tools/make_features.py`. A change
  starts in the script, in `firmware/features.json` or in `firmware/picks.json` (what this build leaves out). After a change to the zone code, `./sim tz | python3 firmware/tools/check_tz.py`.
- The limits in the code are there for the parts: the tubes' duty and supply voltage (the comments at `LEVEL_TICKS`
  and the tube supply), the lights' ceiling (`LED_MAX`, `LED_CAP`). Read [TUNING.md](TUNING.md) before moving any of
  them.
- Text on the tubes: seven segments draw some letters well and some badly. Choose words from the letters that read
  well (the grades are in TUNING.md), and let a text longer than eight characters stand still for a second before it
  scrolls.
- Shows use brightness as well as segments and colour: tubes and lights swell, fade and beat rather than sit at full.
  The eight lights are laid out the same on both sides of the middle.

## Case and booklet

- `case/`: the acrylic plates and the 3D model, as build123d scripts; `case/out/` and `case/laser/` hold what they
  generate (the DXF and SVG files a laser cutter takes). `case/README.md` has the stack-up and the hardware.
- `manual/`: the assembly booklet. `manual/build.sh` builds `manual.html` and the PDF from the CAD model.

## Writing

- Documents describe the clock as it is, not how it got there, so they stay true.
- No boilerplate warnings. Say what matters for this board (the tube supply is 70 V) once, where it matters.

## Running the tools elsewhere

Several scripts carry absolute paths from the machine they were written on (`/home/hermann/Documents/iv3-clock`,
a Python environment with build123d, the Konnect binary). Change those first. Freerouting's jar
(`tools/freerouting/`, version 2.5.0) is not in the repository; download it from the Freerouting project.
