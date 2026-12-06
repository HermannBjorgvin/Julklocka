// The Nutcracker: the Christmas ballet (Hoffmann's tale, Tchaikovsky's music) told in sentences, pictures and, since
// the clock has no voice, music played as light. Eleven minutes. Included by main.cpp inside namespace acts, after
// grinch.h.
//
// The music. The eight tubes are a keyboard: a tune's lowest key is the bottom bar of the left tube, its highest the
// top bar of the right one, three keys to a tube. A note lights its bar and the light under its tube, and rings on:
// the note being played is bright, the ones still dying away are faint. Three tunes are played note for note, in
// their own time: the March, the Dance of the Sugar Plum Fairy (the celesta's first strain) and the Waltz of the
// Flowers (the horns' theme, the clarinet's answer, the strings' tune). The other dances are their rhythm, their
// register and a colour each: Spanish, Arabian, Chinese, Russian, the reed pipes, the flurries' waltz.
// Notes are the level bars; the uprights are left for dancers. Under the March a rank of tin soldiers steps in time;
// the Sugar Plum Fairy is one small bright stroke that stands on whichever key is sounding; under the Waltz the
// flowers sway in three, and when the strings come in they are bright.
//
// What things are: Clara is a small upright stroke in a rose light, the Nutcracker a tall one with a hat in a red
// light (gold once he is a prince), her godfather a wide dark shape in violet. Rats are faint, low, and have a red
// point for an eye; soldiers are bright and upright. The clock plays the clock at twelve.
// The words use no V, W, X or Z, K only in the Nutcracker's name, and M only in Christmas and in Plum; numbers are
// written as digits.
namespace nut {
using namespace carol;
constexpr uint32_t ROSY = 0xFF6088, REDCOAT = 0xFF1808, VIOLET = 0x9040FF, RATEYE = 0xFF0000, FIR = 0x20FF30,
                   SILVER = 0xC8B8FF, BRASS = 0xFFB020, STRINGS = 0xD0E0FF, MINT = 0x60FFB0, LEMON = 0xFFE060,
                   LILAC = 0xB080FF, CANDY = 0xFF70B0, JADE = 0x20FF80, DEEP = 0x3020C0;
constexpr uint8_t TOP = 0x01, BASE = 0x08, NUT = 0x31, SMALL = LOW_R, CLOAK = 0x37, HEAD = 0x63, RAT = 0x5C;
constexpr int CLARA = 3, HE = 4;

// ---------------------------------------------------------------- the music
struct Note { int8_t p; uint8_t len, v; };  // key (a MIDI number; REST = none), length in ticks (a quarter = 12), voice
constexpr int8_t REST = -1;
template <int N> constexpr int ticks(const Note (&n)[N]) {
  int s = 0;
  for (int k = 0; k < N; ++k) s += n[k].len;
  return s;
}
// Plays n from its beginning, t ms in. tick: ms per tick. lo, hi: the keys at the two ends of the tubes. colour:
// one for each voice. ring: how long a struck note rings, ms. held: notes sound for their whole length (wind and
// strings) instead of dying away from the stroke (bells, plucked strings).
int keyTube = -1, keyNote = 0;  // where the note being played is (-1: none yet), and which one it is
uint8_t keyBar = 0;
void keys(int t, const Note *n, int count, int tick, int lo, int hi, const uint32_t *colour, int ring, bool held,
          int peak = 235) {
  int at = 0, latest = -1;
  keyTube = -1;
  for (int k = 0; k < count && at * tick <= t; at += n[k++].len)
    if (n[k].p != REST) latest = k;
  at = 0;
  for (int k = 0; k < count; ++k) {
    int x = t - at * tick, len = n[k].len * tick;
    at += n[k].len;
    if (x < 0) break;
    if (n[k].p == REST || x > len + ring * 5) continue;
    float e = !held ? pulse(x, float(ring)) : x < len ? 0.6f + 0.4f * pulse(x, 150.0f) : 0.6f * pulse(x - len, float(ring));
    if (e < 0.04f) continue;
    int pos = constrain((n[k].p - lo) * 23 / max(hi - lo, 1), 0, 23), tube = pos / 3;
    uint8_t bar = pos % 3 == 0 ? BASE : pos % 3 == 1 ? SEG_G : TOP;
    if (k == latest) { seg(tube, bar, int(peak * (0.45f + 0.55f * e))); keyTube = tube; keyBar = bar; keyNote = k; }
    else faint(tube, bar, int(125 * e));
    led(tube, dimmed(colour[n[k].v], int(255 * e)));
  }
}

// The March (G major, 4/4): the brass fanfare, the strings' answer.
#define FANFARE {62, 6}, {62, 2}, {62, 2}, {62, 2}, {64, 6}, {64, 6}, {66, 6}, {62, 6}, {64, 12}
#define ANSWER_1 {60, 6, 1}, {62, 6, 1}, {60, 6, 1}, {59, 6, 1}, {57, 6, 1}, {55, 6, 1}, {54, 6, 1}, {57, 6, 1}
#define ANSWER_2 {59, 6, 1}, {60, 6, 1}, {59, 6, 1}, {57, 6, 1}, {55, 6, 1}, {54, 6, 1}, {52, 6, 1}, {51, 6, 1}
constexpr Note MARCH[] = {FANFARE, ANSWER_1, FANFARE, ANSWER_2, FANFARE, ANSWER_1, FANFARE, {67, 24}};
constexpr int MARCH_TICK = 33, MARCH_MS = ticks(MARCH) * MARCH_TICK + 700;
const uint32_t MARCH_COLOURS[] = {BRASS, STRINGS};
void march(int t, int, bool) {
  int step = t / (12 * MARCH_TICK);  // a rank of tin soldiers, a step to the beat
  for (int i = 0; i < DIGITS; ++i) {
    led(i, hollyAt(i, 34));
    faint(i, (i + step) & 1 ? UP_L | LOW_L : UP_R | LOW_R, 58);
  }
  keys(t, MARCH, sizeof MARCH / sizeof *MARCH, MARCH_TICK, 51, 67, MARCH_COLOURS, 140, true);
}

// The Dance of the Sugar Plum Fairy (E minor, 2/4): two bars of plucked strings, the celesta's phrase, the bass
// clarinet's run down, the second phrase, the run, the first phrase again.
#define PLUM_1 {REST, 6}, {67, 3}, {64, 3}, {67, 6}, {66, 6}, {63, 6}, {64, 6}, {62, 3}, {62, 3}, {62, 6}, \
               {61, 3}, {61, 3}, {61, 6}, {60, 3}, {60, 3}, {60, 6}, {59, 3}, {64, 3}, {60, 3}, {64, 3}, {59, 6}, {REST, 6}
#define PLUM_2 {60, 6}, {59, 6}, {67, 3}, {67, 3}, {67, 6}, {66, 3}, {66, 3}, {66, 6}, {64, 3}, {64, 3}, {64, 6}, \
               {63, 3}, {66, 3}, {64, 3}, {66, 3}, {63, 6}, {REST, 6}
constexpr Note PLUM[] = {{REST, 48}, PLUM_1, {REST, 24}, PLUM_2, {REST, 24}, PLUM_1};
constexpr int PLUM_TICK = 75, PLUM_BAR = 24 * PLUM_TICK, PLUM_MS = ticks(PLUM) * PLUM_TICK + 1500;
const uint32_t PLUM_COLOURS[] = {SILVER};
void sugarPlum(int t, int, bool) {
  int bar = t / PLUM_BAR, in = t % PLUM_BAR, beat = in / (6 * PLUM_TICK);
  if (bar < 15) {  // the plucked strings: a soft light at both ends on every quaver, the first of each pair deeper
    float e = pulse(in % (6 * PLUM_TICK), 110.0f);
    for (int i : {0, DIGITS - 1}) led(i, dimmed(beat & 1 ? 0x5038A0 : DEEP, int((beat & 1 ? 70 : 110) * e)));
  }
  if (bar == 6 || bar == 10) {  // the bass clarinet: a dark run from the right end to the left
    int at = 7 - in * 8 / (18 * PLUM_TICK);
    if (at >= 0) { faint(at, BASE, 115); led(at, dimmed(0x2040FF, 150)); }
  }
  keys(t, PLUM, sizeof PLUM / sizeof *PLUM, PLUM_TICK, 59, 67, PLUM_COLOURS, 300, false);
  if (keyTube >= 0)  // the Fairy: on the key that is sounding, on the other foot each time
    seg(keyTube, keyBar == BASE ? (keyNote & 1 ? LOW_L : LOW_R) : (keyNote & 1 ? UP_L : UP_R), 0);
}

// The Waltz of the Flowers (3/4; here in G): the four horns' theme, the clarinet's answer, the theme again and the
// long answer, then the strings' tune.
constexpr Note FLOWERS[] = {
  {50, 12}, {55, 12}, {59, 12}, {60, 24}, {59, 12}, {59, 36},
  {REST, 12, 1}, {50, 6, 1}, {52, 6, 1}, {53, 6, 1}, {55, 6, 1}, {56, 6, 1}, {59, 6, 1}, {56, 6, 1}, {59, 6, 1}, {57, 12, 1},
  {50, 12}, {55, 12}, {59, 12}, {50, 12}, {55, 12}, {59, 12}, {60, 12}, {59, 12}, {57, 12}, {62, 24}, {55, 12},
  {REST, 12, 1}, {53, 6, 1}, {55, 6, 1}, {56, 6, 1}, {57, 6, 1}, {59, 6, 1}, {62, 6, 1}, {59, 6, 1}, {62, 6, 1}, {60, 12, 1},
  {REST, 12, 1}, {57, 6, 1}, {59, 6, 1}, {60, 6, 1}, {62, 6, 1}, {63, 6, 1}, {66, 6, 1}, {64, 6, 1}, {63, 6, 1}, {64, 6, 1}, {66, 6, 1},
  {69, 6, 1}, {67, 6, 1}, {66, 6, 1}, {67, 6, 1}, {64, 6, 1}, {60, 6, 1}, {59, 24, 1}, {57, 12, 1},
  {REST, 24, 2}, {64, 12, 2}, {67, 36, 2}, {66, 4, 2}, {67, 4, 2}, {66, 4, 2}, {65, 12, 2}, {66, 12, 2}, {72, 36, 2}, {71, 36, 2},
  {69, 36, 2},
};
constexpr int FLOWERS_TICK = 27, FLOWERS_BAR = 36 * FLOWERS_TICK, FLOWERS_MS = ticks(FLOWERS) * FLOWERS_TICK + 2600;
constexpr int FLOWERS_TUNE = 15 * FLOWERS_BAR;  // where the strings come in
const uint32_t FLOWERS_COLOURS[] = {0xFFB040, MINT, 0xFF5090};
void flowers(int t, int len, bool) {
  int in = t % FLOWERS_BAR, beat = in / (12 * FLOWERS_TICK), bloom = constrain((t - FLOWERS_TUNE) * 255 / 3000, 0, 255);
  int out = min(255, (len - t) * 255 / 1500);
  float e = pulse(in % (12 * FLOWERS_TICK), 120.0f);
  for (int i = 0; i < DIGITS; ++i) {  // one-two-three under it all, and once the strings sing, every light in flower
    uint32_t petal = away(i) & 1 ? 0xFF5090 : 0xFFB040;
    led(i, dimmed(petal, ((beat ? 16 : 34) * int(100 * e) / 100 + bloom * (60 + int(50 * flutter(i + 70, 500))) / 255) * out / 255));
    uint8_t stem = (i + t / (12 * FLOWERS_TICK)) & 1 ? UP_L | LOW_R : UP_R | LOW_L;  // the flowers, swaying
    if (bloom > 120) seg(i, stem, (150 + 105 * (bloom - 120) / 135) * out / 255);
    else faint(i, stem, (46 + bloom / 3) * out / 255);
  }
  keys(t, FLOWERS, sizeof FLOWERS / sizeof *FLOWERS, FLOWERS_TICK, 50, 72, FLOWERS_COLOURS, 260, true,
       (bloom > 0 ? 255 : 215) * out / 255);
}

// ---------------------------------------------------------------- the lights the narrator stands in
void parlour(int level = 150) {
  candles(level);
  for (int i = 1; i < DIGITS - 1; ++i) led(i, hollyAt(i, level * 2 / 5));
}
void moonlit(int share = 22) { wash(0x4060FF, share); }
void peril() {  // the rats are about
  moonlit(14);
  for (int i = 5; i < DIGITS; ++i) led(i, dimmed(RATEYE, 34 + int(30 * flutter(i + 60, 300))));
}
void sugar(int share) {  // the Land of Sugar: four pastels, the same on both sides of the middle, drifting
  static const uint32_t PASTEL[4] = {CANDY, MINT, LEMON, LILAC};
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(PASTEL[(away(i) + millis() / 2600) % 4], share * (75 + int(25 * flutter(i + 90, 700))) / 100));
}

// ---------------------------------------------------------------- pictures
void godfather(int t, int len, bool) {  // a wide dark shape comes in from the left; the candles duck as it passes
  int v = swell(t, len, 300, 400), at = min(2, t / 650);
  candles(t < 1900 ? 70 : 130);
  seg(at, CLOAK, 140 * v / 255);
  led(at, dimmed(VIOLET, 150 * v / 255));
}
void gift(int t, int len, bool) {  // he holds it out: there it is, in its red coat, beside her
  int v = swell(t, len, 400, 400);
  candles(140);
  seg(2, CLOAK, 105 * v / 255);
  led(2, dimmed(VIOLET, 90 * v / 255));
  seg(CLARA, SMALL, 150 * v / 255);
  led(CLARA, dimmed(ROSY, 130 * v / 255));
  if (t < 900) return;
  seg(HE, NUT, (150 + int(70 * pulse(t - 900, 300.0f))) * v / 255);
  led(HE, dimmed(blend(REDCOAT, 0xFFE0A0, int(255 * pulse(t - 900, 300.0f))), 190 * v / 255));
}
void snap(int t, int len, bool) {  // her brother, from the other side: a snatch, a white crack, and it hangs broken
  int v = swell(t, len, 200, 400);
  bool broken = t >= 900;
  candles(130);
  seg(CLARA, SMALL, 150 * v / 255);
  led(CLARA, dimmed(ROSY, 130 * v / 255));
  seg(t < 500 ? 6 : 5, LOW_L, 150 * v / 255);
  seg(HE, broken ? UP_L | LOW_L | SEG_DP : NUT, (broken ? 90 : 170) * v / 255);
  led(HE, dimmed(REDCOAT, (broken ? 50 : 180) * v / 255));
  if (broken) fxLed[HE] = blend(fxLed[HE], 0xFFFFFF, int(255 * pulse(t - 900, 120.0f)));
}
void bound(int t, int len, bool) {  // bound up in her ribbon and laid under the tree
  int v = swell(t, len, 400, 500);
  candles(110);
  seg(CLARA, SMALL, 150 * v / 255);
  seg(HE, NUT, 110 * v / 255);
  for (int i : {CLARA, HE}) led(i, dimmed(ROSY, 130 * v / 255));
}
void lightsOut(int t, int, bool) {  // the lights go out from the ends inwards, two by two, and it is night
  for (int i = 0; i < DIGITS; ++i) {
    int x = t - 300 - fromEnd(i) * 620;
    if (x < 0) led(i, fromEnd(i) ? hollyAt(i, 70) : dimmed(FLAME, 150));
    else led(i, dimmed(blend(FLAME, 0x4060FF, x * 255 / 500), x < 500 ? 60 - x * 40 / 500 : 20));
  }
}
// The clock plays the clock: 23-59-57 to 00-00-00, then twelve strokes with their number.
constexpr int STROKE = 520, MIDNIGHT_MS = 4000 + 12 * STROKE + 900;
void midnight(int t, int, bool) {
  if (t < 4000) {
    int s = 57 + t / 1000;
    clockFrame(f, s < 60 ? 23 : 0, s < 60 ? 59 : 0, s % 60, hours12);
    memset(bright, 120 + int(70 * pulse(t % 1000, 200.0f)), sizeof bright);
    moonlit(26);
    return;
  }
  int k = min(11, (t - 4000) / STROKE), x = (t - 4000) - k * STROKE;
  float e = pulse(x, 300.0f);
  char num[3];
  snprintf(num, sizeof num, "%d", k + 1);
  put(num, 3, 110 + int(110 * e));
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(BELL, int(210 * pulse(x - away(i) * 45, 300.0f))));
}
// The tree rises: bars and uprights from the bottom of each tube to its top, the middle first, until it fills the
// display, and its candles and baubles come out under it.
void treeGrows(int t, int len, bool) {
  static const uint8_t UPTO[6] = {0, BASE, BASE | LOW_L | LOW_R, 0x5C, 0x7E, 0x7F};
  int out = swell(t, len, 0, 600);
  for (int i = 0; i < DIGITS; ++i) {
    int level = constrain((t - 300 - away(i) * 520) / 420, 0, 5);
    if (!level) continue;
    seg(i, UPTO[level], (95 + level * 25) * out / 255);
    if (level < 5) faint(i, UPTO[level + 1], 60 * out / 255);  // the next of it, coming
    led(i, level == 5 ? hollyAt(i, 170 * out / 255) : dimmed(FIR, (40 + level * 22) * out / 255));
  }
}
void eyes(int t, int len, bool) {  // in the dark, from the right: red points, one after the other, and low shapes under them
  int v = swell(t, len, 0, 400);
  uint32_t n = millis();
  for (int i = 2; i < DIGITS; ++i) {
    int x = t - 400 - (DIGITS - 1 - i) * 430;
    if (x < 0) continue;
    seg(i, SEG_DP, min(130, x) * v / 255);
    led(i, dimmed(RATEYE, min(80, x / 4) * v / 255));
    if (x > 900) faint(i, (n / 210 + i) & 1 ? RAT : 0x54, 62 * v / 255);
  }
}
void lord(int t, int len, bool) {  // seven heads, one after the other, each under a point of gold
  int v = swell(t, len, 0, 500);
  for (int i = 1; i < DIGITS; ++i) {
    int x = t - 300 - (DIGITS - 1 - i) * 300;
    if (x < 0) continue;
    seg(i, HEAD | SEG_DP, min(165, 60 + x / 3) * v / 255);
    led(i, dimmed(blend(VIOLET, RATEYE, 90), 130 * v / 255));
    if (hash(millis() / 140, i + 40) % 5 == 0) led(i, dimmed(X_GOLD, 190 * v / 255));
  }
}
// The battle. Soldiers from the left, bright and upright, stepping; rats from the right, faint and low. The line
// between them sways and is pushed back. A cannon goes off at the line; the bugle is the March's rhythm in gold.
void battle(int t, int len, bool) {
  int v = swell(t, len, 300, 500);
  uint32_t n = millis();
  float line = 4.6f - 2.6f * t / len + 1.1f * sinf(t / 520.0f);  // the first tube the rats hold
  int shot = t % 760;
  bool step = n / 190 & 1;
  for (int i = 0; i < DIGITS; ++i) {
    if (i < line) {
      seg(i, (i & 1) ^ step ? UP_L | LOW_L : UP_R | LOW_R, 190 * v / 255);
      led(i, dimmed(i & 1 ? REDCOAT : X_GOLD, 95 * v / 255));
    } else {
      faint(i, (n / 160 + i) & 1 ? RAT : 0x54, 66 * v / 255);
      seg(i, SEG_DP, 120 * v / 255);
      led(i, dimmed(RATEYE, 62 * v / 255));
    }
  }
  int gun = constrain(int(line) - 1, 0, DIGITS - 1);
  if (shot < 70) { seg(gun, 0x7F, 255 * v / 255); fxLed[gun] = dimmed(0xFFFFFF, 255 * v / 255); }
  else if (shot < 360) {  // the ball
    int at = gun + 1 + (shot - 70) / 75;
    if (at < DIGITS) { seg(at, TOP, 230 * v / 255); led(at, dimmed(0xFFD060, 150 * v / 255)); }
  }
}
// Clara's shoe: from her, at the left end, up and over the Nutcracker to the rat lord's heads. They go out.
void shoe(int t, int len, bool) {
  constexpr int T_THROW = 700, T_HIT = T_THROW + 4 * 130;
  int v = swell(t, len, 300, 0);
  seg(0, SMALL, 170 * v / 255);
  led(0, dimmed(ROSY, 150 * v / 255));
  seg(2, NUT, 150 * v / 255);
  led(2, dimmed(REDCOAT, 120 * v / 255));
  for (int i = 4; i < DIGITS; ++i) {
    int x = t - T_HIT - (i - 4) * 170;  // since this head went out
    if (x < 0) { seg(i, HEAD | SEG_DP, 160 * v / 255); led(i, dimmed(blend(VIOLET, RATEYE, 90), 130 * v / 255)); }
    else led(i, dimmed(0xFFFFFF, int(255 * pulse(x, 160.0f))));
  }
  if (t >= T_THROW && t < T_HIT) {
    int at = (t - T_THROW) / 130;
    seg(at, at ? TOP : UP_R, 255);
    led(at, dimmed(ROSY, 220));
  }
}
void prince(int t, int len, bool) {  // his light turns from red to gold and fills the room
  int v = swell(t, len, 400, 600), k = constrain((t - 600) * 255 / 1800, 0, 255);
  seg(CLARA, SMALL, 170 * v / 255);
  led(CLARA, dimmed(ROSY, 150 * v / 255));
  seg(HE, NUT, (140 + 115 * k / 255) * v / 255);
  for (int i = 0; i < DIGITS; ++i) {
    int reach = k * 255 / (255 + abs(i - HE) * 150) * k / 255;
    led(i, dimmed(i == HE ? blend(REDCOAT, X_GOLD, k) : X_GOLD, (i == HE ? 150 + 105 * k / 255 : reach * 150 / 255) * v / 255));
  }
  if (k > 200) glints(30);
}
// The flurries' waltz: a flake in every tube, falling one step on every beat, so the whole fall dances in three; on
// each bar a different third of them is bright, the rest faint, and the figure turns.
void flurries(int t, int len, bool) {
  constexpr int BEAT = 360;
  int v = swell(t, len, 600, 800), beat = t / BEAT, bar = beat / 3;
  float e = pulse(t % BEAT, 130.0f);
  for (int i = 0; i < DIGITS; ++i) {
    uint8_t sg = (i & 1 ? girl::FALL_L : girl::FALL_R)[(beat + i * 2) % 5];
    if ((i + bar) % 3 == 0) seg(i, sg, (150 + int(70 * e)) * v / 255);
    else faint(i, sg, 72 * v / 255);
    led(i, dimmed((i + bar) % 3 == 0 ? 0xE0F0FF : FROST, ((beat % 3 ? 40 : 70) + int((beat % 3 ? 40 : 110) * e)) * v / 255));
  }
}
void castle(int t, int len, bool) {  // the Land of Sugar: towers of spun sugar, glittering
  int v = swell(t, len, 600, 500);
  for (int i = 0; i < DIGITS; ++i) {
    faint(i, away(i) & 1 ? CLOAK : UP_L | UP_R | TOP, 80 * v / 255);
    if (hash(millis() / 170, i + 10) % 4 == 0) seg(i, SEG_DP, 200 * v / 255);
  }
  sugar(150 * v / 255);
}
// Chocolate, Spanish: two trumpets leaping out from the middle and back, a heel on the first beat of three, castanets,
// red and gold.
void chocolate(int t, int len, bool) {
  static const int8_t LEAP[6] = {0, 2, 1, 3, 2, 3};  // how far from the middle the pair is, quaver by quaver
  constexpr int BEAT = 300;
  int v = swell(t, len, 200, 400), k = t / (BEAT / 2), x = t % (BEAT / 2), beat = t / BEAT;
  float e = pulse(t % BEAT, 110.0f);
  for (int i = 0; i < DIGITS; ++i) {
    bool here = away(i) == LEAP[k % 6];
    if (here && x < 110) seg(i, k % 3 == 0 ? TOP : k % 3 == 1 ? SEG_G : TOP | SEG_G, 230 * v / 255);
    if (beat % 3 == 0 && t % BEAT < 90) faint(i, BASE, 115 * v / 255);
    led(i, dimmed(away(i) & 1 ? 0xFF2010 : X_GOLD, (40 + int(150 * e) * (here ? 100 : 55) / 100) * v / 255));
    if (hash(t / 75, i + 5) % 5 == 0) faint(i, SEG_DP, 100 * v / 255);  // castanets
  }
}
// Coffee, Arabian: a drone that breathes, deep blue, and one slow line wandering over it.
void coffee(int t, int len, bool) {
  int v = swell(t, len, 900, 900);
  float at = 3.5f + 3.2f * sinf(t / 1500.0f), high = sinf(t / 900.0f);
  for (int i = 0; i < DIGITS; ++i) {
    float breath = 0.5f + 0.5f * sinf(t / 1100.0f - i * 0.25f);
    faint(i, BASE, (40 + int(40 * breath)) * v / 255);
    led(i, dimmed(DEEP, (50 + int(60 * breath)) * v / 255));
  }
  int i = int(roundf(at));
  seg(i, high > 0.35f ? TOP : high < -0.35f ? BASE : SEG_G, 210 * v / 255);
  led(i, dimmed(0xFF8020, 150 * v / 255));
}
// Tea, Chinese: two bassoons bouncing at the left, and at the right a flute that runs up and trills.
void tea(int t, int len, bool) {
  constexpr int BAR = 1240;
  int v = swell(t, len, 200, 400), in = t % BAR;
  int bounce = t / 310 & 1;
  faint(bounce, BASE, 110 * v / 255);
  led(bounce, dimmed(JADE, int(120 * pulse(t % 310, 120.0f)) * v / 255));
  if (in < 420) {  // the run
    int at = 2 + in / 70;
    if (at < DIGITS) { seg(at, (in / 70) & 1 ? SEG_G : TOP, 225 * v / 255); led(at, dimmed(0xFF3020, 170 * v / 255)); }
  } else if (in < 900) {  // the trill
    seg(7, (in / 45) & 1 ? TOP : SEG_G, 235 * v / 255);
    seg(6, (in / 45) & 1 ? SEG_G : TOP, 180 * v / 255);
    led(7, dimmed(0xFF3020, 200 * v / 255));
    led(6, dimmed(JADE, 150 * v / 255));
  }
}
// Candy canes, Russian: the trepak's stamp, faster and faster: STAMP ta-ta STAMP ta-ta, STAMP STAMP STAMP, the
// dancers squatting and leaping by turns.
void trepak(int t, int len, bool) {
  static const uint8_t KIND[16] = {2, 0, 1, 1, 2, 0, 1, 1, 2, 0, 2, 0, 2, 0, 0, 0};  // stamp, nothing, tap, in semiquavers
  int v = swell(t, len, 100, 300);
  float beats = t / 150.0f + float(t) * t / (len * 260.0f);  // semiquavers so far: it speeds up
  int k = int(beats), x = int((beats - k) * 150);
  int kind = KIND[k % 16];
  bool last = t > len - 700;
  if (last) { memset(f, 0x7F, sizeof f); memset(bright, 255 * v / 255, sizeof bright); wash(0xFFFFFF, 200 * v / 255); return; }
  float e = pulse(x, 60.0f);
  for (int i = 0; i < DIGITS; ++i) {
    bool up = ((i + k / 4) & 1) != 0;
    if (kind == 2) {
      seg(i, up ? UP_L | UP_R | TOP : LOW_L | LOW_R | BASE, (150 + int(100 * e)) * v / 255);
      led(i, dimmed(up ? 0xFFFFFF : 0xFF1010, (80 + int(175 * e)) * v / 255));
    } else if (kind == 1) {
      faint(i, up ? TOP : BASE, 105 * v / 255);
      led(i, dimmed(0xFF1010, int(90 * e) * v / 255));
    }
  }
}
// The reed pipes: three flutes together, a third apart, stepping about in short notes.
void pipes(int t, int len, bool) {
  static const int8_t GO[8] = {1, 3, 2, 4, 3, 5, 4, 2};
  static const uint8_t BAR3[3] = {BASE, SEG_G, TOP};
  constexpr int NOTE = 230;
  int v = swell(t, len, 200, 400), k = t / NOTE, x = t % NOTE;
  bool quick = k % 4 == 2;  // two short ones in the third place
  bool on = quick ? x % (NOTE / 2) < 75 : x < 140;
  for (int j = 0; j < 3; ++j) {
    int i = GO[k % 8] + j;
    if (on) seg(i, BAR3[(j + k) % 3], 220 * v / 255);
    led(i, dimmed(j == 1 ? LILAC : MINT, (on ? 190 : 60) * v / 255));
  }
}
void farewell(int t, int len, bool) {  // the sleigh lifts out of the top of the display, and the colours pale to morning
  int at = t / 420, v = swell(t, len, 300, 900);
  sugar(mix(130, 0, t, len - 600));
  wash(0xFFB090, mix(0, 40, t - 1200, len - 1200));
  if (at < DIGITS) {
    seg(at, at < 3 ? RAT : at < 5 ? HEAD : TOP, 215 * v / 255);
    led(at, dimmed(X_GOLD, 190 * v / 255));
    if (at > 0) faint(at - 1, at < 4 ? BASE : SEG_G, 80 * v / 255);
  }
}
void dawn(int t, int len, bool) {  // morning in the parlour: she is asleep under the tree, the wooden soldier beside her
  int v = swell(t, len, 700, 700);
  wash(0xFFB090, 44 * v / 255);
  for (int i = 5; i < DIGITS; ++i) { faint(i, 0x7E, 62 * v / 255); led(i, dimmed(FIR, 60 * v / 255)); }
  seg(CLARA, SMALL, 170 * v / 255);
  led(CLARA, dimmed(ROSY, 150 * v / 255));
  seg(HE, NUT, 120 * v / 255);
  led(HE, dimmed(REDCOAT, 90 * v / 255));
}

const Scene SCENES[] = {
  {[](int t, int d, bool) { tell(t, d, "The Nutcracker", 160); candles(mix(0, 170, t, 2500)); }, tellMs("The Nutcracker")},
  SAY("a Christmas ballet in lights", 140, parlour(mix(60, 150, t, d))),
  // the party
  SAY("It is the night before Christmas", 140, parlour()),
  SAY("In a great house the candles are lit", 145, parlour()),
  SAY("and the tree glitters", 155, parlour(), glints(30)),
  SAY("Garlands and sugar apples hang on it", 150, parlour(), glints(20)),
  SAY("The children are let in at last", 150, parlour()),
  SAY("Clara and her brother parade to a bright tune", 155, parlour()),
  {march, MARCH_MS},
  SAY("At the door stands a tall figure in a long cape", 130, candles(90), led(0, dimmed(VIOLET, mix(0, 130, t, d)))),
  {godfather, 2600},
  SAY("It is her godfather the old toy builder", 140, parlour(110), led(0, dimmed(VIOLET, 120))),
  SAY("He has one eye and a head full of springs", 140, parlour(110), led(0, dimmed(VIOLET, 120))),
  SAY("He can build things that dance", 145, parlour(120)),
  SAY("He has brought a gift for Clara", 150, parlour(130), led(CLARA, dimmed(ROSY, 120))),
  SAY("a little painted soldier", 150, parlour(130), led(HE, dimmed(REDCOAT, 150))),
  SAY("that can split nuts in his teeth", 150, parlour(130), led(HE, dimmed(REDCOAT, 150))),
  SAY("a Nutcracker", 175, candles(140), led(HE, dimmed(REDCOAT, 200))),
  {gift, 3200},
  SAY("Clara adores it at first sight", 155, parlour(130), led(CLARA, dimmed(ROSY, 150))),
  SAY("Her brother snatches it", 150, parlour(120)),
  SAY("and its chin snaps off", 150, parlour(110), wash(0xFFFFFF, int(230 * pulse(t - 2600, 130.0f)))),
  {snap, 2600},
  SAY("Clara binds it up in her ribbon", 145, candles(110), led(CLARA, dimmed(ROSY, 130)), led(HE, dimmed(ROSY, 130))),
  SAY("and lays it under the tree", 140, candles(100), led(HE, dimmed(ROSY, 110))),
  {bound, 2600},
  SAY("The guests go and the lights go out", 125, lightsOut(t * 3600 / d, 0, false)),
  // midnight
  SAY("but Clara can not sleep", 115, moonlit(), led(CLARA, dimmed(ROSY, 90))),
  SAY("She tiptoes to the tree", 115, moonlit(), led(CLARA + (t > 2500), dimmed(ROSY, 90))),
  SAY("The old bell tolls 12", 125, moonlit(26)),
  {midnight, MIDNIGHT_MS},
  SAY("The tree begins to rise", 135, moonlit(), wash(FIR, mix(0, 50, t, d))),
  SAY("higher and higher", 150, wash(FIR, 60)),
  {treeGrows, 5600},
  SAY("The toys in the cupboard stir", 125, moonlit(), glints(15)),
  SAY("or is it Clara getting little", 130, moonlit(), led(CLARA, dimmed(ROSY, 90))),
  SAY("She is no taller than the Nutcracker", 130, moonlit(), led(CLARA, dimmed(ROSY, 90)), led(HE, dimmed(REDCOAT, 110))),
  SAY("In the night a rustling", 105, moonlit(14)),
  SAY("and red eyes", 110, peril()),
  {eyes, 4200},
  SAY("Rats led by a lord of 7 heads", 120, peril()),
  {lord, 3400},
  // the battle
  SAY("The Nutcracker springs to life", 170, moonlit(), led(HE, dimmed(REDCOAT, mix(60, 230, t, 1200)))),
  SAY("He calls up the tin soldiers", 165, moonlit(), holly(mix(0, 90, t, d))),
  SAY("Bugles call", 180, soft(X_GOLD, 110)),
  SAY("The cannons roar", 185, moonlit(), wash(0xFFFFFF, int(255 * pulse(t % 900, 100.0f)))),
  {battle, 7000},
  SAY("The gingerbread soldiers are eaten", 135, peril()),
  SAY("The battle goes badly", 130, peril()),
  SAY("The rat lord has the Nutcracker cornered", 130, peril(), led(HE, dimmed(REDCOAT, 70))),
  SAY("Clara pulls off her shoe", 150, moonlit(), led(0, dimmed(ROSY, 170))),
  SAY("and hurls it at the rat", 165, moonlit(), led(0, dimmed(ROSY, 170))),
  {shoe, 3600},
  SAY("The rats flee", 150, moonlit(30)),
  SAY("and the Nutcracker is a Nutcracker no longer", 160, moonlit(), led(HE, dimmed(blend(REDCOAT, X_GOLD, t * 255 / d), 190))),
  SAY("Before her stands a prince", 185, soft(X_GOLD, 110)),
  {prince, 4200},
  SAY("Clara has ended the spell he says", 180, soft(X_GOLD, 120)),
  // the journey
  SAY("He leads her out into the night", 160, moonlit(40)),
  SAY("through a forest of firs glittering in frost", 160, wash(FROST, 50), glints(25)),
  SAY("The flurries dance around the pair", 165, wash(FROST, 60)),
  {flurries, 8640},
  SAY("and on to the Land of Sugar", 175, sugar(mix(0, 130, t, d))),
  SAY("Its castle is spun candy", 180, sugar(140)),
  {castle, 3400},
  SAY("Its fountains run orange and its paths are sugar", 180, sugar(140), glints(20)),
  SAY("The Sugar Plum Fairy greets the children", 185, sugar(120), led(3, dimmed(SILVER, 200)), led(4, dimmed(SILVER, 200))),
  SAY("She seats the pair on a throne of sugar", 185, sugar(130)),
  SAY("For Clara's courage a feast of dances", 190, sugar(140)),
  SAY("Chocolate dances Spanish", 195, soft(0xFF2010, 110)),
  {chocolate, 5400},
  SAY("Coffee dances Arabian", 150, soft(DEEP, 120)),
  {coffee, 7000},
  SAY("Tea dances Chinese", 190, soft(JADE, 90)),
  {tea, 4960},
  SAY("Candy canes dance Russian", 200, holly(140)),
  {trepak, 6400},
  SAY("The reed pipes pipe a tune", 185, sugar(120)),
  {pipes, 5520},
  SAY("Then the Fairy herself", 170, wash(SILVER, mix(20, 70, t, d))),
  SAY("light as sugar on bells of glass", 170, wash(SILVER, 60), glints(25)),
  {sugarPlum, PLUM_MS},
  SAY("And last all the roses of the garden", 200, soft(0xFF5090, 110)),
  {flowers, FLOWERS_MS},
  // home
  SAY("Too soon it is ending", 170, sugar(100)),
  SAY("A sleigh lifts Clara into the air", 175, sugar(90)),
  {farewell, 4200},
  SAY("At sunrise she lies under the tree", 150, wash(0xFFB090, 40), led(CLARA, dimmed(ROSY, 110))),
  SAY("the Nutcracker in her lap", 150, wash(0xFFB090, 40), led(CLARA, dimmed(ROSY, 110)), led(HE, dimmed(REDCOAT, 110))),
  {dawn, 4400},
  SAY("Had it been real", 150, wash(0xFFB090, 40)),
  SAY("Clara is sure of it", 190, soft(X_GOLD, 120), glints(30)),
  {[](int t, int d, bool enter) { counting(t, d, enter, -1, X_GOLD); }, 9000},  // the clock goes on
};
#undef SAY
constexpr int N = sizeof SCENES / sizeof *SCENES;
}  // namespace nut
