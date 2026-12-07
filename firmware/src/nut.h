// The Nutcracker: the Christmas ballet (Hoffmann's tale, Tchaikovsky's music) told in sentences, pictures and, since
// the clock has no voice, music played as light. Ten and a half minutes. Included by main.cpp inside namespace acts, after
// grinch.h.
//
// The music. The eight tubes are a keyboard: a tune's lowest key is the bottom bar of the left tube, its highest the
// top bar of the right one, three keys to a tube. A note lights its bar and the light under its tube, and rings on:
// the note being played is bright, the ones still dying away are faint. Three tunes are played note for note, in
// their own time: the March, the Dance of the Sugar Plum Fairy (the celesta's first strain) and the Waltz of the
// Flowers (the horns' theme, the clarinet's answer, the strings' tune). The other dances are their rhythm, their
// register and a colour each: Spanish, Arabian, Chinese, Russian, the flurries' waltz.
// The Sugar Plum Fairy, the Trepak and the Waltz keep the time of one recorded performance each (follow() and the
// tables of beat times beside the tunes), not a metronome's, so that recording stays in step under a film of the clock.
// Notes are the level bars; the uprights are left for dancers. Under the March a rank of tin soldiers steps in time;
// the Sugar Plum Fairy is one small bright stroke that stands on whichever key is sounding; under the Waltz the
// flowers sway in three, and when the strings come in they are bright.
//
// What things are: Clara is an upright stroke in a rose light, tall at the party and small once the tree has risen;
// the Nutcracker is a small faint stroke while he is a toy, a tall figure with a hat in a red light once he is as big
// as she is, and gold as a prince. Her godfather is a wide dark shape in violet, and his light is there again at
// twelve. Rats are faint, low, and have a red point for an eye; soldiers are bright and upright. The clock plays
// the clock at twelve, and the story ends on the seconds left until it strikes twelve again.
// The night runs out. He is a prince only until the bell tolls 7, and Clara asks for a long night; so before every
// dance the clock strikes the hour, the two of them stand in what is left of the gold, and one tube of it goes out.
// Each dance is what one hour buys. At six nothing goes out: she begs for one last dance. At seven the room's last
// gold goes, and then his coat's. From four o'clock on, morning comes in under the right-hand tubes.
// The tubes reach full brightness once, when the strings come in in the Waltz of the Flowers, and the morning
// after it is the dimmest light in the show. What was said of the gift ("a little painted soldier") is said again of
// what lies in her lap; what she threw is what is missing.
// The words use no V, W, X or Z, K only in the Nutcracker's name, and M only in Christmas and in Plum; numbers are
// written as digits.
namespace nut {
using namespace carol;
constexpr uint32_t ROSY = 0xFF6088, REDCOAT = 0xFF1808, VIOLET = 0x9040FF, RATEYE = 0xFF0000, FIR = 0x20FF30,
                   SILVER = 0xC8B8FF, BRASS = 0xFFB020, STRINGS = 0xD0E0FF, MINT = 0x60FFB0, LEMON = 0xFFE060,
                   LILAC = 0xB080FF, CANDY = 0xFF70B0, JADE = 0x20FF80, DEEP = 0x3020C0;
constexpr uint8_t TOP = 0x01, BASE = 0x08, NUT = 0x31, TALL = UP_R | LOW_R, SMALL = LOW_R, TOY = LOW_L, CLOAK = 0x37,
                  HEAD = 0x63, RAT = 0x5C;
constexpr uint32_t MORNING = 0xFFB090;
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

// The March (G major, 4/4, 152 to the minute): the brass fanfare, twice, as Tchaikovsky has it, then four bars of the
// strings running. CALL is the fanfare as a bugle sounds it, at the double.
#define FANFARE {62, 12}, {62, 4}, {62, 4}, {62, 4}, {64, 12}, {64, 12}, {66, 12}, {62, 12}, {64, 24}
#define CALL {62, 6}, {62, 2}, {62, 2}, {62, 2}, {64, 6}, {64, 6}, {66, 6}, {62, 6}, {64, 12}
#define ANSWER_1 {60, 6, 1}, {62, 6, 1}, {60, 6, 1}, {59, 6, 1}, {57, 6, 1}, {55, 6, 1}, {54, 6, 1}, {57, 6, 1}
#define ANSWER_2 {59, 6, 1}, {60, 6, 1}, {59, 6, 1}, {57, 6, 1}, {55, 6, 1}, {54, 6, 1}, {52, 6, 1}, {51, 6, 1}
constexpr Note MARCH[] = {FANFARE, FANFARE, ANSWER_1, ANSWER_2, ANSWER_1,
                          {55, 6, 1}, {57, 6, 1}, {59, 6, 1}, {62, 6, 1}, {67, 24}};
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

// A real performance does not keep a metronome's time. A number that is played to a recording has a table of where
// each step of its score (here a quaver) falls in that recording, in ms from the first; follow() turns the scene's
// time into the score's own, so many ms to the step, and everything written against the score keeps step with the
// playing. Past the last step it carries on at that step's pace.
int follow(int t, const uint16_t *at, int n, int unit) {
  int k = 1;
  while (k < n - 1 && t >= at[k]) ++k;
  return (k - 1) * unit + (t - at[k - 1]) * unit / (at[k] - at[k - 1]);
}

// The Dance of the Sugar Plum Fairy (E minor, 2/4), as Philip Milman's orchestra plays it: the last two of the four
// bars of plucked strings, the celesta's first phrase, the bass clarinet's run down over the bar line, her second
// phrase and the run again. PLUM_AT is that playing, quaver by quaver, from the third bar's first pluck (4.321 s into
// the recording).
#define PLUM_1 {REST, 6}, {67, 3}, {64, 3}, {67, 6}, {66, 6}, {63, 6}, {64, 6}, {62, 3}, {62, 3}, {62, 6}, \
               {61, 3}, {61, 3}, {61, 6}, {60, 3}, {60, 3}, {60, 6}, {59, 3}, {64, 3}, {60, 3}, {64, 3}, {59, 6}, {REST, 6}
#define PLUM_2 {REST, 6}, {67, 3}, {64, 3}, {67, 6}, {66, 6}, {60, 6}, {59, 6}, {67, 3}, {67, 3}, {67, 6}, \
               {66, 3}, {66, 3}, {66, 6}, {64, 3}, {64, 3}, {64, 6}, {63, 3}, {66, 3}, {64, 3}, {66, 3}, {63, 6}, {REST, 6}
constexpr Note PLUM[] = {{REST, 48}, PLUM_1, PLUM_2};
constexpr uint16_t PLUM_AT[] = {
  0, 509, 1029, 1556, 2084, 2602, 3119, 3630, 4143, 4655, 5163, 5681,
  6190, 6715, 7240, 7734, 8223, 8733, 9246, 9750, 10265, 10767, 11291, 11854,
  12379, 12920, 13401, 13917, 14439, 14967, 15499, 15996, 16497, 16999, 17519, 18023,
  18545, 19037, 19569, 20136, 20719,
};
constexpr int PLUM_QUAVERS = sizeof PLUM_AT / sizeof *PLUM_AT;
constexpr int PLUM_TICK = 87, PLUM_BAR = 24 * PLUM_TICK, PLUM_MS = PLUM_AT[PLUM_QUAVERS - 1] + 900;
static_assert(ticks(PLUM) == 6 * (PLUM_QUAVERS - 1), "the Sugar Plum's score and its playing are not the same length");
const uint32_t PLUM_COLOURS[] = {SILVER};
void nightEnds(int tubes);
void sugarPlum(int real, int, bool) {
  nightEnds(2);
  int t = follow(real, PLUM_AT, PLUM_QUAVERS, 6 * PLUM_TICK);
  int in = t % PLUM_BAR, beat = in / (6 * PLUM_TICK);
  if (t < 10 * PLUM_BAR + 3 * PLUM_TICK) {  // the plucked strings: a soft light at both ends on every quaver, the first of each pair deeper
    float e = pulse(in % (6 * PLUM_TICK), 110.0f);
    for (int i : {0, DIGITS - 1}) led(i, dimmed(beat & 1 ? 0x5038A0 : DEEP, int((beat & 1 ? 70 : 110) * e)));
  }
  for (int bar : {5, 9}) {  // the bass clarinet, from the last quaver of each phrase: a dark run from the right end to the left
    int x = t - (bar * PLUM_BAR + 18 * PLUM_TICK), at = 7 - x / PLUM_TICK;
    if (x >= 0 && at >= 0) { faint(at, BASE, 115); led(at, dimmed(0x2040FF, 150)); }
  }
  keys(t, PLUM, sizeof PLUM / sizeof *PLUM, PLUM_TICK, 59, 67, PLUM_COLOURS, 300, false);
  if (keyTube >= 0)  // the Fairy: on the key that is sounding, on the other foot each time
    seg(keyTube, keyBar == BASE ? (keyNote & 1 ? LOW_L : LOW_R) : (keyNote & 1 ? UP_L : UP_R), 0);
}

// The Waltz of the Flowers (3/4; here in G), as the U.S. Army Band plays it. The horns' sixteen bars are heard once
// under the two sentences before; the scene is their second time through, and then the great tune. The horn call
// and the tune are the notes as written; between them the answers, as near as eight tubes can say. FLOWERS_AT is that
// playing, bar by bar, from the horn call's first note (84.667 s into the recording).
constexpr Note FLOWERS[] = {
  {50, 12}, {55, 12}, {59, 12}, {60, 24}, {59, 12}, {59, 36}, {REST, 36},                                // the call
  {50, 12}, {55, 12}, {59, 12}, {60, 12}, {59, 12}, {57, 12}, {62, 24}, {55, 12}, {REST, 36},            // and again
  {REST, 12, 1}, {50, 6, 1}, {52, 6, 1}, {53, 6, 1}, {55, 6, 1}, {56, 6, 1}, {59, 6, 1}, {56, 6, 1}, {59, 6, 1}, {57, 12, 1},
  {50, 12}, {55, 12}, {59, 12}, {62, 24}, {55, 12},
  {REST, 12, 1}, {57, 6, 1}, {59, 6, 1}, {60, 6, 1}, {62, 6, 1}, {63, 6, 1}, {66, 6, 1}, {64, 6, 1}, {63, 6, 1}, {64, 6, 1}, {66, 6, 1},
  {69, 6, 1}, {67, 6, 1}, {66, 6, 1}, {67, 6, 1}, {64, 6, 1}, {60, 6, 1},
  {REST, 24, 2}, {64, 12, 2}, {67, 36, 2}, {66, 4, 2}, {67, 4, 2}, {66, 4, 2}, {65, 12, 2}, {66, 12, 2}, {72, 36, 2}, {71, 36, 2},
  {69, 36, 2},
};
constexpr uint16_t FLOWERS_AT[] = {
  0, 910, 1820, 2730, 3611, 4503, 5394, 6271, 7149, 7997, 8841, 9739,
  10617, 11534, 12438, 13349, 14261, 15163, 16072, 16986, 17881, 18767,
};
constexpr int FLOWERS_BARS = sizeof FLOWERS_AT / sizeof *FLOWERS_AT;
constexpr int FLOWERS_TICK = 25, FLOWERS_BAR = 36 * FLOWERS_TICK, FLOWERS_MS = FLOWERS_AT[FLOWERS_BARS - 1] + 3200;
constexpr int FLOWERS_TUNE = 16 * FLOWERS_BAR;  // where the tune comes in
static_assert(ticks(FLOWERS) == 36 * (FLOWERS_BARS - 1), "the Waltz's score and its playing are not the same length");
const uint32_t FLOWERS_COLOURS[] = {0xFFB040, MINT, 0xFF5090};
void flowers(int real, int len, bool) {
  int t = follow(real, FLOWERS_AT, FLOWERS_BARS, FLOWERS_BAR);
  int in = t % FLOWERS_BAR, beat = in / (12 * FLOWERS_TICK), bloom = constrain((t - FLOWERS_TUNE) * 255 / 3000, 0, 255);
  int out = min(255, (len - real) * 255 / 1500);
  nightEnds(3);
  float e = pulse(in % (12 * FLOWERS_TICK), 120.0f);
  for (int i = 0; i < DIGITS; ++i) {  // one-two-three under it all, and once the strings sing, every light in flower
    uint32_t petal = away(i) & 1 ? 0xFF5090 : 0xFFB040;
    led(i, dimmed(petal, ((beat ? 16 : 34) * int(100 * e) / 100 + bloom * (60 + int(50 * flutter(i + 70, 500))) / 255) * out / 255));
    uint8_t stem = (i + t / (12 * FLOWERS_TICK)) & 1 ? UP_L | LOW_R : UP_R | LOW_L;  // the flowers, swaying
    if (bloom > 120) seg(i, stem, (150 + 105 * (bloom - 120) / 135) * out / 255);  // the only time the tubes are full
    else faint(i, stem, (46 + bloom / 3) * out / 255);
  }
  keys(t, FLOWERS, sizeof FLOWERS / sizeof *FLOWERS, FLOWERS_TICK, 50, 72, FLOWERS_COLOURS, 260, true,
       (bloom > 0 ? 255 : 200) * out / 255);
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
void nightEnds(int tubes) {  // morning, under so many tubes at the right-hand end
  for (int i = DIGITS - tubes; i < DIGITS; ++i) led(i, dimmed(MORNING, 46));
}
void sugar(int share) {  // the Land of Sugar: four pastels, the same on both sides of the middle, drifting
  static const uint32_t PASTEL[4] = {CANDY, MINT, LEMON, LILAC};
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(PASTEL[(away(i) + millis() / 2600) % 4], share * (75 + int(25 * flutter(i + 90, 700))) / 100));
}

// ---------------------------------------------------------------- pictures
void letIn(int t, int len, bool) {  // the doors open: light from the middle outwards, and Clara runs in
  int v = swell(t, len, 0, 400);
  for (int i = 0; i < DIGITS; ++i) {
    int open = constrain((t - 300 - away(i) * 330) * 255 / 400, 0, 255);
    led(i, fromEnd(i) ? hollyAt(i, 70 * open / 255 * v / 255) : dimmed(FLAME, 150 * open / 255 * v / 255));
  }
  int at = min(CLARA, max(0, (t - 1300) / 170));
  if (t >= 1300) { seg(at, TALL, 165 * v / 255); led(at, dimmed(ROSY, 150 * v / 255)); }
}
void godfather(int t, int len, bool) {  // a wide dark shape comes in from the left; the candles duck as it passes
  int v = swell(t, len, 300, 400), at = min(2, t / 650);
  candles(t < 1900 ? 70 : 130);
  seg(at, CLOAK, 140 * v / 255);
  led(at, dimmed(VIOLET, 150 * v / 255));
  seg(CLARA, TALL, 120 * v / 255);
  led(CLARA, dimmed(ROSY, 90 * v / 255));
}
void gift(int t, int len, bool) {  // he holds it out: a small thing in a red coat, half her height
  int v = swell(t, len, 400, 400);
  candles(140);
  seg(2, CLOAK, 105 * v / 255);
  led(2, dimmed(VIOLET, 90 * v / 255));
  seg(CLARA, TALL, 150 * v / 255);
  led(CLARA, dimmed(ROSY, 130 * v / 255));
  if (t < 900) return;
  float e = pulse(t - 900, 300.0f);
  if (e > 0.3f) seg(HE, TOY, 200 * v / 255);
  else faint(HE, TOY, 105 * v / 255);
  led(HE, dimmed(blend(REDCOAT, 0xFFE0A0, int(255 * e)), 190 * v / 255));
}
void snap(int t, int len, bool) {  // her brother, from the other side: a snatch, a white crack, and it lies broken
  int v = swell(t, len, 200, 400);
  bool broken = t >= 900;
  candles(130);
  seg(CLARA, TALL, 150 * v / 255);
  led(CLARA, dimmed(ROSY, 130 * v / 255));
  seg(t < 500 ? 6 : 5, UP_L | LOW_L, 150 * v / 255);
  faint(HE, broken ? BASE : TOY, (broken ? 80 : 105) * v / 255);
  led(HE, dimmed(REDCOAT, (broken ? 50 : 180) * v / 255));
  if (broken) fxLed[HE] = blend(fxLed[HE], 0xFFFFFF, int(255 * pulse(t - 900, 120.0f)));
}
// The lights go out from the ends inwards, two by two. The last light left is the rose under the two of them.
void lightsOut(int t, int, bool) {
  for (int i = 0; i < DIGITS; ++i) {
    int x = t - 300 - fromEnd(i) * 620;
    if (x < 0) led(i, fromEnd(i) ? hollyAt(i, 70) : dimmed(FLAME, 150));
    else if (i != CLARA && i != HE) led(i, dimmed(blend(FLAME, 0x4060FF, x * 255 / 500), x < 500 ? 60 - x * 40 / 500 : 20));
  }
  for (int i : {CLARA, HE}) fxLed[i] = dimmed(ROSY, mix(120, 60, t - 2600, 1200));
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
  led(0, dimmed(VIOLET, 120));  // somebody is in the room
}
// The tree rises: bars and uprights from the bottom of each tube to its top, from the middle outwards, in the six
// tubes round the two of them. As it passes her she is small; then the toy beside her is as tall as she is, and
// still faint.
void treeGrows(int t, int len, bool) {
  static const uint8_t UPTO[6] = {0, BASE, BASE | LOW_L | LOW_R, 0x5C, 0x7E, 0x7F};
  constexpr int T_SHE = 2300, T_HE = 3600;
  int out = swell(t, len, 0, 600);
  for (int i = 0; i < DIGITS; ++i) {
    if (i == CLARA || i == HE) continue;
    int level = constrain((t - 300 - (away(i) - 1) * 520) / 420, 0, 5);
    if (!level) continue;
    seg(i, UPTO[level], (85 + level * 23) * out / 255);
    if (level < 5) faint(i, UPTO[level + 1], 60 * out / 255);  // the next of it, coming
    led(i, level == 5 ? hollyAt(i, 150 * out / 255) : dimmed(FIR, (40 + level * 22) * out / 255));
  }
  seg(CLARA, t < T_SHE ? TALL : SMALL, 160 * out / 255);
  led(CLARA, dimmed(ROSY, 130 * out / 255));
  faint(HE, t < T_HE ? TOY : NUT, 90 * out / 255);  // tall now, and still a toy
  led(HE, dimmed(REDCOAT, 70 * out / 255));
}
void alive(int t, int len, bool) {  // the toy is not a toy: he is bright, and his coat is red
  int v = swell(t, len, 0, 300);
  float e = pulse(t - 500, 350.0f);
  moonlit(14);
  seg(CLARA, SMALL, 150 * v / 255);
  led(CLARA, dimmed(ROSY, 120 * v / 255));
  if (t < 500) { faint(HE, NUT, 90); led(HE, dimmed(REDCOAT, 70)); return; }
  seg(HE, NUT, (170 + int(40 * e)) * v / 255);
  led(HE, dimmed(blend(REDCOAT, 0xFFE0A0, int(200 * e)), 230 * v / 255));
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
    led(i, dimmed(RATEYE, 115 * v / 255));  // red: violet is the godfather's
    if (hash(millis() / 140, i + 40) % 5 == 0) led(i, dimmed(X_GOLD, 190 * v / 255));
  }
}
// The battle. Soldiers from the left, bright and upright, stepping, the Nutcracker at their front in his red; rats
// from the right, faint and low. The line between them sways and is pushed back until he stands almost alone. A
// cannon goes off behind him; the bugle is the March's fanfare again, faster, over the soldiers' end.
void battle(int t, int len, bool) {
  int v = swell(t, len, 300, 500);
  uint32_t n = millis();
  float line = 4.6f - 3.4f * t / len + 1.0f * sinf(t / 520.0f) * (len - t) / len;  // the first tube the rats hold
  int shot = t % 760, front = constrain(int(ceilf(line)) - 1, 0, DIGITS - 2);
  bool step = n / 190 & 1;
  for (int i = 0; i < DIGITS; ++i) {
    if (i == front) {
      seg(i, NUT, 200 * v / 255);
      led(i, dimmed(REDCOAT, 230 * v / 255));
    } else if (i < front) {
      seg(i, (i & 1) ^ step ? UP_L | LOW_L : UP_R | LOW_R, 170 * v / 255);
      led(i, dimmed(X_GOLD, 80 * v / 255));
    } else {
      faint(i, (n / 160 + i) & 1 ? RAT : 0x54, 66 * v / 255);
      seg(i, SEG_DP, 120 * v / 255);
      led(i, dimmed(RATEYE, 62 * v / 255));
    }
  }
  static constexpr Note BUGLE[] = {CALL, CALL};
  keys(t - 200, BUGLE, sizeof BUGLE / sizeof *BUGLE, 30, 62, 77, MARCH_COLOURS, 120, true, 200 * v / 255);
  if (t < 1700 || front < 1) return;  // the cannon waits for the bugle, and needs a man to fire it
  int gun = front - 1;
  if (shot < 70) { seg(gun, 0x7F, 200 * v / 255); fxLed[gun] = dimmed(0xFFFFFF, 255 * v / 255); }
  else if (shot < 360) {  // the ball
    int at = front + 1 + (shot - 70) / 75;
    if (at < DIGITS) { seg(at, TOP, 200 * v / 255); led(at, dimmed(0xFFD060, 150 * v / 255)); }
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
    if (x < 0) { seg(i, HEAD | SEG_DP, 160 * v / 255); led(i, dimmed(RATEYE, 115 * v / 255)); }
    else led(i, dimmed(0xFFFFFF, int(255 * pulse(x, 160.0f))));
  }
  if (t >= T_THROW && t < T_HIT) {
    int at = (t - T_THROW) / 130;
    seg(at, at ? TOP : UP_R, 200);
    led(at, dimmed(ROSY, 220));
  }
}
// Unannounced: where the Nutcracker stood, the rose of her ribbon flares under him, his red turns to gold, and the
// gold fills the room.
void prince(int t, int len, bool) {
  int v = swell(t, len, 400, 600), k = constrain((t - 1300) * 255 / 1800, 0, 255);
  float ribbon = t < 400 ? 0.0f : pulse(t - 400, 500.0f);
  seg(CLARA, SMALL, 170 * v / 255);
  led(CLARA, dimmed(ROSY, 150 * v / 255));
  seg(HE, NUT, (140 + 75 * k / 255) * v / 255);
  for (int i = 0; i < DIGITS; ++i) {
    int reach = k * 255 / (255 + abs(i - HE) * 150) * k / 255;
    led(i, dimmed(i == HE ? blend(REDCOAT, X_GOLD, k) : X_GOLD, (i == HE ? 150 + 105 * k / 255 : reach * 150 / 255) * v / 255));
  }
  fxLed[HE] = blend(fxLed[HE], dimmed(ROSY, 255), int(255 * ribbon));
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
    if (i == CLARA || i == HE) continue;
    faint(i, away(i) & 1 ? CLOAK : UP_L | UP_R | TOP, 80 * v / 255);
    if (hash(millis() / 170, i + 10) % 4 == 0) seg(i, SEG_DP, 200 * v / 255);
  }
  sugar(150 * v / 255);
  seg(CLARA, SMALL, 190 * v / 255);
  seg(HE, NUT, 190 * v / 255);
  fxLed[CLARA] = dimmed(ROSY, 170 * v / 255);
  fxLed[HE] = dimmed(X_GOLD, 190 * v / 255);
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
// Candy canes, Russian: the trepak as Philip Milman's orchestra plays it, its first eight bars: a great stamp that
// rings a whole bar and "ta ta STAMP", twice; then the running steps, the off beat the harder, up to one last stamp,
// the dancers squatting and leaping by turns; and on the ninth bar's first beat everything is red. TREPAK_AT is that
// playing, every second bar, from the first stamp (0.820 s into the recording).
constexpr uint16_t TREPAK_AT[] = {0, 1665, 3301, 4963, 6587};
constexpr int TREPAK_MS = TREPAK_AT[4] + 800;
void trepak(int real, int len, bool) {
  nightEnds(1);
  // semiquaver by semiquaver: 3 the great stamp, 2 a stamp, 1 a step
  static const uint8_t KIND[64] = {3, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 2, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 2, 0, 0, 0,
                                   1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 2, 0, 0, 0};
  constexpr int SEMI = 100;  // the score's ms to a semiquaver
  int v = swell(real, len, 100, 300), t = follow(real, TREPAK_AT, 5, 16 * SEMI);
  if (t >= 64 * SEMI) { memset(f, 0x7F, sizeof f); memset(bright, 215 * v / 255, sizeof bright); wash(0xFF1010, 220 * v / 255); return; }
  int struck = t / SEMI, turns = 0;
  while (!KIND[struck]) --struck;  // the stroke that is sounding
  for (int j = 0; j <= struck; ++j) turns += KIND[j] != 0;
  int kind = KIND[struck];
  float e = pulse(t - struck * SEMI, kind == 3 ? 330.0f : kind == 2 ? 110.0f : 60.0f);
  for (int i = 0; i < DIGITS; ++i) {
    bool up = ((i + turns) & 1) != 0;
    if (kind >= 2) {
      seg(i, up ? UP_L | UP_R | TOP : LOW_L | LOW_R | BASE, (130 + int(80 * e)) * v / 255);
      led(i, dimmed(up ? 0xFFFFFF : 0xFF1010, (80 + int(175 * e)) * v / 255));
    } else {
      faint(i, up ? TOP : BASE, 105 * v / 255);
      led(i, dimmed(0xFF1010, int(90 * e) * v / 255));
    }
  }
}
// The hours. He is a prince only until the bell tolls 7, so the clock plays the clock again: the hour and its
// strokes, then the two of them in what is left of the gold. Six tubes beside them hold it; with every hour one goes
// out, with a flicker of red, from the right, where morning then comes in. At six nothing goes out: her rose comes up
// under both of them and holds, and she begs for one dance. At seven the last of the room goes, and then his coat.
constexpr int HOUR_STROKE = 250;
constexpr int pairMs(int n) { return n >= 2 && n <= 5 ? 1200 : 2100; }
constexpr int hourMs(int n) { return 500 + n * HOUR_STROKE + 300 + pairMs(n); }
constexpr int8_t GOLD_OUT[8] = {-1, 7, 6, 5, 2, 1, -1, 0};  // the tube that goes out as the clock strikes n
bool goldAt(int i, int n) {  // is tube i still gold once n has struck
  if (i == CLARA || i == HE) return false;
  for (int k = 1; k <= n; ++k)
    if (GOLD_OUT[k] == i) return false;
  return true;
}
void roomGold(int n, int share = 95) {
  for (int i = 0; i < DIGITS; ++i)
    if (goldAt(i, n)) led(i, dimmed(X_GOLD, share));
}
void hour(int t, int len, int n) {
  int strokes = 500 + n * HOUR_STROKE + 300;
  if (n >= 4) nightEnds(n - 3);
  if (t < strokes) {
    int x = t - 500, in = x < 0 ? -10000 : x < n * HOUR_STROKE ? x % HOUR_STROKE : x - (n - 1) * HOUR_STROKE;
    clockFrame(f, n, 0, 0, hours12);
    memset(bright, (90 + int(100 * pulse(in, 150.0f))) * min(255, t * 255 / 400) / 255, sizeof bright);
    for (int i = 0; i < DIGITS; ++i) led(i, dimmed(BELL, int(180 * pulse(in - away(i) * 25, 150.0f))));
    return;
  }
  int x = t - strokes, v = swell(x, len - strokes, 250, 350), tOut = pairMs(n) > 1500 ? 700 : 450, out = GOLD_OUT[n];
  seg(CLARA, SMALL, 170 * v / 255);
  seg(HE, NUT, 200 * v / 255);
  fxLed[CLARA] = dimmed(ROSY, 150 * v / 255);
  fxLed[HE] = dimmed(X_GOLD, 230 * v / 255);
  roomGold(n, 95 * v / 255);
  if (out >= 0) {
    if (x < tOut) led(out, dimmed(X_GOLD, 95 * v / 255));
    else led(out, dimmed(REDCOAT, int(210 * pulse(x - tOut, 140.0f)) * v / 255));
  } else if (x >= tOut) {  // six
    int r = mix(0, 255, x - tOut, 400);
    fxLed[CLARA] = dimmed(ROSY, (150 + 90 * r / 255) * v / 255);
    fxLed[HE] = blend(fxLed[HE], dimmed(ROSY, 240 * v / 255), r * 170 / 255);
  }
}
// The parting: what happened to him in gold happens backwards. The gold goes out of his coat, which is red again;
// then he is small, and faint, and a toy.
void parting(int t, int len, bool) {
  int v = swell(t, len, 500, 800), k = constrain(255 - (t - 600) * 255 / 2200, 0, 255);
  nightEnds(5);
  seg(CLARA, t < 3600 ? SMALL : TALL, 160 * v / 255);
  led(CLARA, dimmed(ROSY, 130 * v / 255));
  if (t < 3600) seg(HE, NUT, (95 + 105 * k / 255) * v / 255);
  else faint(HE, TOY, 90 * v / 255);
  fxLed[HE] = dimmed(blend(REDCOAT, X_GOLD, k), (90 + 100 * k / 255) * v / 255);
}
void dawn(int t, int len, bool) {  // morning in the parlour, the plainest light there is: she, tall again, and a toy
  int v = swell(t, len, 700, 700);
  wash(MORNING, 46 * v / 255);
  for (int i = 5; i < DIGITS; ++i) { faint(i, 0x7E, 55 * v / 255); led(i, dimmed(FIR, 50 * v / 255)); }
  seg(CLARA, TALL, 105 * v / 255);
  led(CLARA, dimmed(ROSY, 100 * v / 255));
  faint(HE, TOY, 80 * v / 255);
  led(HE, dimmed(REDCOAT, 70 * v / 255));
}
// The seconds left until the bell tolls twelve again, counting down.
void untilTwelve(int t, int len, bool enter) {
  counting(t, len, enter, 86400 - (int32_t(locNow.h) * 3600 + locNow.mi * 60 + locNow.s), X_GOLD);
}

const Scene SCENES[] = {
  {[](int t, int d, bool) { tell(t, d, "The Nutcracker", 160); candles(mix(0, 170, t, 2500)); }, tellMs("The Nutcracker")},
  SAY("a Christmas ballet in lights", 140, parlour(mix(60, 150, t, d))),
  // the party
  SAY("It is the night before Christmas", 140, parlour()),
  SAY("In a great house the tree glitters", 150, parlour(), glints(30)),
  SAY("Gingerbread soldiers hang on it and a sugar plum", 150, parlour(), glints(20)),
  SAY("The children are let in at last", 150, candles(60)),
  {letIn, 3200},
  SAY("Clara and her brother parade to a bright tune", 155, parlour(), led(CLARA, dimmed(ROSY, 150))),
  {march, MARCH_MS},
  SAY("At the door stands a tall figure in a long cape", 130, candles(90), led(0, dimmed(VIOLET, mix(0, 130, t, d)))),
  {godfather, 2600},
  SAY("It is her godfather the old toy builder", 140, candles(110), led(0, dimmed(VIOLET, 120))),
  SAY("He has one eye and a head full of springs", 140, candles(110), led(0, dimmed(VIOLET, 120))),
  SAY("He can build things that dance", 145, candles(120), led(0, dimmed(VIOLET, 120)), glints(15)),
  SAY("He has brought a gift for Clara", 150, candles(130), led(CLARA, dimmed(ROSY, 130))),
  SAY("a little painted soldier", 150, candles(130), led(HE, dimmed(REDCOAT, 150))),
  SAY("that can split nuts in his teeth", 150, candles(130), led(HE, dimmed(REDCOAT, 150))),
  SAY("a Nutcracker", 175, candles(140), led(HE, dimmed(REDCOAT, 200))),
  {gift, 3200},
  SAY("Clara adores it at first sight", 155, candles(130), led(CLARA, dimmed(ROSY, 150)), led(HE, dimmed(REDCOAT, 150))),
  SAY("Her brother snatches it", 150, candles(120), led(HE, dimmed(REDCOAT, 150))),
  {snap, 2600},
  SAY("Its chin has snapped off", 140, candles(100), led(HE, dimmed(REDCOAT, 50))),
  SAY("Clara binds it up in her ribbon", 145, candles(110), led(CLARA, dimmed(ROSY, 130)), led(HE, dimmed(ROSY, 130))),
  SAY("and lays it under the tree", 140, candles(100), led(CLARA, dimmed(ROSY, 120)), led(HE, dimmed(ROSY, 120))),
  SAY("The guests go and the lights go out", 125, lightsOut(t * 3800 / d, 0, false)),
  // twelve
  SAY("but Clara can not sleep", 115, moonlit(), led(CLARA, dimmed(ROSY, 90)), led(HE, dimmed(ROSY, 50))),
  SAY("She tiptoes to the tree", 115, moonlit(), led(CLARA, dimmed(ROSY, 90)), led(HE, dimmed(ROSY, 50))),
  SAY("The old bell tolls 12", 125, moonlit(26)),
  {midnight, MIDNIGHT_MS},
  {dark, 1500},
  SAY("The toys in the cupboard stir", 120, moonlit(), glints(15)),
  SAY("The tree begins to rise", 135, moonlit(), wash(FIR, mix(0, 50, t, d))),
  SAY("higher and higher", 150, wash(FIR, 60)),
  {treeGrows, 6000},
  SAY("or is it Clara getting little", 130, moonlit(), led(CLARA, dimmed(ROSY, 110))),
  SAY("She is no taller than the Nutcracker", 130, moonlit(), led(CLARA, dimmed(ROSY, 110)), led(HE, dimmed(REDCOAT, 70))),
  SAY("In the night a rustling", 105, moonlit(14)),
  SAY("and red eyes", 110, peril()),
  {eyes, 4200},
  SAY("Rats led by a lord of 7 heads", 120, peril()),
  {lord, 3400},
  // the battle
  SAY("The Nutcracker springs to life", 150, peril(), led(HE, dimmed(REDCOAT, 70))),
  {alive, 2200},
  SAY("He calls up the tin soldiers", 165, moonlit(), holly(mix(0, 90, t, d))),
  SAY("The cannons roar", 185, moonlit(), wash(0xFFFFFF, int(255 * pulse(t % 900, 100.0f)))),
  {battle, 7000},
  SAY("The gingerbread soldiers are eaten", 135, peril()),
  SAY("Clara pulls off her shoe", 150, peril(), led(0, dimmed(ROSY, 170)), led(2, dimmed(REDCOAT, 110))),
  SAY("and hurls it at the rat", 165, moonlit(), led(0, dimmed(ROSY, 170))),
  {shoe, 3600},
  SAY("The rats flee", 150, moonlit(30), led(CLARA, dimmed(ROSY, 130)), led(HE, dimmed(REDCOAT, 130))),
  {prince, 5200},
  SAY("and the Nutcracker is a Nutcracker no longer", 170, soft(X_GOLD, 110)),
  SAY("Before her stands a prince", 185, soft(X_GOLD, 120), led(CLARA, dimmed(ROSY, 150))),
  SAY("Only until the bell tolls 7 he says", 160, roomGold(0), led(HE, dimmed(X_GOLD, 230)), led(CLARA, dimmed(ROSY, 110))),
  SAY("Then let it be a long night says Clara", 170, roomGold(0), led(HE, dimmed(X_GOLD, 150)), led(CLARA, dimmed(ROSY, 220))),
  // the journey
  SAY("He leads her out into the night", 160, moonlit(40)),
  SAY("through a forest of firs glittering in frost", 160, wash(FROST, 50), glints(25)),
  SAY("The flurries dance around the pair", 165, wash(FROST, 60)),
  {flurries, 8640},
  SAY("and on to the Land of Sugar", 175, sugar(mix(0, 130, t, d))),
  SAY("Its castle is spun candy", 180, sugar(140)),
  {castle, 3800},
  SAY("The Sugar Plum Fairy greets the children", 185, sugar(110), fxLed[6] = fxLed[7] = dimmed(SILVER, 220),
      fxLed[CLARA] = dimmed(ROSY, 150), fxLed[HE] = dimmed(X_GOLD, 170)),
  SAY("For Clara's courage a feast of dances", 190, sugar(140)),
  {[](int t, int d, bool) { hour(t, d, 1); }, hourMs(1)},
  {[](int t, int d, bool) { card(t, d, "COCOA", 195); soft(0xFF2010, 110); }, 1400},
  {chocolate, 5400},
  {[](int t, int d, bool) { hour(t, d, 2); }, hourMs(2)},
  {[](int t, int d, bool) { card(t, d, "COFFEE", 150); soft(DEEP, 120); }, 1400},
  {coffee, 7000},
  {[](int t, int d, bool) { hour(t, d, 3); }, hourMs(3)},
  {[](int t, int d, bool) { card(t, d, "tEA", 190); soft(JADE, 90); }, 1300},
  {tea, 4960},
  {[](int t, int d, bool) { hour(t, d, 4); }, hourMs(4)},
  {[](int t, int d, bool) { card(t, d, "CAndY", 200); holly(140); nightEnds(1); }, 1300},
  {trepak, TREPAK_MS},
  {[](int t, int d, bool) { hour(t, d, 5); }, hourMs(5)},
  SAY("Then the Fairy herself", 170, wash(SILVER, mix(20, 70, t, d)), nightEnds(2)),
  SAY("light as sugar on bells of glass", 170, wash(SILVER, 60), glints(25), nightEnds(2)),
  {sugarPlum, PLUM_MS},
  {[](int t, int d, bool) { hour(t, d, 6); }, hourMs(6)},
  SAY("Clara begs for one last dance", 175, nightEnds(3), roomGold(6), fxLed[CLARA] = dimmed(ROSY, 240),
      fxLed[HE] = blend(dimmed(X_GOLD, 230), dimmed(ROSY, 240), 170)),
  SAY("all the roses of the garden", 190, soft(0xFF5090, 110), nightEnds(3)),
  {flowers, FLOWERS_MS},
  // morning
  {[](int t, int d, bool) { hour(t, d, 7); }, hourMs(7)},
  SAY("The gold goes out of his coat", 115, nightEnds(5), fxLed[HE] = dimmed(X_GOLD, 190), fxLed[CLARA] = dimmed(ROSY, 110)),
  {parting, 5200},
  SAY("At sunrise Clara lies under the tree", 105, wash(MORNING, 42), led(CLARA, dimmed(ROSY, 90))),
  SAY("in her lap a little painted soldier", 105, wash(MORNING, 42), led(CLARA, dimmed(ROSY, 90)), led(HE, dimmed(REDCOAT, 80))),
  {dawn, 4400},
  SAY("Had it been real", 110, wash(MORNING, 42)),
  SAY("One of her shoes is gone", 175, wash(MORNING, 42), soft(X_GOLD, mix(0, 130, t - 3000, 2000)), glints(t > 4000 ? 30 : 0)),
  SAY("Seconds until the old bell tolls 12", 160, soft(X_GOLD, 110)),
  {untilTwelve, 12000},
};
#undef SAY
constexpr int N = sizeof SCENES / sizeof *SCENES;
}  // namespace nut
