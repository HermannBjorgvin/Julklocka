// Old School RuneScape on the clock. Included by main.cpp (one translation unit: everything above it there is visible).
//
// The RuneLite plugin (../../plugin) writes lines to the clock's USB serial port. All of them start with "O ":
//   O K                     still here; sent every few seconds while logged in. Silence for 20 s = back to a plain clock.
//                           The clock answers "O ?" when it knows no skills (it restarted or timed out): send them again
//   O I <skill> <level> <xp>  a skill as it stands (sent for every skill after login): remembered, nothing shown
//   O X <skill> <level> <xp>  a skill after an XP drop: the tracker comes up; a higher level than before = level-up
//   O A 0|1                 the character went idle (1) or is busy again (0)
//   O B 0|1                 nobody at mouse or keyboard for a while (1) or somebody is (0): shows wait for 0
//   O W 0|1|2               warning: off, low hitpoints (the lights beat red), low prayer (pale blue)
//   O T                     one game tick (0.6 s), when the plugin's metronome is on
//   O L <seconds> <warn>    seconds until the game logs an idle player out (in a fight: the 20-minute limit; -1 = not
//                           known). warn 1 = close enough to say so; 2 = idle past the ordinary limit, and only being
//                           hit keeps the character logged in (the two outer lights breathe amber)
//   O E <event>             LOGIN (full welcome), LOGIN2 (short), LOGOUT, KICKED (logged out without asking), DEATH,
//                           PET / PET2 / PET3 (following / in the backpack / a duplicate), QUEST,
//                           FULL (inventory), GE (an offer completed), CANNON (out of ammo),
//                           SUPERIOR (a superior slayer monster appeared), TASK (the slayer task is done),
//                           PORTAL or PORTAL.SE (Guardians of the Rift: a portal opened, and where), BIRDS (the
//                           birdhouses are ready),
//                           SPEC (special attack energy is full)
//   O J <kills>             kills left on the slayer task (0 = none); the task being done is O E TASK
//   O G <seconds>           Guardians of the Rift: the game starts in so many seconds (0 = it started)
//   O H <minutes>           the six-hour limit logs the player out in so many minutes
//   O M <kind> <n> <text>   news with a text: CLOG (a new collection log item), LOOT (n = its value), PB (a personal
//                           best; the text is the time)
//   O Q <name>              a quest completed, with its name
//   O N <name>              the character's name, spaces as underscores
//   O C <count> [<what>]    a kill or completion count the game just announced: "Vorkath 279"
//   O P <kind> <name>       arrived somewhere: kind C city, B boss, R raid, M minigame, D dungeon; F = a Forestry
//                           event appeared. Spaces as underscores
//   O Y <done> <name>       an achievement diary completed: how many of the 48 are done now, and "Falador_Hard"
//   O D <skill> <level>     play the level-up for that skill and level (for trying shows)
//   O F <skill>|AUTO        the skill the tracker follows, as UP picks one (from the plugin's side panel or the
//                           game's skills tab)
//   O U <states>            the player's Hunter traps, one letter each from west to east: O open, F full, E empty
//                           (failed), T in between; - = none. One light per trap; repeated every few seconds
//   O S <key> <value>       a setting of the game part: scroll (ms per tube), track (seconds the tracker stays),
//                           idletext 0|1, fireworks (from which level a level-up gets them, 0 = never), view (the
//                           number the tracker shows: 0 to the next level, 1 total XP, 2 to 99, 3 an hour, 4 time to
//                           the level, 5 gained, 6 slayer task, 7 logout timer)
// <skill> is the name RuneLite uses, one word: Attack, Woodcutting, Runecraft ... A name not in SKILLS still works.
//
// What the clock does with them, on the time, datetime and countdown faces:
//   tracker    after an XP drop, for two minutes: a number on all eight tubes (a point after every third digit) and
//              the skill in the lights. No letters. The lights are the skill's cape, the same on both sides: the
//              cape's colour under the six middle tubes, its trim under the two outer ones; every drop is a flash.
//              UP picks the skill (its name passes through); it stays picked. AUTO follows whichever unfinished skill
//              gains most (a skill at 99 only while nothing below 99 is gaining) and switches to any skill that is
//              about ten drops from its next level. DOWN picks the number (see O S view); the plugin's panel sets
//              which one it starts with. Hold DOWN for a second: quiet (the tubes stay a clock, the lights carry on).
//              In the last drops before a 99 the two outer lights beat faster and faster.
//   level-up   a burst, the skill, "LEVEL 42", from level 50 fireworks; some levels get a word after it (see tagFor).
//              Wherever these shows would flash every segment, the tubes flash the level instead (acts::stamp)
//   99         its own show (see build99): the number, fireworks, the skill, the game's words, how many are done;
//              the last 99 of all adds the maxed ending (see buildMaxed)
//   Level-ups, 99s, pets, diaries and quests wait in a queue: one never cuts another short, and while nobody is at the
//   keys (O B 1) they wait, announced by a still frame, until somebody is. Smaller news is dropped while a show runs.
//   idle       the lights blink for 15 s, then glow slowly; now and then a line from the game
//   logout     the last minute before the idle logout the lights blink, the last 30 s the tubes count: "LOGOUT29".
//              Logged out without asking: "LOG  OUT" in red until a button is pressed
//   warning    the lights beat red
//   events     death, login and smaller news each get their line; logging out gets a summary of the session
// While the plugin is connected the tubes stay on through the night-off hours (osrs::awake).
namespace osrs {
constexpr int MAX_SKILLS = 28;
constexpr uint32_t LINK_MS = 20000;
// Set from the plugin's panel ("O S <key> <value>", sent at every connect): kept in RAM, these are the defaults.
int stepMs = 250;             // scroll: scrolling speed, ms per tube
uint32_t trackMs = 120000;    // track: how long the tracker stays after the last XP drop (sent in seconds)
bool idleTexts = true;        // idletext: the lines that show while idle
int fireworksFrom = 50;       // fireworks: level-ups from this level on get fireworks (0 = none)
constexpr uint32_t GOLD = 0xFFB020, RS_RED = 0xFF1808, RS_YELLOW = 0xFFE000, AMBER = 0xFFC040;
constexpr uint32_t MAX_XP = 200000000u;

// name as RuneLite sends it, up to three letters, the name as shown (longer than eight letters: it scrolls), the
// colours of the skill's trimmed skillcape for the lights (the cape's body, then its trim), eight characters that say
// "<skill> 99", and what the game calls a player at 99 ("Congratulations! You are now ..."; nullptr = not known
// here, the show then says "Your X level is now 99"). The case of the letters picks the better-looking seven-segment
// shape (see TUNING.md).
// The colours are read off the capes' pictures on the OSRS wiki and made as vivid as lights under a tube need: the
// hue is the cape's, a dark cape is a dim light (Slayer's black body, Thieving's and Hunter's black trim), a pale
// one a bright light. Many trims are the same gold; the bodies tell those skills apart. The last value, where there
// is one, is the colour of the emblem in the middle of the cape (Slayer's skull, the heart of Hitpoints): the two
// middle lights take it. Only for emblems with a colour of their own; a grey fist or anvil would only muddy the cape.
struct Known { const char *name, *abbr, *label; uint32_t colour, trim; const char *hero, *master; uint32_t emblem; };
const Known SKILLS[] = {
    {"Attack", "Att", "AttACK", 0xC81000, 0xFFB000, "AttACK99", nullptr},
    {"Defence", "dEF", "dEFEnCE", 0x5070FF, 0xFFF0C0, "dEF   99", nullptr},
    {"Strength", "Str", "StrEnGtH", 0x00C050, 0xFF1800, "Str   99", nullptr},
    {"Hitpoints", "HP", "HItPOIntS", 0xE0E0E0, 0xFF1000, "HP    99", nullptr, 0xFF1000},  // the red heart
    {"Ranged", "rnG", "rAnGEd", 0x70B000, 0xD05010, "rAnGEd99", nullptr},
    {"Prayer", "PrA", "PrAYEr", 0xFFFFFF, 0xFFC000, "PrAYEr99", nullptr},
    {"Magic", "MAG", "MAGIC", 0xFFD890, 0x3030FF, "MAGIC 99", "a master of Magic", 0x3030FF},  // the blue hat
    {"Cooking", "COO", "COOKInG", 0x9020C0, 0xC81000, "CHEF  99", nullptr},
    {"Woodcutting", "Wc", "WOOdCUttInG", 0xA06828, 0x20B030, "LOGS  99", "a master of Woodcutting", 0x20B030},  // the green tree
    {"Fletching", "FLE", "FLEtCHInG", 0x008888, 0xFFB000, "FLEtCH99", nullptr},
    {"Fishing", "FSH", "FISHInG", 0x70A8FF, 0xFFB000, "FISH  99", "a master of Fishing"},
    {"Firemaking", "FM", "FIrEMAKInG", 0xFF6000, 0xFFC800, "FIrE  99", nullptr, 0xFFD000},  // the yellow flames
    {"Crafting", "CrA", "CrAFtInG", 0xA05018, 0xFFB000, "CrAFt 99", "a master of Crafting"},
    {"Smithing", "SMI", "SMItHInG", 0x484630, 0xFFB000, "SMItH 99", "a master Smith"},
    {"Mining", "MIn", "MInInG", 0x505048, 0x40B0FF, "MInInG99", "a master Miner"},
    {"Herblore", "HEr", "HErbLOrE", 0x00B010, 0xFFC000, "HErb  99", nullptr},
    {"Agility", "AGI", "AGILItY", 0x1818C0, 0xC01810, "AGI   99", "a master of Agility"},
    {"Thieving", "tHI", "tHIEVInG", 0xB040A0, 0x141014, "tHIEF 99", nullptr},
    {"Slayer", "SLA", "SLAYEr", 0x242020, 0xD00800, "SLAYEr99", "a master of Slayer", 0xE0D0A8},  // black, red trim, and the skull's bone in the middle
    {"Farming", "FAr", "FArMInG", 0x108018, 0xA0E060, "FArM  99", nullptr},
    {"Runecraft", "rC", "rUnECrAFt", 0xB0B0A8, 0xFF9000, "rC    99", "a master Runecrafter", 0xFF7000},  // the orange rune
    {"Hunter", "HUn", "HUntEr", 0x807848, 0x201808, "HUntEr99", "a master Hunter"},
    {"Construction", "COn", "COnStrUCtIOn", 0xD0A868, 0xE08810, "COn   99", "a master of Construction"},
    {"Sailing", "SAI", "SAILInG", 0x2070D0, 0x905030, "SAIL  99", nullptr},
};

struct Skill {
  char name[16], abbr[4], label[16], hero[9];
  uint32_t colour, trim, emblem;  // emblem: 0 = none
  const char *master;
  uint8_t level;
  uint32_t xp, startXp;     // startXp: XP when first heard of since login, for "gained"
  uint32_t firstGainAt, lastGainAt;  // stamp() of the first and last XP drop since login; 0 = none yet
  uint32_t stretchAt, stretchXp;     // when this stretch of training began and the XP then: XP an hour is counted from here
  uint32_t lastGain;        // the size of the last XP drop
  uint32_t usual;           // the usual size of a drop lately (a running mean): "ten drops from the level" counts in these
  uint32_t small;           // the size of the small drops lately; a drop four times that is a big one
  uint32_t bigAt;           // stamp of the last big drop: the lights answer it with a white burst
  float recent;             // XP gained lately, fading out: AUTO follows the largest
};
Skill skills[MAX_SKILLS];
int nSkills = 0;
uint32_t xpTable[128];  // XP at which a level starts; 99 = 13,034,431, 126 the last virtual level

uint32_t stamp(uint32_t t) { return t ? t : 1; }  // a time that is never 0, so 0 can mean "never"
uint32_t lastHeard = 0;  // stamp of the last line from the plugin; 0 = no plugin
bool idle = false, away = false, quiet = false;
uint8_t warn = 0;          // 0 none, 1 low hitpoints, 2 low prayer
uint32_t idleSince = 0, idleSeed = 0;
uint32_t tickAt = 0, ticks = 0;
int pinned = -1, autoSkill = -1;  // pinned: the skill chosen with UP, -1 = AUTO
enum View : uint8_t { ToGo, Total, To99, PerHour, Time, Gained, Task, Logout, ViewCount };
uint8_t view = ToGo;
int slayerLeft = 0;        // kills left on the slayer task
char traps[DIGITS + 1] = "";  // Hunter traps, one letter each (O U)
uint32_t trapsAt = 0;      // stamp of the last word about them: they are forgotten after 20 s of silence
uint32_t gotrAt = 0;       // stamp at which the Guardians of the Rift game starts
uint32_t specAt = 0;       // stamp of the special attack bar filling up
uint32_t sessionStart = 0; // stamp of the login
uint32_t noticeUntil = 0;  // a word from the clock itself ("HUSH") stands until then
char noticeText[10];
uint32_t labelSince = 0, labelUntil = 0;
char labelText[24];
uint32_t logoutAt = 0;     // stamp at which the game logs the idle player out; 0 = no timer running
bool logoutWarn = false;   // close enough to say so
bool logoutHeld = false;   // idle past the game's limit; only being hit keeps the character logged in
char player[16] = "";      // the character's name
uint32_t welcomeAt = 0;    // stamp at which the welcome plays: a moment after LOGIN, once the skills are in
bool welcomeShort = false;
uint32_t kickedAt = 0;     // stamp of a logout nobody asked for; 0 = none
uint32_t holdUntil = 0;    // UP or DOWN brought the tracker back: it stays until then

void begin() {
  uint32_t points = 0;
  xpTable[0] = xpTable[1] = 0;
  for (int l = 1; l < 127; ++l) {
    points += uint32_t(floor(l + 300.0 * pow(2.0, l / 7.0)));  // in double: single precision is a few XP off at the top
    xpTable[l + 1] = points / 4;
  }
}
bool linked(uint32_t now) { return lastHeard && now - lastHeard < LINK_MS; }

int find(const char *name, bool create) {
  for (int i = 0; i < nSkills; ++i)
    if (!strcasecmp(skills[i].name, name)) return i;
  if (!create || nSkills >= MAX_SKILLS) return -1;
  Skill &s = skills[nSkills];
  memset(&s, 0, sizeof s);
  strlcpy(s.name, name, sizeof s.name);
  strlcpy(s.abbr, name, sizeof s.abbr);    // a skill this table has never heard of: its first letters, the clock's own colour
  strlcpy(s.label, name, sizeof s.label);
  s.colour = hueColour(ledHue);
  s.trim = 0xFFFFFF;
  snprintf(s.hero, sizeof s.hero, "%-6.6s99", s.abbr);
  for (const Known &k : SKILLS) {
    if (strcasecmp(k.name, name)) continue;
    strlcpy(s.abbr, k.abbr, sizeof s.abbr);
    strlcpy(s.label, k.label, sizeof s.label);
    strlcpy(s.hero, k.hero, sizeof s.hero);
    s.colour = k.colour;
    s.trim = k.trim;
    s.emblem = k.emblem;
    s.master = k.master;
  }
  return nSkills++;
}
// the level the XP stands for, past 99 too (virtual levels up to 126)
int virtualLevel(uint32_t xp) {
  int l = 1;
  while (l < 126 && xp >= xpTable[l + 1]) ++l;
  return l;
}
uint32_t toGo(const Skill &s) {
  int l = virtualLevel(s.xp);
  return l >= 126 ? MAX_XP - min<uint32_t>(s.xp, MAX_XP) : xpTable[l + 1] - s.xp;
}
float progress(const Skill &s) {  // through the current level, 0..1
  int l = virtualLevel(s.xp);
  uint32_t lo = xpTable[l], hi = l >= 126 ? MAX_XP : xpTable[l + 1];
  return constrain((s.xp - lo) / float(hi - lo), 0.0f, 1.0f);
}
int levelsLeft() {  // to 99 in everything the plugin has told us about
  int left = 0;
  for (int i = 0; i < nSkills; ++i) left += max(0, 99 - int(skills[i].level));
  return left;
}
void spaced(char *t) { for (; *t; ++t) if (*t == '_') *t = ' '; }

// ---------------------------------------------------------------- shows
// Built from scenes like the clock's own shows (namespace acts): each scene gets its time t in ms and draws into
// acts::f / acts::bright with acts::seg() and the lights with acts::led().
char line[4][72];           // the texts of the running show
uint32_t lineColour[4];     // their lights; 0 = a rainbow
uint32_t showNumber = 0;    // a number it shows (sayNumber)
uint32_t showTrim = 0xFFFFFF;  // the skillcape's trim colour, for the lights under the number
int showDone = 0, showAll = 0;  // 99s done and skills in all (tally)
uint32_t showColour = GOLD; // the skill's colour
acts::Scene scenes[24];
int nScenes = 0;
bool playing = false;       // a show is built and running, or about to
bool starting = false;      // ... about to: run() has not drawn its first frame yet
uint32_t builtAt = 0;       // when it was built: a small one that could not start for a while is dropped
bool fromQueue = false;     // the running show came from the queue: the tracker follows it
int showLevel = -1;         // the number its flashes show (acts::stamp)
char showSkill[16];         // the skill it is about ("" = none): the tracker shows it afterwards

// A trim that is nearly black cannot light anything up: where a show wants the trim to stand out it gets white.
uint32_t accent(uint32_t trim) { return max(max(trim >> 16 & 0xFF, trim >> 8 & 0xFF), trim & 0xFF) < 0x60 ? 0xFFFFFF : trim; }
uint32_t maxc(uint32_t a, uint32_t b) {  // the brighter of two colours, channel by channel
  return rgb(max(a >> 16 & 0xFF, b >> 16 & 0xFF), max(a >> 8 & 0xFF, b >> 8 & 0xFF), max(a & 0xFF, b & 0xFF));
}
void lightsFor(uint32_t colour, int t) {
  for (int i = 0; i < DIGITS; ++i) {
    int share = FX_STEADY + int((255 - FX_STEADY) * (0.5f + 0.5f * sinf(t / 300.0f - i * 0.8f)));
    acts::led(i, dimmed(colour ? colour : hueColour((t / 6 + i * 45) % 360), share));
  }
}
// Brightness is half of a show: nothing here stands at one level for long. A text gets a slow wave of brightness
// running along it (never so dim that it reads badly), a number that matters stands brighter than the word beside
// it, a hit comes out of black, and what leaves fades instead of switching off.
void wave(int t, int low = 170) {
  for (int i = 0; i < DIGITS; ++i) acts::bright[i] = low + int((255 - low) * (0.5f + 0.5f * sinf(t / 230.0f - i * 0.75f)));
}
void say(int k, int t) {  // up to eight characters stand still; a longer text stands, scrolls, and stands again
  marqueeFrame(acts::f, line[k], t, stepMs);
  wave(t);
  lightsFor(lineColour[k], t);
}
void say0(int t, int, bool) { say(0, t); }
// the first line standing still, with full stops as decimal points ("POrtAL.SE" is eight tubes); the lights beat
void alarm0(int t, int, bool) {
  textFrame(acts::f, line[0]);
  memset(acts::bright, t < 1800 && (t / 150) % 2 ? 90 : 255, sizeof acts::bright);
  for (int i = 0; i < DIGITS; ++i) acts::led(i, dimmed(lineColour[0], 60 + int(195 * acts::pulse((t + i * 40) % 500, 120.0f))));
}
void say1(int t, int, bool) { say(1, t); }
void say2(int t, int, bool) { say(2, t); }
void say3(int t, int, bool) { say(3, t); }
// a number on all eight tubes with a point after every third digit; past 99,999,999 in thousands, ending in a point
void number8(uint8_t *f, uint32_t v) {
  memset(f, 0, DIGITS);
  bool thousands = v > 99999999u;
  if (thousands) v /= 1000;
  int i = DIGITS - 1, n = 0;
  do {
    f[i] = FONT[v % 10] | ((n && n % 3 == 0) || (thousands && n == 0) ? SEG_DP : 0);
    --i; ++n; v /= 10;
  } while (v && i >= 0);
}
void sayNumber(int t, int, bool) {  // swells in from dim, then the wave
  number8(acts::f, showNumber);
  wave(t, 190);
  if (t < 700) for (auto &b : acts::bright) b = min<int>(b, 60 + t * 195 / 700);
  lightsFor(showColour, t);
}
int sayMs(int k, int hold) { return strlen(line[k]) <= DIGITS ? hold : marqueeMs(line[k], stepMs); }

// a burst from the middle outwards: the level on every tube (all segments if the show has no level), then fewer and
// dimmer segments, white turning into the skill's colour
void burst(int t, int dur, bool) {
  for (int i = 0; i < DIGITS; ++i) {
    int local = t - int(fabsf(i - 3.5f) * 60), inten = 255 - local * 255 / (dur - 220);
    if (local < 0 || inten <= 0) continue;
    int flash = acts::stamp < 0 ? 130 : 320;  // a level stays readable a little longer than a plain flash
    acts::seg(i, local < flash ? acts::full(i) : acts::spark(i, local < 700 ? acts::tw[i] | acts::tw2[i] : acts::tw[i] & acts::tw2[i]), max(inten, 40));
    acts::led(i, local < flash ? 0xFFFFFF : dimmed(showColour, inten));
  }
}
// line 1 ("LEVEL 42") held, the tubes swelling, the lights glittering in the skill's colour with gold
// "LEVEL 99" or "MInInG99": the number (the last two tubes) beats at full strength, the word breathes behind it
void levelHold(int t, int, bool) {
  textFrame(acts::f, line[1]);
  float beat = acts::pulse(t % 620, 190.0f);
  for (int i = 0; i < DIGITS; ++i) {
    acts::bright[i] = i >= DIGITS - 2 ? 165 + int(90 * beat) : 105 + int(55 * sinf(t / 260.0f - i * 0.6f)) + int(45 * beat);
    uint32_t h = acts::hash(t / 140, i);
    acts::led(i, h % 6 == 0 ? dimmed(GOLD, 120 + int(135 * beat)) : dimmed(showColour, 70 + int(h % 100) + int(85 * beat)));
  }
}

// ---- a level-up: the old level stands, breaks up and goes; the new one arrives out of black
// The old level, calm and a little dim, as it has stood all along.
void oldLevel(int t, int, bool) {
  textFrame(acts::f, line[3]);
  memset(acts::bright, 140, sizeof acts::bright);
  for (int i = 0; i < DIGITS; ++i) acts::led(i, dimmed(showColour, 60));
}
// It breaks up: every tube stutters between dim and bright, segments drop out (more and more of them), now and then
// the whole word jumps a tube sideways or a tube goes out, and on the tubes where the number changes the new digit
// shows through for an instant. In the last third everything thins and dims to nothing.
void glitch(int t, int dur, bool) {
  uint8_t was[DIGITS], will[DIGITS];
  textFrame(was, line[3]);
  textFrame(will, line[1]);
  float p = t / float(dur), env = p < 0.65f ? 1.0f : (1.0f - p) / 0.35f;
  int step = t / 55;
  int shift = p > 0.12f && acts::hash(step, 99) % 8 == 0 ? (acts::hash(step, 98) & 1 ? 1 : -1) : 0;
  for (int i = 0; i < DIGITS; ++i) {
    uint32_t h = acts::hash(step, i);
    int src = i - shift;
    uint8_t g = src >= 0 && src < DIGITS ? was[src] : 0, keep = 0;
    for (int b = 0; b < 7; ++b) keep |= (acts::hash(step * 8 + b, i) % 100 >= uint32_t(p * 92)) << b;
    if (p > 0.08f) g &= keep;
    if (p > 0.3f && p < 0.85f && will[i] != was[i] && h % 5 == 0) g = will[i];  // what is coming shows through
    int b = h % 9 == 0 ? 0 : h % 4 == 0 ? 35 : 80 + int((h >> 4) % 176);
    acts::f[i] = g;
    acts::bright[i] = constrain(int(b * env), 0, 255);
    acts::led(i, dimmed(h % 5 == 0 ? 0xFFFFFF : showColour, int(env * (h % 3 == 0 ? 0 : 50 + (h >> 9) % 206))));
  }
}
// Out of black: the new level at full strength in a white flash. The number stays at full brightness in the trim
// colour's light; the word drops back behind it; three aftershocks run through tubes and lights.
void newLevel(int t, int, bool) {
  textFrame(acts::f, line[1]);
  float hit = max(acts::pulse(t, 280.0f), 0.75f * max(acts::pulse(t - 620, 170.0f), max(acts::pulse(t - 1140, 170.0f), acts::pulse(t - 1560, 170.0f))));
  for (int i = 0; i < DIGITS; ++i) {
    bool number = i >= DIGITS - 2;
    acts::bright[i] = number ? 255 : 95 + int(160 * hit);
    acts::led(i, t < 130 ? 0xFFFFFF : dimmed(number ? showTrim : showColour, number ? 140 + int(115 * hit) : 35 + int(190 * hit)));
  }
}
// The hype: the level on every tube, beating. Pairs of tubes take turns, bright against nearly dark; the beat gets
// faster and faster until it is a roll, and it ends on one long hit of everything at full strength.
void pump(int t, int dur, bool) {
  for (int i = 0; i < DIGITS; ++i) acts::f[i] = acts::full(i);
  if (dur - t < 1000) {  // the last hit
    float e = acts::pulse(t - (dur - 1000), 500.0f);
    memset(acts::bright, 255, sizeof acts::bright);
    for (int i = 0; i < DIGITS; ++i) acts::led(i, maxc(dimmed(0xFFFFFF, int(255 * e)), dimmed(i & 1 ? showTrim : showColour, 200)));
    return;
  }
  int at = 0, gap = 460, n = 0;
  while (at + gap <= t) { at += gap; gap = max(gap * 85 / 100, 95); ++n; }
  float e = acts::pulse(t - at, gap * 0.4f);
  for (int i = 0; i < DIGITS; ++i) {
    bool mine = ((i / 2 + n) & 1) == 0;
    acts::bright[i] = mine ? 70 + int(185 * e) : 28;
    acts::led(i, mine ? dimmed(n & 2 ? showTrim : showColour, 60 + int(195 * e)) : dimmed(showColour, 18));
  }
}

// ---- the 99 show
constexpr uint32_t XP_99 = 13034431;
// The grind: the XP counter climbs towards 13,034,431, fast, then slower and slower; seven lights are full and the
// eighth beats quicker the closer it gets. It stops one XP short.
void grind(int t, int dur, bool) {
  float p = min(1.0f, t / float(dur - 1400));
  numberFrame(acts::f, XP_99 - 1 - uint32_t(40000 * powf(1.0f - p, 3.0f)));
  memset(acts::bright, 200 + int(55 * p), sizeof acts::bright);
  for (int i = 0; i < DIGITS - 1; ++i) acts::led(i, dimmed(showColour, FX_STEADY));
  int period = 900 - int(650 * p);
  acts::led(DIGITS - 1, dimmed(showColour, int(255 * acts::pulse(t % period, period / 4.0f))));
}
// The drop: 13.034.431, which fills the eight tubes exactly, in a flash of white that settles to gold.
void ding(int t, int, bool) {  // full strength in the flash, then a heartbeat: two beats, a rest
  number8(acts::f, XP_99);
  float e = expf(-t / 450.0f);
  int x = t % 950;
  float beat = t < 500 ? 1.0f : max(acts::pulse(x, 150.0f), 0.7f * acts::pulse(x - 230, 150.0f));
  memset(acts::bright, 135 + int(120 * beat), sizeof acts::bright);
  for (int i = 0; i < DIGITS; ++i) acts::led(i, dimmed(rgb(255, 176 + int(79 * e), 32 + int(223 * e)), t < 500 ? 255 : 80 + int(175 * beat)));
}
// "14 OF 24": the 99s so far. The eight lights are a bar of 24 thirds, one third per skill, in gold.
void tally(int t, int, bool) {
  char text[12];
  snprintf(text, sizeof text, "%d OF %d", showDone, showAll);
  textFrame(acts::f, text);
  int all = showDone * 24 / max(showAll, 1), lit = min(all, t / 60);  // the bar fills up as the scene opens
  float full = acts::pulse(t - all * 60, 350.0f);  // and the tubes come up with it, with a flash when it is full
  memset(acts::bright, lit < all ? 70 + 140 * lit / max(all, 1) : 200 + int(55 * full), sizeof acts::bright);
  for (int i = 0; i < DIGITS; ++i) acts::led(i, maxc(dimmed(GOLD, 20 + 235 * constrain(lit - 3 * i, 0, 3) / 3), dimmed(0xFFFFFF, lit < all ? 0 : int(200 * full))));
}
// Maxed. The roll call: every skill's "<skill> 99" in its cape's colours, one after the other.
void rollCall(int t, int dur, bool) {
  constexpr int N = sizeof SKILLS / sizeof *SKILLS;
  const Known &k = SKILLS[min(t * N / dur, N - 1)];
  textFrame(acts::f, k.hero);
  memset(acts::bright, 255, sizeof acts::bright);
  for (int i = 0; i < DIGITS; ++i) acts::led(i, i == 0 || i == DIGITS - 1 ? k.trim : (i == 3 || i == 4) && k.emblem ? k.emblem : k.colour);
}
// The total level counts up to its end and stands there, every light full.
void totalUp(int t, int dur, bool) {
  float p = min(1.0f, t / float(dur - 3500));
  numberFrame(acts::f, uint32_t(showNumber * (1.0f - powf(1.0f - p, 3.0f)) + 0.5f));
  memset(acts::bright, 255, sizeof acts::bright);
  for (int i = 0; i < DIGITS; ++i) acts::led(i, p < 1.0f ? dimmed(GOLD, 60 + int(195 * p)) : hueColour((t / 5 + i * 45) % 360));
}
// The cape: two segments opposite each other spin round every tube, neighbours against each other; the lights are
// the skill's colour with the gold trim running through.
void cape(int t, int dur, bool) {
  int step = t / (90 - 50 * t / dur);
  for (int i = 0; i < DIGITS; ++i) {
    int k = (i & 1) ? step : -step;
    acts::seg(i, acts::LOOP[((k % 6) + 6) % 6] | acts::LOOP[(((k + 3) % 6) + 6) % 6], 255);
    acts::led(i, ((i + t / 180) % 4 == 0) ? GOLD : dimmed(showColour, 200));
  }
}
// The chat fills up: "GrAtS", "99", "GG", "HUGE" pop up all over the tubes in every colour. (No "gz": on seven
// segments it reads 92 or G2.)
void gz(int t, int, bool enter) {
  static const char *const WORDS[] = {"GrAtS", "99", "GG", "nICE", "HUGE", "GrAtS"};
  static struct { uint8_t word, at; int until; uint16_t hue; } pop[4];
  static int next;
  if (enter) { memset(pop, 0, sizeof pop); next = 0; }
  if (t >= next) {
    next = t + 260;
    auto &p = pop[random(4)];
    p.word = random(sizeof WORDS / sizeof *WORDS);
    p.at = random(DIGITS + 1 - strlen(WORDS[p.word]));
    p.until = t + 1100;
    p.hue = random(360);
  }
  for (auto &p : pop) {
    if (t >= p.until) continue;
    const char *w = WORDS[p.word];
    for (int k = 0; w[k]; ++k) {
      acts::f[p.at + k] = glyph(w[k]);
      acts::bright[p.at + k] = 255;
      fxLed[p.at + k] = hueColour(p.hue);
    }
  }
}

void add(void (*run)(int, int, bool), int dur) {
  if (nScenes < int(sizeof scenes / sizeof *scenes)) scenes[nScenes++] = {run, dur};
}
void newShow(uint32_t colour, int level = -1) {
  nScenes = 0;
  showLevel = level;
  showSkill[0] = 0;
  showNumber = 0;
  fromQueue = false;
  showColour = colour;
  for (auto &c : lineColour) c = colour;
  for (auto &l : line) l[0] = 0;
}
// The show is built; run() starts it with its next frame (and only then touches the clock's own show state, so a
// show built during the power-on ceremony or on another page disturbs nothing).
void play() {
  playing = nScenes > 0;
  starting = playing;
  builtAt = millis();
}
void stop() {
  if (playing && !starting) { acts::t0 = 0; acts::stamp = -1; }
  playing = starting = false;
}

// ---- the queue: shows that must not be lost or cut short
enum Kind : uint8_t { K_LEVEL, K_PET, K_DIARY, K_QUEST, K_CLOG, K_LOOT, K_PB };
struct Req {
  uint8_t kind, level, variant, from;  // from: the level before a level-up
  uint32_t colour;
  const char *master;
  char name[16], label[16], hero[9], who[16], text[48];
  uint32_t trim, number;
  int16_t left, known;  // other skills still below 99, and how many skills the clock knew of
};
Req queue[5];
int nQueue = 0;
void enqueue(const Req &r) {
  if (nQueue < int(sizeof queue / sizeof *queue)) queue[nQueue++] = r;
}

// a word after "LEVEL nn" for some levels
const char *tagFor(int level) {
  switch (level) {
    case 69: return "nICE";
    case 92: return "92 is half of 99";  // in XP
    case 98: return "1 tO GO";
  }
  return level % 10 == 0 ? "GrAtS" : "";
}
void buildLevel(const Req &r) {
  newShow(r.colour, r.level);
  showTrim = accent(r.trim);
  strlcpy(line[0], r.label, sizeof line[0]);
  snprintf(line[1], sizeof line[1], "LEVEL %2d", r.level);
  snprintf(line[3], sizeof line[3], "LEVEL %2d", r.from && r.from < r.level ? r.from : r.level - 1);
  strlcpy(line[2], tagFor(r.level), sizeof line[2]);
  lineColour[2] = GOLD;
  add(oldLevel, 1100);
  add(glitch, 2000);
  add(acts::dark, 380);
  add(newLevel, 3200);
  add(say0, sayMs(0, 1500));
  if (fireworksFrom && r.level >= fireworksFrom) add(acts::fireworks, 4500);  // the high levels are rare enough for fireworks
  add(pump, 3800);
  if (line[2][0]) add(say2, sayMs(2, 2200));
}
// Maxed: black, the roll call of all the skills, the total level counting up, Hans's words to a player who buys the
// max cape, fireworks, and the total level to end on.
void buildMaxed(const Req &r) {
  showNumber = 99u * r.known;
  snprintf(line[3], sizeof line[3], "Oh very well done %s%sTaken you a while but I knew you could do it", r.who, r.who[0] ? "  " : "");
  lineColour[3] = 0;
  add(acts::dark, 1000);
  add(rollCall, 400 * int(sizeof SKILLS / sizeof *SKILLS));
  add(totalUp, 8000);
  add(say3, sayMs(3, 0));
  add(cape, 5000);
  add(acts::fireworks, 16500);
  add(sayNumber, 6000);
}
// 99. What a phone camera wants comes first: the number the moment it happens (13.034.431 fills the tubes exactly),
// fireworks in 9s, and a frame that says which skill. Then the game's own words, the chat going wild, a drop party,
// more fireworks, how many 99s that makes, and how many are left. The tracker is back afterwards.
void build99(const Req &r) {
  newShow(r.colour, 99);
  if (r.master) snprintf(line[0], sizeof line[0], "Congratulations! You are now %s", r.master);
  else snprintf(line[0], sizeof line[0], "Congratulations! Your %s level is now 99", r.name);
  strlcpy(line[1], r.hero, sizeof line[1]);
  bool all = r.known >= 20;  // only when the clock really knew every skill
  bool maxed = all && r.left == 0;
  if (all && !maxed) snprintf(line[2], sizeof line[2], "Only %d left", r.left);
  lineColour[0] = RS_YELLOW;
  lineColour[2] = 0;
  showDone = r.known - r.left;
  showAll = r.known;
  showTrim = accent(r.trim);
  add(ding, 3500);
  add(acts::fireworks, 8000);
  add(levelHold, 4500);
  add(say0, sayMs(0, 0));
  add(gz, 6500);
  add(acts::rave, 10500);
  add(acts::fireworks, 12000);
  if (all) { add(acts::dark, 450); add(tally, 4500); }  // black, so that the count comes up out of nothing
  if (line[2][0]) add(say2, sayMs(2, 2500));
  if (maxed) buildMaxed(r);
}
void build(const Req &r) {
  switch (r.kind) {
    case K_LEVEL:
      if (r.level >= 99) build99(r); else buildLevel(r);
      strlcpy(showSkill, r.name, sizeof showSkill);
      break;
    case K_PET:
      newShow(0);  // a rainbow
      strlcpy(line[0], r.variant == 2 ? "You feel something weird sneaking into your backpack"
                       : r.variant == 3 ? "You have a funny feeling like you would have been followed"
                       : "You have a funny feeling like youre being followed", sizeof line[0]);
      showColour = GOLD;
      add(burst, 1500);
      add(say0, sayMs(0, 0));
      add(acts::fireworks, 16500);
      break;
    case K_DIARY:
      newShow(0x40FF60);
      snprintf(line[0], sizeof line[0], "%s diary done", r.text);
      spaced(line[0]);
      snprintf(line[1], sizeof line[1], "%d OF 48", r.level);
      lineColour[1] = GOLD;
      add(burst, 1500);
      add(say0, sayMs(0, 0));
      add(say1, 3000);
      add(acts::fireworks, 5000);
      break;
    case K_CLOG:
      newShow(GOLD);
      strlcpy(line[0], "CLOG", sizeof line[0]);
      strlcpy(line[1], r.text, sizeof line[1]);
      spaced(line[1]);
      add(burst, 1500);
      add(say0, 1600);
      add(say1, sayMs(1, 2600));
      break;
    case K_LOOT:
      newShow(GOLD);
      strlcpy(line[0], r.text, sizeof line[0]);
      spaced(line[0]);
      showNumber = r.number;
      add(burst, 1500);
      add(say0, sayMs(0, 2600));
      add(sayNumber, 3500);
      break;
    case K_PB:
      newShow(0x40FF60);
      snprintf(line[0], sizeof line[0], "Pb %5s", r.text);
      add(burst, 1500);
      add(say0, 4000);
      break;
    default:  // K_QUEST
      newShow(GOLD);
      if (r.text[0]) { snprintf(line[0], sizeof line[0], "Quest done  %s", r.text); spaced(line[0]); }
      else strlcpy(line[0], "Quest done", sizeof line[0]);
      add(burst, 1500);
      add(say0, sayMs(0, 0));
      add(acts::fireworks, 5000);
  }
  fromQueue = true;
  play();
}
// what stands on the tubes while a queued show waits for somebody to come back to the keys
void waiting(const Req &r, uint32_t now) {
  uint8_t f[DIGITS];
  char t[12];
  if (r.kind == K_LEVEL) snprintf(t, sizeof t, "LEVEL %2d", r.level);
  else strlcpy(t, r.kind == K_PET ? "PEt" : r.kind == K_DIARY ? "dIArY" : r.kind == K_QUEST ? "QUESt" : r.kind == K_CLOG ? "CLOG"
                 : r.kind == K_LOOT ? "LOOt" : "Pb", sizeof t);
  textFrame(f, t);
  setFrame(f);
  fxLedOn = true;
  int share = 60 + int(120 * (0.5f + 0.5f * sinf(now / 500.0f)));
  for (auto &c : fxLed) c = dimmed(r.kind == K_LEVEL ? r.colour : GOLD, share);
}
void queueLevel(const Skill &s, int level, int from) {
  Req r{};
  r.kind = K_LEVEL;
  r.level = level;
  r.from = constrain(from, 1, 126);
  r.colour = s.colour;
  r.master = s.master;
  strlcpy(r.name, s.name, sizeof r.name);
  strlcpy(r.label, s.label, sizeof r.label);
  strlcpy(r.hero, s.hero, sizeof r.hero);
  strlcpy(r.who, player, sizeof r.who);
  spaced(r.who);
  r.trim = s.trim;
  r.known = nSkills;
  for (int i = 0; i < nSkills; ++i) r.left += skills[i].level < 99 && &skills[i] != &s;
  enqueue(r);
}

// ---- smaller news: shown at once, or not at all if a show is running or waiting
bool busy() { return playing || nQueue > 0; }
void startEvent(const char *e) {
  if (!strncmp(e, "PET", 3)) { Req r{}; r.kind = K_PET; r.variant = e[3] == '2' ? 2 : e[3] == '3' ? 3 : 1; enqueue(r); return; }
  if (!strcmp(e, "QUEST")) { Req r{}; r.kind = K_QUEST; enqueue(r); return; }
  if (busy()) return;
  if (!strcmp(e, "FULL") || !strcmp(e, "GE") || !strcmp(e, "CANNON")) {
    newShow(!strcmp(e, "CANNON") ? RS_RED : !strcmp(e, "GE") ? GOLD : AMBER);
    strlcpy(line[0], !strcmp(e, "FULL") ? "bAG FULL" : !strcmp(e, "GE") ? "GE dOnE" : "CAnnOn", sizeof line[0]);
    if (!strcmp(e, "GE")) add(burst, 1200);
    add(say0, 2600);
  } else if (!strcmp(e, "SUPERIOR")) {
    newShow(RS_RED);
    strlcpy(line[0], "SUPErIOr", sizeof line[0]);
    add(burst, 900);
    add(say0, 4000);
  } else if (!strncmp(e, "PORTAL", 6)) {  // Guardians of the Rift: a portal, and after the full stop where it is
    newShow(0x00E0FF);
    snprintf(line[0], sizeof line[0], "POrtAL%.3s", e + 6);
    lineColour[0] = 0x00E0FF;
    add(alarm0, 6000);
  } else if (!strcmp(e, "BIRDS")) {
    newShow(0x40C0FF);
    strlcpy(line[0], "bIrd rUn", sizeof line[0]);
    add(burst, 900);
    add(say0, 4000);
  } else if (!strcmp(e, "TASK")) {
    newShow(0x40FF60);
    strlcpy(line[0], "SLAYEd", sizeof line[0]);
    add(say0, sayMs(0, 2600));
  } else if (!strcmp(e, "DEATH")) {
    newShow(RS_RED);
    strlcpy(line[0], "Oh dear you are dead!", sizeof line[0]);
    strlcpy(line[1], "SIt", sizeof line[1]);
    add(say0, sayMs(0, 0));
    add(say1, 1800);
  } else {
    return;
  }
  play();
}
// the game's greeting and how far it still is to 99 in everything; the short form is only the second part
void welcome() {
  if (busy()) return;
  int left = levelsLeft();
  newShow(RS_YELLOW);
  if (!welcomeShort) {
    strlcpy(line[0], "Welcome to Old School RuneScape", sizeof line[0]);
    add(say0, sayMs(0, 0));
  }
  if (nSkills >= 20 && left > 0) {
    snprintf(line[1], sizeof line[1], "%d tO GO", left);  // levels to 99 in everything
    lineColour[1] = GOLD;
    add(say1, sayMs(1, 2500));
  }
  play();
}
// what the session came to, at logout: the time played, then the skill that gained most and how much
void summary(uint32_t now) {
  if (busy() || !sessionStart || now - sessionStart < 300000) return;
  int top = -1;
  for (int i = 0; i < nSkills; ++i)
    if (skills[i].xp > skills[i].startXp && (top < 0 || skills[i].xp - skills[i].startXp > skills[top].xp - skills[top].startXp)) top = i;
  uint32_t minutes = (now - sessionStart) / 60000;
  newShow(RS_YELLOW);
  snprintf(line[0], sizeof line[0], "%luH %02lu", (unsigned long)(minutes / 60), (unsigned long)(minutes % 60));
  add(say0, 3000);
  if (top >= 0) {
    strlcpy(line[1], skills[top].label, sizeof line[1]);
    lineColour[1] = showColour = skills[top].colour;
    showNumber = skills[top].xp - skills[top].startXp;
    add(say1, sayMs(1, 1500));
    add(sayNumber, 3500);
  }
  play();
}
void sixHours(int minutes) {
  if (busy()) return;
  newShow(0xFF8000);
  snprintf(line[0], sizeof line[0], "6 hour log in %d", minutes);
  add(say0, sayMs(0, 0));
  play();
}
// "Vorkath 279"; round numbers get a burst, 69 gets its word
void showCount(unsigned long n, const char *what) {
  if (busy()) return;
  newShow(GOLD);
  if (what[0]) { snprintf(line[0], sizeof line[0], "%s %lu", what, n); spaced(line[0]); }
  else snprintf(line[0], sizeof line[0], "%lu dOnE", n);
  bool round = n == 50 || (n >= 100 && n % 100 == 0);
  if (round) add(burst, 1500);
  add(say0, sayMs(0, 2600));
  if (n == 69) { strlcpy(line[1], "nICE", sizeof line[1]); add(say1, 1800); }
  play();
}
// arriving somewhere: a city gets the welcome, anything else its name
void showPlace(char kind, const char *name) {
  if (busy()) return;
  newShow(kind == 'B' ? RS_RED : kind == 'R' ? 0xA040FF : kind == 'C' ? RS_YELLOW : kind == 'F' ? 0x40FF60 : 0x40C0FF);
  snprintf(line[0], sizeof line[0], kind == 'C' ? "Hello %s" : "%s", name);
  spaced(line[0]);
  add(say0, sayMs(0, 2600));
  play();
}

// ---------------------------------------------------------------- lines from the plugin
void forget() {  // logged out, or the plugin went quiet. Shows that wait in the queue stay.
  lastHeard = 0;
  idle = logoutWarn = logoutHeld = false;
  warn = 0;
  welcomeAt = logoutAt = holdUntil = gotrAt = specAt = sessionStart = 0;
  slayerLeft = 0;
  traps[0] = 0;
  nSkills = 0;
  pinned = autoSkill = -1;
}
void gained(Skill &s, uint32_t xp, int level, uint32_t now) {
  uint32_t gain = xp > s.xp ? xp - s.xp : 0;
  int before = s.level;
  bool up = level > before && before > 0;
  s.xp = xp;
  s.level = level;
  if (!gain && !up) return;
  if (!s.firstGainAt) s.firstGainAt = stamp(now);
  if (!s.stretchAt || !s.lastGainAt || now - s.lastGainAt > 300000) {  // five minutes without a drop: a new stretch
    s.stretchAt = stamp(now);
    s.stretchXp = xp - gain;
  }
  s.lastGainAt = stamp(now);
  if (gain) {
    // Some training is a trickle of small drops and then the catch (hidden in a bush, 125 XP at a time, until the
    // bird is speared for 1,350): the big drop is the moment to act again, so it gets a flash of its own.
    if (s.small && gain >= 4 * s.small) s.bigAt = stamp(now);
    s.small = s.small ? min<uint32_t>(gain, s.small + s.small / 8 + 1) : gain;
    s.usual = s.usual ? (4 * s.usual + gain) / 5 : gain;
    s.lastGain = gain;
  }
  s.recent += gain;
  idle = false;
  if (up) queueLevel(s, level >= 99 && before < 99 ? 99 : min(level, 98), before);
}
void label(const char *t, uint32_t now);
// one line starting with "O "; false if it makes no sense
bool command(const char *c) {
  uint32_t now = millis();
  char name[16], text[48], kind;
  int a, b;
  unsigned long x;
  bool ok = true;
  if (!strcmp(c, "O K")) {
    if (!nSkills) Serial.println("O ?");  // nothing known (restarted, or timed out): the plugin sends everything again
  } else if (!strcmp(c, "O T")) {
    ++ticks;
    tickAt = stamp(now);
  } else if (sscanf(c, "O I %15s %d %lu", name, &a, &x) == 3 && a >= 1 && a <= 126) {
    if (!sessionStart) sessionStart = stamp(now);
    int had = nSkills, i = find(name, true);
    if (i >= 0) {
      skills[i].level = a;
      skills[i].xp = min<unsigned long>(x, MAX_XP);
      if (i == had) skills[i].startXp = skills[i].xp;  // a skill already known keeps what it gained
    }
  } else if (sscanf(c, "O X %15s %d %lu", name, &a, &x) == 3 && a >= 1 && a <= 126) {
    int had = nSkills, i = find(name, true);
    x = min<unsigned long>(x, MAX_XP);
    if (i >= 0 && i == had) { skills[i].level = a; skills[i].xp = skills[i].startXp = x; }  // first heard of it: no gain yet
    else if (i >= 0) gained(skills[i], x, a, now);
  } else if (sscanf(c, "O D %15s %d", name, &a) == 2 && a >= 2 && a <= 99) {
    int i = find(name, true);
    if (i < 0) return false;
    if (!skills[i].level) { skills[i].level = a; skills[i].xp = skills[i].startXp = xpTable[a]; }
    queueLevel(skills[i], a, a - 1);
  } else if (sscanf(c, "O L %d %d", &a, &b) == 2) {
    logoutAt = a >= 0 ? stamp(now + constrain(a, 0, 7200) * 1000u) : 0;
    logoutWarn = b == 1 && a >= 0;
    logoutHeld = b == 2;
  } else if (sscanf(c, "O P %c %47s", &kind, text) == 2) {
    showPlace(kind, text);
  } else if (sscanf(c, "O Y %d %47s", &a, text) == 2) {
    Req r{};
    r.kind = K_DIARY;
    r.level = constrain(a, 0, 48);
    strlcpy(r.text, text, sizeof r.text);
    enqueue(r);
  } else if (sscanf(c, "O M %15s %lu %47s", name, &x, text) == 3) {
    Req r{};
    r.kind = !strcmp(name, "LOOT") ? K_LOOT : !strcmp(name, "PB") ? K_PB : K_CLOG;
    r.number = x;
    strlcpy(r.text, text, sizeof r.text);
    enqueue(r);
  } else if (sscanf(c, "O J %d", &a) == 1) {
    slayerLeft = max(a, 0);
  } else if (sscanf(c, "O G %d", &a) == 1) {
    gotrAt = stamp(now + constrain(a, 0, 600) * 1000u);
  } else if (sscanf(c, "O H %d", &a) == 1) {
    sixHours(a);
  } else if (sscanf(c, "O Q %47s", text) == 1) {
    Req r{};
    r.kind = K_QUEST;
    strlcpy(r.text, text, sizeof r.text);
    enqueue(r);
  } else if (sscanf(c, "O N %15s", name) == 1) {
    strlcpy(player, name, sizeof player);
  } else if (int n = sscanf(c, "O C %lu %47s", &x, text); n >= 1) {
    showCount(x, n == 2 ? text : "");
  } else if (sscanf(c, "O U %8s", name) == 1) {
    strlcpy(traps, strcmp(name, "-") ? name : "", sizeof traps);
    trapsAt = stamp(now);
  } else if (sscanf(c, "O F %15s", name) == 1) {  // follow this skill (as UP picks one), or AUTO
    pinned = strcasecmp(name, "AUTO") ? find(name, false) : -1;
    if (nSkills) {
      holdUntil = stamp(now + trackMs);
      label(pinned < 0 ? "AUtO" : skills[pinned].label, now);
    }
  } else if (sscanf(c, "O S %15s %d", name, &a) == 2) {
    if (!strcmp(name, "scroll")) stepMs = constrain(a, 100, 600);
    else if (!strcmp(name, "track")) trackMs = constrain(a, 5, 3600) * 1000u;
    else if (!strcmp(name, "idletext")) idleTexts = a;
    else if (!strcmp(name, "fireworks")) fireworksFrom = constrain(a, 0, 99);
    else if (!strcmp(name, "view")) view = constrain(a, 0, int(ViewCount) - 1);
    else ok = false;
  } else if (sscanf(c, "O A %d", &a) == 1) {
    if (a && !idle) { idleSince = now; idleSeed = esp_random(); }
    idle = a;
  } else if (sscanf(c, "O B %d", &a) == 1) {
    away = a;
  } else if (sscanf(c, "O W %d", &a) == 1) {
    warn = constrain(a, 0, 2);
  } else if (sscanf(c, "O E %15s", name) == 1) {
    if (!strcmp(name, "LOGOUT") || !strcmp(name, "KICKED")) {  // a plain clock again; small news stops, the queue waits
      if (playing && !fromQueue) stop();
      if (!strcmp(name, "LOGOUT")) summary(now);
      forget();
      kickedAt = !strcmp(name, "KICKED") ? stamp(now) : 0;
      return true;
    }
    if (!strcmp(name, "SPEC")) {
      specAt = stamp(now);
    } else if (!strncmp(name, "LOGIN", 5)) {
      sessionStart = stamp(now);
      welcomeAt = stamp(now + 3000);  // see welcome()
      welcomeShort = name[5] == '2';
    } else {
      startEvent(name);
    }
  } else {
    ok = false;
  }
  if (ok) { lastHeard = stamp(now); kickedAt = 0; }
  return ok;
}

// ---------------------------------------------------------------- the tracker
bool fresh(const Skill &s, uint32_t now, uint32_t within) { return s.lastGainAt && now - s.lastGainAt <= within; }
int current(uint32_t now) {  // the skill on show: the pinned one, or the one that gained the most lately
  if (pinned >= 0 && pinned < nSkills) return pinned;
  // The final approach: a skill about ten drops from its next level (fifty before 99) takes the display even while
  // another gains more (Mining creeping up on a level during Runecraft, say), so the last XP before a level-up is
  // always on show.
  int close = -1;
  for (int i = 0; i < nSkills; ++i) {
    const Skill &s = skills[i];
    if (!fresh(s, now, 30000) || s.level >= 99 || toGo(s) > (s.level == 98 ? 50u : 10u) * max<uint32_t>(s.usual, 1)) continue;
    if (close < 0 || toGo(s) < toGo(skills[close])) close = i;
  }
  if (close >= 0) return close;
  // A skill at 99 only counts while nothing below 99 is gaining: on a Slayer task it is Slayer that matters, not the
  // Strength that comes with it.
  bool unfinished = false;
  for (int i = 0; i < nSkills; ++i) unfinished |= skills[i].level < 99 && fresh(skills[i], now, trackMs);
  auto eligible = [&](int i) { return i >= 0 && i < nSkills && fresh(skills[i], now, trackMs) && !(unfinished && skills[i].level >= 99); };
  int best = -1;
  for (int i = 0; i < nSkills; ++i)
    if (eligible(i) && (best < 0 || skills[i].recent > skills[best].recent)) best = i;
  // stay with a skill until another gains clearly more: several skills get XP at once
  if (!eligible(autoSkill) || (best >= 0 && skills[best].recent > 1.5f * skills[autoSkill].recent)) autoSkill = best;
  return autoSkill;
}
void label(const char *t, uint32_t now) {
  strlcpy(labelText, t, sizeof labelText);
  labelSince = now;
  labelUntil = stamp(now + (strlen(t) <= DIGITS ? 1100 : marqueeMs(t, stepMs)));
}
// XP an hour, counted the way RuneLite's XP Tracker does: what this stretch of training has gained over the time it
// has run, with a floor of a minute. XP that comes in clumps (an altar trip, a round of traps) then reads steady
// instead of swinging with every clump. A stretch ends after five minutes without a drop (see gained()).
float perHour(const Skill &s, uint32_t now) {
  if (!s.stretchAt || s.xp <= s.stretchXp) return 0.0f;
  return (s.xp - s.stretchXp) * 3600000.0f / max<uint32_t>(now - s.stretchAt, 60000);
}
// The lights are the skill's cape, the same on both sides: its body under the six middle tubes, its trim under the
// two outer ones, and where the cape's emblem has a colour of its own, that under the two in the very middle. Every XP drop lifts each light to full strength in its own colour, with a little white in it so
// that a dark cape flashes too.
void skillLights(const Skill &s, uint32_t now, float beat = 0.0f) {
  float flash = s.lastGainAt ? expf(-float(now - s.lastGainAt) / 260.0f) : 0.0f;
  float big = s.bigAt && now - s.bigAt < 4000 ? expf(-float(now - s.bigAt) / 550.0f) : 0.0f;  // a big drop: white, and longer
  fxLedOn = true;
  for (int i = 0; i < DIGITS; ++i) {
    bool outer = i == 0 || i == DIGITS - 1, middle = i == DIGITS / 2 - 1 || i == DIGITS / 2;
    uint32_t own = outer ? s.trim : middle && s.emblem ? s.emblem : s.colour;
    int share = FX_STEADY + int((255 - FX_STEADY) * max(flash, outer ? beat : 0.0f));
    fxLed[i] = maxc(dimmed(own, share), dimmed(0xFFFFFF, max(int(80 * flash), int(255 * big))));
    if (outer && beat > 0.0f) fxLed[i] = maxc(fxLed[i], dimmed(accent(s.trim), int(255 * beat)));
  }
}
// the last drops before a 99: the two outer lights beat, faster the closer it gets
void approach(const Skill &s, uint32_t now) {
  float p = constrain(1.0f - toGo(s) / (50.0f * max<uint32_t>(s.usual, 1)), 0.0f, 1.0f);
  int period = 900 - int(650 * p);
  skillLights(s, now, acts::pulse(now % period, period / 4.0f));
}
// logout countdown, idle, warning and the tick, over whatever is on the tubes
void overlay(uint32_t now) {
  if (!linked(now)) return;
  if (tickAt && now - tickAt < 160) { frame[ticks % DIGITS] = frame[ticks % DIGITS] | SEG_DP; fxDot[ticks % DIGITS] = 255; }
  if (traps[0] && !playing && now - trapsAt < 20000) {
    // Hunter traps instead of the level bar, one light each in the middle: yellow waiting, green and beating when
    // something is caught, red and blinking when it failed
    int n = strlen(traps), at = (DIGITS - n) / 2;
    fxLedOn = true;
    for (auto &c : fxLed) c = 0;
    for (int i = 0; i < n; ++i) {
      char t = traps[i];
      fxLed[at + i] = t == 'F' ? dimmed(0x20FF40, 70 + int(185 * (0.5f + 0.5f * sinf(now / 160.0f))))
                    : t == 'E' ? dimmed(RS_RED, (now / 300) % 2 ? 255 : 30)
                    : t == 'O' ? dimmed(RS_YELLOW, FX_STEADY) : dimmed(0xFFFFFF, 25);
    }
  }
  if (specAt && now - specAt < 1500) {  // special attack ready: one cyan pulse on the two outer lights
    if (!fxLedOn) { fxLedOn = true; for (int i = 0; i < DIGITS; ++i) fxLed[i] = dimmed(glow[i], 255 * ledN * ledN / (LED_CAP * LED_CAP)); }
    fxLed[0] = fxLed[DIGITS - 1] = dimmed(0x00FFFF, int(255 * sinf(PI * (now - specAt) / 1500.0f)));
  }
  if (warn) {
    fxLedOn = true;
    int x = now % 700;
    float e = max(acts::pulse(x, 110.0f), 0.6f * acts::pulse(x - 180, 110.0f));
    for (auto &c : fxLed) c = dimmed(warn == 2 ? 0x80C0FF : RS_RED, 40 + int(215 * e));
  }
  uint8_t f[DIGITS];
  int left = logoutAt ? int32_t(logoutAt - now) / 1000 : -1;
  if (logoutWarn && left >= 0 && left < 100) {  // the lights say it first; the last half minute the tubes count
    fxLedOn = true;
    bool on = (now / (left < 10 ? 100 : left < 30 ? 200 : 500)) % 2 == 0;
    for (auto &c : fxLed) c = on ? dimmed(0xFF8000, left < 30 ? 255 : FX_STEADY) : 0;
    if (left < 30 && !quiet) {
      char count[10];
      snprintf(count, sizeof count, "LOGOUt%02d", left);
      textFrame(f, count);
      setFrame(f);
    }
    return;
  }
  if (logoutHeld && !warn && !idle) {  // only the fight keeps the character in: the two outer lights breathe amber
    if (!fxLedOn) { fxLedOn = true; for (int i = 0; i < DIGITS; ++i) fxLed[i] = dimmed(glow[i], 255 * ledN * ledN / (LED_CAP * LED_CAP)); }
    fxLed[0] = fxLed[DIGITS - 1] = dimmed(AMBER, 30 + int((FX_STEADY - 30) * (0.5f + 0.5f * sinf(now / 900.0f))));
  }
  if (!idle) return;
  uint32_t t = now - idleSince;
  if (t > 960000) return;  // sixteen minutes: nobody is looking
  if (!warn) {  // 15 s of blinking for attention, then a slow glow that is easy to live with
    fxLedOn = true;
    int share = t < 15000 ? ((t / 350) % 2 == 0 ? 230 : 0) : 30 + int((FX_STEADY - 30) * (0.5f + 0.5f * sinf(t / 900.0f)));
    for (auto &c : fxLed) c = dimmed(AMBER, share);
  }
  if (!idleTexts || quiet) return;
  // A line from the game after a minute, one idle spell in five; XP WASTE at 5, 10 and 15 minutes
  static const char NOTHING[] = "Nothing interesting happens", GF[] = "Buying gf 10k";
  const char *text = idleSeed % 60 == 0 ? GF : NOTHING;
  if (idleSeed % 5 == 0 && t >= 60000 && t < 60000u + marqueeMs(text, stepMs)) {
    marqueeFrame(f, text, t - 60000, stepMs);
    setFrame(f);
  } else if (t >= 300000 && t % 300000 < 4000) {
    textFrame(f, "0 PEr Hr");  // XP an hour: nothing. ("XP WASTE" reads HP WASTE on seven segments.)
    if ((t % 300000 / 400) % 2) memset(f, 0, DIGITS);
    setFrame(f);
  }
}

// Every pass of the main loop, whatever page is showing.
void service(uint32_t now, bool any) {
  static uint32_t fadeAt = 0;
  if (now - fadeAt >= 1000) {  // "lately", for AUTO: a gain counts half after about 45 s, whatever is on the tubes
    float keep = powf(0.985f, min<uint32_t>(now - fadeAt, 600000) / 1000.0f);
    fadeAt = now;
    for (int i = 0; i < nSkills; ++i) skills[i].recent *= keep;
  }
  if (lastHeard && !linked(now)) forget();
  if (any) { away = false; kickedAt = 0; }
  // small news that could not start within a few seconds (another page, the power-on show) is old news
  if (playing && starting && !fromQueue && now - builtAt > 5000) stop();
}
// the tubes stay on through the night-off hours while the game is on, or has something to say
bool awake(uint32_t now) { return linked(now) || playing || nQueue > 0 || (kickedAt && now - kickedAt < 600000); }

// On a face, before the face draws. True: the tubes and lights are taken (a show, the tracker, a notice).
bool run(uint32_t now, bool up, bool down, bool any, bool hold) {
  if (hold && linked(now)) {  // DOWN held for a second: quiet on and off
    quiet = !quiet;
    strlcpy(noticeText, quiet ? "HUSH" : "LOUd", sizeof noticeText);
    noticeUntil = stamp(now + 1200);
  }
  if (noticeUntil && int32_t(noticeUntil - now) > 0) {
    uint8_t f[DIGITS];
    textFrame(f, noticeText);
    setFrame(f);
    return true;
  }
  noticeUntil = 0;
  if (quiet) {  // the tubes stay a clock; shows wait in the queue, small news is dropped, the lights carry on
    if (playing && !fromQueue) stop();
    if (!playing) return false;
  }
  if (playing) {
    if (starting) {  // its first frame: only now does it take over the clock's show state
      starting = false;
      acts::t0 = 0;
      acts::stamp = showLevel;
      xmasPlay = 0;
    }
    if (!any && acts::playScenes(now, scenes, nScenes)) return true;
    stop();
    if (fromQueue && showSkill[0]) {  // back to the tracker for the skill that levelled
      if (int i = find(showSkill, false); i >= 0) {
        skills[i].lastGainAt = stamp(now);
        if (!skills[i].firstGainAt) skills[i].firstGainAt = stamp(now);
        if (pinned < 0) autoSkill = i;
        if (view == ToGo && skills[i].level < 99) {  // the count starts again from a large number: say what it counts to
          char to[10];
          snprintf(to, sizeof to, "tO %d", skills[i].level + 1);
          label(to, now);
        }
      }
    }
    if (any) return true;  // the press that ended the show does nothing else
  }
  if (nQueue > 0) {
    if (!away && !quiet) {
      Req r = queue[0];
      memmove(queue, queue + 1, --nQueue * sizeof *queue);
      build(r);
      return run(now, false, false, false, false);
    }
    if (now % 8000 < 2500 || !linked(now)) { waiting(queue[0], now); return true; }  // in turns with the tracker
  }
  if (kickedAt) {  // logged out without asking: said in red for ten minutes, then one red light (any button ends it)
    uint32_t t = now - kickedAt;
    if (t < 600000) {
      uint8_t f[DIGITS];
      textFrame(f, "LOG  OUt");
      setFrame(f);
      fxLedOn = true;
      for (auto &c : fxLed) c = dimmed(RS_RED, 50 + int(150 * (0.5f + 0.5f * sinf(t / 700.0f))));
      return true;
    }
    return false;
  }
  if (!linked(now)) return false;
  if (gotrAt) {  // Guardians of the Rift: the seconds to the start, then GO
    int left = (int32_t(gotrAt - now) + 999) / 1000;
    if (left > -2) {
      uint8_t f[DIGITS];
      char t[10];
      if (left > 0) snprintf(t, sizeof t, "StArt %2d", left); else strlcpy(t, "GO", sizeof t);
      textFrame(f, t);
      setFrame(f);
      fxLedOn = true;
      for (auto &c : fxLed) c = dimmed(0x00C0FF, left > 0 ? 60 + int(195 * acts::pulse(now % 1000, 250.0f)) : 255);
      return true;
    }
    gotrAt = 0;
  }
  if (welcomeAt && int32_t(now - welcomeAt) >= 0) {
    welcomeAt = 0;
    welcome();
    if (playing) return run(now, false, false, false, false);
  }
  bool anyGain = false;
  for (int i = 0; i < nSkills; ++i) anyGain |= skills[i].lastGainAt != 0;
  if (!anyGain) return false;
  // UP and DOWN always mean the tracker while the game is on: a press brings it back
  if ((up || down) && !(holdUntil && int32_t(holdUntil - now) > 0)) holdUntil = stamp(now + trackMs);
  bool recent = false;
  for (int i = 0; i < nSkills; ++i) recent |= fresh(skills[i], now, trackMs);
  if (!recent && !(holdUntil && int32_t(holdUntil - now) > 0)) return false;
  if (up) {  // the next skill that has gained XP since login, then AUTO again
    do { ++pinned; } while (pinned < nSkills && !skills[pinned].lastGainAt);
    if (pinned >= nSkills) pinned = -1;
  }
  int k = current(now);
  if (k < 0) {  // AUTO has nothing fresh (the tracker was called back with a button): the last skill that gained
    for (int i = 0; i < nSkills; ++i)
      if (skills[i].lastGainAt && (k < 0 || int32_t(skills[i].lastGainAt - skills[k].lastGainAt) > 0)) k = i;
  }
  if (up) label(pinned < 0 ? "AUtO" : skills[k].label, now);
  if (down) {
    view = (view + 1) % ViewCount;
    static const char *const NAMES[] = {"tO GO", "tOtAL", "tO 99", "PEr HOUr", "EtA", "GAInEd", "SLAYEr", "LOGOUt"};
    label(NAMES[view], now);
  }
  const Skill &s = skills[k];
  uint8_t f[DIGITS];
  if (labelUntil && int32_t(labelUntil - now) > 0) {
    marqueeFrame(f, labelText, now - labelSince, stepMs);
  } else {
    labelUntil = 0;
    uint32_t got = s.xp - s.startXp;
    float rate = perHour(s, now);
    switch (view) {
      case Total: number8(f, s.xp); break;
      case To99: number8(f, s.xp >= XP_99 ? got : XP_99 - s.xp); break;
      case PerHour: number8(f, uint32_t(min(rate, 4.0e9f))); break;
      case Gained: number8(f, got); break;
      case Time: {  // "2H14": hours and minutes to the next level at the current rate
        char t[10];
        uint32_t minutes = rate > 0.0f && s.level < 99 ? uint32_t(min(toGo(s) * 60.0f / rate, 599999.0f)) : 0;
        if (rate > 0.0f && s.level < 99) snprintf(t, sizeof t, "%4luH%02lu", (unsigned long)(minutes / 60), (unsigned long)(minutes % 60));
        else strlcpy(t, "----", sizeof t);
        textFrame(f, t);
        break;
      }
      case Task: {  // "143 LEFt": kills left on the slayer task
        char t[10];
        if (slayerLeft > 0) snprintf(t, sizeof t, "%d LEFt", slayerLeft); else strlcpy(t, "nOnE", sizeof t);
        textFrame(f, t);
        break;
      }
      case Logout: {  // "LOG 4.32": minutes and seconds until the idle logout; dashes while there is no timer (combat)
        int left = logoutAt ? max<int>(0, int32_t(logoutAt - now) / 1000) : -1;
        textFrame(f, "LOG     ");
        if (left < 0) { f[5] = f[6] = f[7] = SEG_G; break; }
        if (left >= 600) f[4] = FONT[left / 600 % 10];
        f[5] = FONT[left / 60 % 10] | SEG_DP;
        f[6] = FONT[left % 60 / 10];
        f[7] = FONT[left % 10];
        break;
      }
      // XP to the next level; a skill at 99 has nowhere to go, so it shows what it gained
      default: number8(f, s.level >= 99 ? got : toGo(s));
    }
  }
  // the last drops before a 99: the number stays the one that was picked (by default the XP left, counting down to
  // nothing), and the lights take up the beat
  bool last = s.level == 98 && fresh(s, now, 30000) && toGo(s) <= 50u * max<uint32_t>(s.usual, 1);
  setFrame(f);
  if (last) approach(s, now); else skillLights(s, now);
  overlay(now);
  return true;
}
// In quiet the face draws the clock; this puts the tracker's lights under it.
void quietLights(uint32_t now) {
  if (!quiet || !linked(now)) return;
  int k = current(now);
  if (k >= 0 && fresh(skills[k], now, trackMs)) skillLights(skills[k], now);
}

void status() {
  uint32_t now = millis();
  Serial.printf("osrs: %s, %d skills, %s%s%s, %d waiting", linked(now) ? "plugin connected" : "no plugin", nSkills, idle ? "idle" : "busy",
                warn ? ", warning" : "", away ? ", away" : "", nQueue);
  int k = current(now);
  if (k >= 0) Serial.printf(" | %s level %d, %lu xp, %lu to go", skills[k].name, skills[k].level, (unsigned long)skills[k].xp,
                            (unsigned long)toGo(skills[k]));
  Serial.println();
}
}  // namespace osrs
