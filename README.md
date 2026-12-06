# VFD tube clock with an Old School RuneScape XP tracker

An eight-tube IV-3A VFD clock. On its own it is a clock. Plugged into the PC that runs RuneLite, it follows the game:
XP to the next level counting down with every drop, a show for each level-up, a long one for a 99, and lights that
say when the character has stopped or is about to be logged out.

- `firmware/`: what runs on the clock (ESP32-C3, PlatformIO). The game part is `firmware/src/osrs.h`.
- `plugin/`: the RuneLite plugin that reports to the clock over USB.
- [CLOCK.md](CLOCK.md): the clock itself (circuit, buttons, pages, serial commands). [TUNING.md](TUNING.md): brightness
  limits, colours, how text is drawn on seven segments.
- [CLAUDE.md](CLAUDE.md): the map of the code for changing it, written for Claude Code and readable by people.
- Everything else (`hardware/`, `fab/`, `case/`, `manual/`, `tools/`, `art/`) is the clock's board, case and assembly
  booklet, as on the `main` branch.

## Setting up

The clock already has the firmware on it. The plugin is private (it is not on the Plugin Hub), so it runs in a
RuneLite started from this folder:

1. Install a JDK, version 11 to 21 (for example Eclipse Temurin 21).
2. Plug the clock into the PC with a USB-C data cable.
3. Start the game with `plugin/play.bat` (Windows; a shortcut to it on the desktop makes it one click) or
   `plugin/play.sh`. The first start downloads RuneLite. Each start fetches the current RuneLite, so it keeps working
   after the weekly game update.
4. Log in. With a Jagex account: the Jagex accounts button in RuneLite's sidebar, "Add Jagex Account", log in, pick
   the character, "Play Now" ([RuneLite wiki: Using Jagex Accounts](https://github.com/runelite/runelite/wiki/Using-Jagex-Accounts)).
   After that, `play.bat "Character name"` (put it in the shortcut) picks the character straight away.

The plugin is called **Tube Clock**. Its side panel (the green 8 in RuneLite's sidebar) says whether the clock is
connected, and it is looked for all the time, also at the login screen and when it is plugged in later. In the game,
`::clock` in the chat box says the same. On Linux the user has to be in the `dialout` group to open the port.

## What the clock shows

| In the game | On the clock |
|---|---|
| Logging in | The first time in a day: "Welcome to Old School RuneScape", then how far it is to 99 in everything: `101 TO GO`. Later logins: only the second part |
| An XP drop | The tracker, for two minutes after the last drop: the XP left to the next level on all eight tubes, counting down (`562.959`). The lights are the skill's cape, the same on both sides: the cape's colour under the six middle tubes, its trim colour under the two outer ones, with a flash on every drop. Six capes also show their emblem's colour under the two tubes in the very middle (Slayer's skull, the Hitpoints heart, Magic's hat, Runecraft's rune, Firemaking's flames, Woodcutting's tree) |
| The last drops before a 99 | The XP left counts down to nothing; the two outer lights beat faster and faster |
| A level-up | The old level stands (`LEVEL 96`), breaks up and fades out; out of black the new one arrives at full strength (`LEVEL 97`, the number brighter than the word). Then the skill's name, from level 50 fireworks, and the level beating on every tube, faster and faster. Some levels get a word after it. Then `TO 98` and the count to the next level |
| Level 99 | Its own show, about a minute. At once: `13.034.431` (it fills the eight tubes exactly), fireworks in 9s, and `MInInG99`. Then the game's own line ("Congratulations! You are now a master Miner"), the chat going wild, a drop party, more fireworks, `14 OF 24` with the lights as a bar of all the skills, and "Only 10 left" |
| The last 99 of all | After its show: a roll call of every skill in its cape's colours, the total level counting up to `2376`, Hans's words ("Oh very well done ... Taken you a while but I knew you could do it"), fireworks, and `2376` to end on |
| Nobody at the keys when a level comes | The show waits. `LEVEL 96` glows on the tubes, in turns with the tracker, until the mouse or keyboard is touched (or a button on the clock); then it plays. Level-ups, pets, diaries and quests queue up: one never cuts another short |
| The inventory fills up while training | `BAG FULL` |
| The character stops | The lights blink amber for 15 seconds, then glow slowly. Now and then, after a minute, "Nothing interesting happens"; after five minutes `0 PER HR` |
| The last minute before the idle logout | The lights blink; the last 30 seconds the tubes count down: `LOGOUT29`. Any click or key in the game starts the timer again. In a fight the game waits 20 minutes instead, and the timer follows that |
| Idle past the limit while something is hitting the character (AFK combat) | The two outer lights breathe amber: the logout comes the moment the hits stop |
| Logged out without asking (idle, the six-hour limit, a lost connection) | `LOG  OUT` in red until a button is pressed; after ten minutes the clock goes back to being a clock |
| Low hitpoints | The lights beat red |
| Dying | "Oh dear you are dead!" |
| A pet | The game's line for it (following, in the backpack, or a duplicate) and a long round of fireworks |
| A quest | "Quest done" with its name, and fireworks |
| An achievement diary | "Falador Hard diary done", `37 OF 48`, fireworks |
| A boss kill, a raid, a clue | "Vorkath 279", "Hard clues 12". Round numbers get a burst |
| A drop worth a million or more (kills, chests, raids, caskets) | Its name, then its value |
| A new collection log item | `CLOG`, then the item |
| A personal best | `PB 1.43` |
| A slayer task | The kills left are one of the tracker's numbers (`143 LEFT`); `SLAYED` when the task is done; `SUPERIOR` in red when one appears |
| Guardians of the Rift | `START 30` counting down to the game, then `GO`. When a portal opens: `PORTAL.SE` (where it is) with the lights beating |
| Hunter traps laid | The lights show the traps instead of the level, one light each from west to east: yellow waiting, green and beating when something is caught, red and blinking when it failed. Needs RuneLite's Hunter plugin on |
| A Forestry event appears nearby | Its name: "Rising roots", "Leprechaun", "Bees" ... |
| The birdhouses are ready | `BIRD RUN` (as RuneLite's Time Tracking remembers them) |
| The six-hour limit near | "6 hour log in 30" |
| Low prayer (off unless set) | The lights beat pale blue |
| Special attack bar full again | One cyan pulse on the last light |
| Arriving at a boss, raid, minigame or dungeon | Its name. Cities ("Hello Falador") can be switched on |
| A Grand Exchange offer completes | `GE DONE` |
| The cannon runs out | `CANNON` |
| Logging out | The session: time played, then the skill that gained most and how much. Then a clock again |

The tubes never switch off at night unless night hours are set in the panel; even then they stay lit while the game
is on.

**The tracker's buttons.** While logged in, UP and DOWN always belong to the tracker; a press brings it back if it had
given the tubes back to the clock.

- **UP** picks the skill; its name passes through the tubes. Each skill that has gained XP since login in turn, then
  `AUTO` again. A picked skill stays picked. `AUTO` follows whichever unfinished skill is gaining the most: on a
  Slayer task that is Slayer, not the Strength that comes with it (a skill at 99 is only shown while nothing below 99
  is gaining). It switches to any skill that is about ten drops from its next level, so Mining creeping up on 99
  during Runecraft gets the display for its last drops.
- **DOWN** picks the number: XP to the next level, total XP, XP to 99, XP an hour, time to the next level (`ETA`, shown as `2H14`),
  XP gained since login, kills left on the slayer task, and `LOG 4.32`: the minutes and seconds left before the game
  logs an idle player out. Which one the tracker starts with is set in the plugin's panel ("Shows"); the countdown
  to the next level is the default, the total counting up the usual alternative. A skill at 99 has nowhere to go and
  shows what it gained.
- **Hold DOWN** for a second: `HUSH`. The tubes stay a clock, shows wait, and the lights carry on with the skill's
  bar, idle and logout. Hold again: `LOUD`.

When the character counts as stopped: it was training or fighting (an animation, a target, an XP drop), and now
nothing has happened for the idle delay and for twice the usual gap between its XP drops. Walking away cancels it:
somebody who walks to the bank is playing.

## Settings

The clock has three buttons, so nearly everything is set in RuneLite, in two places.

**The side panel** (the green 8 in the sidebar) is the clock's remote control:

| Part | What is there |
|---|---|
| Top | Whether the clock is connected, and the serial port (a list to pick from; "Find it by itself" is right unless another ESP32 board is plugged in too) |
| XP tracker | The skill the tracker follows (the same as UP on the clock) and the number it shows (DOWN). A skill can also be picked in the game: right-click it on the skills tab, "Show on clock" |
| The clock | Set the time, zone, summer time, 12-hour display, tube brightness, light brightness and colour (the clock follows while a slider moves), strike, power-on show, the hours the tubes rest at night |
| Try it | A button for every show and alert |

The clock's own settings are read from the clock each time the panel is opened, and a change is sent at once and saved
by the clock. There is one copy of them, in the clock: what its buttons change shows up in the panel.

**The plugin's settings** (the cog on Tube Clock in the plugin list) decide what the game reports:

| Section | What is there |
|---|---|
| XP tracker | The number it starts with, how long it stays after the last XP drop, from which level a level-up gets fireworks, scrolling speed |
| Alerts | Idle delay and idle lines, logout warning, six-hour log, low hitpoints and prayer, special attack ready, inventory full, cannon, Grand Exchange, Hunter traps, game tick metronome |
| Events | Welcome, pets, quests, diaries, collection log, loot value, kill counts (every kill or every n-th), personal bests, slayer, Guardians of the Rift, deaths, places, cities, Forestry events, birdhouses |
| Connection | Set the clock's time when it is found, say in chat when the clock is found or lost, the serial port |

Two things in the game's own settings matter: new collection log items only show if "Collection log - New addition
notification" is on (chat message or popup), and loot from chests, raids and caskets needs RuneLite's Loot Tracker
plugin switched on.

The clock's buttons keep working for what a clock needs without a PC: SET steps through the faces and pages, holding
SET sets zone, date and time, and the brightness, colour and hour-format pages are still there ([CLOCK.md](CLOCK.md)).

Text that does not fit the eight tubes stands still for a second, scrolls, and stands still again at its end.

## Trying it without levelling

The side panel's "Try it" buttons, or in the game's chat box (`::clock` alone lists them):

```
::clock level Woodcutting 42
::clock 99 Fishing
::clock kc 279
::clock place Falador
::clock diary
::clock loot       (also clog, pb, rift, portal, traps, notraps, forestry, birds, task, task 143, idle, busy)
::clock pet        (also pet2, pet3, death, quest, login, login2, full, ge, cannon, kicked, superior, spec)
```

Without the game, from `plugin/`:

```
./gradlew simulate                           a short session: login, XP drops, a level-up, idling, a death
./gradlew simulate --args="99 Woodcutting"   the 99 show
./gradlew simulate --args="main"             a near-maxed account logs in and gets 99 Mining while training Runecraft
./gradlew simulate --args="time"             sets the clock's date and time from this computer
./gradlew simulate --args="O E PET"          any line of the protocol
```

## Changing the firmware

Install PlatformIO, then in `firmware/`: `pio run -t upload` flashes over the same USB-C port. The protocol between
plugin and clock is at the top of `firmware/src/osrs.h`.
