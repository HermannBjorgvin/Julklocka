# Tube clock + RuneLite plugin

Two programs that talk over USB serial. The plugin reports game events; the clock decides what to show.

```
plugin/    RuneLite plugin, Java 11, Gradle        game events -> "O ..." lines on the serial port
firmware/  ESP32-C3, Arduino on PlatformIO, C++17  lines -> tubes and lights
```

## Commands

```
cd plugin   && ./gradlew run                  RuneLite with the plugin (needs JDK 11-21; Gradle 8.10 does not run on newer)
cd plugin   && ./gradlew simulate             plays a session to the clock without the game (see Simulator.java)
cd plugin   && ./gradlew compileJava compileTestJava
cd firmware && pio run                        build
cd firmware && pio run -t upload              flash over the clock's USB-C port (/dev/ttyACM0, COMx)
```

## The protocol

One text line per event, all starting with `O `. The list with every line's meaning is the comment at the top of
`firmware/src/osrs.h`; `TubeClockPlugin.java` repeats it. Keep the two in step.

Adding an event end to end:
1. Plugin: subscribe to the RuneLite event in `TubeClockPlugin.java` and `link.send("O E NAME")`.
2. Clock: add a branch in `osrs::startEvent()` that fills `line[]`, adds scenes and calls `play()`.
3. Add it to `::clock` if it should be testable from the chat box (anything unknown is already sent as `O E <WORD>`).

## Plugin

- `TubeClockPlugin` subscribes to the game's events and reports. `ChatLines` turns a chat message into a protocol line
  (all the patterns are there); `ChatLinesTest` checks them against the game's wording as RuneLite's and Dink's own
  tests have it (`./gradlew test`). Add the real message to the test before changing a pattern.
- `ClockLink` owns the serial port (jSerialComm) on its own thread; nothing may block the client thread. `start()`
  looks for the clock every 3 s whether or not anything is sent, reads its answers four times a second, and reports
  `State` (SEARCHING, CONNECTED, BUSY, NO_SUCH_PORT) through `onState`. With several ESP32-C3 boards plugged in it
  takes the one that answers `?` like the clock. `disconnect()` lets go of the port (plugin disabled).
- `ClockPanel` is the side panel: connection state, the clock's own settings, the tracker's skill and number, test
  buttons. It parses the clock's answer to `?` (two lines printed in `handleSerial()` in `main.cpp`: change them
  together) and sends the clock's ordinary serial commands. `./gradlew panel --args="panel.png"` draws it into a
  picture without starting RuneLite.
- `TubeClockConfig` holds only what the plugin decides or the clock keeps in RAM (`O S ...`). Do not put the clock's
  saved settings there: RuneLite posts a change for every key when a profile is switched, and the defaults would be
  written onto the clock.
- Sync: the clock forgets everything when it restarts or hears nothing for 20 s. The plugin sends `O K` every 8 game
  ticks; the clock answers `O ?` when it knows no skills, and the plugin then sends settings, name and every skill
  again (`resync`). The same happens after each connect and each login.
- A session ends (`O E LOGOUT`) at the login screen, and also when a hop lands on other stats (another account hash
  or `RuneScapeProfileType`: Leagues, Deadman, beta worlds). For two ticks after logging in or hopping
  (`settleTicks`, set at LOGGING_IN / HOPPING only: LOGGED_IN also follows every region load), stat changes are sent
  as `O I` (as it stands), never `O X` (a drop), so the arriving stats cannot look like level-ups.
- Idle, the logout timer and the six-hour warning follow RuneLite's Idle Notifier; XP an hour follows XP Tracker;
  event detection follows the Screenshot, Chat Commands and Loot Tracker plugins and Dink. When something misfires in
  the game, read how those do it first.
- The plugin only reads game state and reports it. It must never send input to the game.
- jSerialComm contains native code, which the Plugin Hub does not accept. A Hub version would have to reach the clock
  over the network with RuneLite's OkHttp client instead (the ESP32-C3 has Wi-Fi; the firmware does not use it).
- `Places.java` is generated from RuneLite's Discord plugin (region id -> place name; that enum is not public).
  `Diaries.java` lists the 48 diary varbits.
- Run in the game so far: nothing but the client starting with the plugin loaded. On the first real session check:
  the stat burst at login and after a hop, the chat lines (the tests cover their wording, not that the game still
  sends them), loot, the collection log popup, "Show on clock" on the skills tab, and on Windows whether opening the
  port restarts the clock (the power-on show would play). On Linux it does not. `clearDTR()` / `clearRTS()` before
  `openPort()` is not the cure: tried on Linux, it restarts the clock every time (the chip resets on RTS raised with
  DTR low, and clearing passes through that). If Windows restarts it, the fix belongs in the order the two lines are
  set, or in the firmware (`W 0` makes a restart quiet).
- `HunterTraps` reads the traps from RuneLite's own Hunter plugin (found through `PluginManager`; its trap class is
  not public, so the state comes by reflection and the feature switches itself off if that ever fails). Birdhouses
  are read from the Time Tracking plugin's saved values. The rift portal is the object 43729 or the direction text in
  the minigame's interface (746, 28), as the Guardians of the Rift Helper plugin finds it. Forestry events are the
  objects and NPCs RuneLite's Woodcutting plugin notifies about.
- Not built, with what RuneLite offers for each: farming timers (Time Tracking keeps them in the RS profile config),
  random events (an NPC whose target is the player), actions left (`XpTrackerService.getActionsLeft`), combat
  achievements (Dink's `CombatTaskNotifier` pattern), XP milestones past 99, the pet's name, purple lights for a raid
  unique.

## Where a setting belongs

The clock has three buttons; RuneLite has a settings panel. So:
- A setting about the game goes in `TubeClockConfig` only. If the plugin can act on it by not sending something, do
  that. If the clock has to know a value (scroll speed, how long the tracker stays), add a key to `O S <key> <value>`
  in `osrs::command()` and to `sendGameSettings()`; the clock keeps these in RAM and gets them at every connect.
- A setting of the clock itself (brightness, colour, zone, strike) already has a serial command and is saved by the
  clock. The panel's "The clock" section sends that command when the value changes in the panel
  (`onConfigChanged`), never at connect, so it does not undo what was set with the buttons.
- Do not add pages to the clock's SET cycle for game settings.

## Firmware

- `main.cpp` is the whole clock in one file: display multiplexing, lights, RTC, buttons, pages, shows, serial
  commands. `osrs.h` is included into it near the end, so it sees everything above. [CLOCK.md](CLOCK.md) describes
  the hardware and every page and serial command.
- Hooks in `main.cpp`: `handleSerial()` passes `O ` lines to `osrs::command()`; in `loop()`, on the three faces,
  `osrs::run()` may take the display before the face draws, and `osrs::overlay()` adds idle / warning / tick after.
- Tubes: `frame[8]`, one byte per tube, bit 0 = segment a ... bit 6 = g, bit 7 = decimal point. `glyph(c)` gives a
  letter, `FONT[d]` a digit, `textFrame()` centres up to 8 characters, `marqueeFrame()` shows a longer text: its
  start stands still for a second, then it scrolls, then its end stands still. Text is not limited to eight
  characters, but it must never start out moving.
  Seven segments cannot draw K, M, V, W, X properly. Before adding a word to the clock, read the grades in
  [TUNING.md](TUNING.md) and pick one made of letters that read well; names and lines quoted from the game stay.
- Lights: set `fxLedOn = true` and `fxLed[i]` (0xRRGGBB, tube 0 is the left one). A channel at 0xFF is the brightest
  the firmware allows (`LED_CAP`); anything that stays on for long should be scaled with `dimmed(colour, FX_STEADY)`.
  The limits and why are in TUNING.md.
- Shows are lists of scenes: `void scene(int t, int dur, bool enter)` draws one frame for time `t` (ms) into
  `acts::f` / `acts::bright` with `acts::seg()` and the lights with `acts::led()`. `acts::playScenes()` runs a list.
  `osrs::startLevel()` and `osrs::start99()` are the examples to copy; `acts::fireworks`, `acts::rave` and
  `acts::finale` (ends on the time) can be reused in any list.
- `acts::stamp` is the number a show is about (a level). `acts::full(i)` is what a tube shows when a scene flashes it
  "full": every segment normally, the stamp's digits while one is set. Use it instead of `0x7F` in new scenes.
- A tube can show two brightnesses at once: `acts::faint(i, segments, brightness)` puts segments in a second,
  fainter set (`ghost[]` in the display interrupt). A dimmed decimal point (`fxDot[]`) is the same mechanism, so a
  tube uses one or the other.
- Shows can be watched without a clock: `firmware/sim/` builds `main.cpp` against stand-ins and steps its clock by
  hand; `sheet.py` turns the output into contact sheets (the usage is at the top of `sim.cpp`).
- After a level-up show the tracker comes back on that skill (`showSkill`); other shows return to whatever was there.
- The serial receive buffer is 4096 bytes (`Serial.setRxBufferSize` in `setup()`): the plugin sends all skills in one
  burst at login (up to 1.5 kB), and the default buffer dropped lines.
- The tracker shows no letters: `number8()` puts the number on all eight tubes (points after every third digit) and
  `skillLights()` says which skill. Lights are always laid out the same on both sides: the cape's body colour under
  the six middle tubes, its trim under the two outer ones, and for capes whose
  emblem has a colour of its own (Slayer's skull, the heart of Hitpoints, Magic's hat, Runecraft's rune,
  Firemaking's flames, Woodcutting's tree) that colour under the two in the very middle. The colours in `SKILLS` were read off the trimmed capes'
  pictures on the OSRS wiki (body and trim), made vivid for LEDs; a black cape or trim is a dim light, and `accent()`
  swaps a black trim for white where a show needs the trim to stand out. There is no progress bar: one on the lights
  was lopsided, one on the decimal points took the thousands separators away. The driver can still dim a tube's
  decimal point on its own (`fxDot[i]`, in `main.cpp`); nothing uses it at present.
- Skill names, colours, the "<skill> 99" frames and the 99 lines: the `SKILLS` table in `osrs.h`. A skill name that is not in it still works.
- Level words (`nICE` at 69, "92 is half of 99", `1 tO GO` at 98, `GrAtS` on the tens): `osrs::tagFor()`.
  Idle lights and texts, the logout warning: `osrs::overlay()`. The idle blink and the last 30 s of the logout
  warning run at the lights' cap on purpose: they are alarms, and short.
- Brightness is half of a show. Scenes set `acts::bright[i]` (each tube's share, 0..255) and the share passed to
  `dimmed()` for each light, and nothing stands at one level for long: a text gets `wave()`, the number that matters
  stands brighter than the word beside it, a hit comes out of `acts::dark`, what leaves fades. `R` on the serial port
  prints the brightness of every tube and light, which is how a show is checked without watching it.
- Shows that must not be lost (level-ups, 99s, pets, diaries, quests) go through `osrs::queue`: `enqueue()` a `Req`,
  `build()` turns it into scenes when its turn comes. They wait while `away` is set (nobody at the keys). Smaller
  news (`startEvent`, `showCount`, `showPlace`, `welcome`) is dropped while anything is playing or waiting.
- `osrs::service()` runs on every pass of `loop()` (link time-out, stale news); `osrs::run()` only on the three
  faces. A show takes over the clock's shared show state (`acts::t0`, `acts::stamp`) with its first frame, not when
  it is built, so news arriving during the power-on show or on another page disturbs nothing.
- Times are kept as `stamp(millis())`, which is never 0, so 0 can mean "never".

## Testing without watching the clock

The clock answers on the same serial port (115200 baud). `R` prints the eight bytes on the tubes and the eight light
colours; `?` prints the time, every setting and a line of tracker state; `P 0` ends a power-on show and goes to the
time face. A test is: send `O ...` lines, send `R`, compare. `O D <skill> <level>` plays a level-up without changing
any numbers beyond creating the skill if the clock has not heard of it. Only one program can read the port's
answers at a time, so close RuneLite (or disable the plugin) first.

# The board, the case and the booklet

The rest of the repository is the clock itself. [CLOCK.md](CLOCK.md) is its map (folders, circuit, buttons, serial
commands).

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
