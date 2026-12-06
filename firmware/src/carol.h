// A Christmas Carol: Dickens's story told on eight tubes, the way a magic lantern would tell it. A narrator's
// sentences pass through the tubes and tell the story; between them stand pictures made of segments and light, and
// the few words that are spoken aloud ("bAH", "GOd bLESS US") stand still as title cards. All five staves, in some
// hundred and ten sentences: seventeen minutes. It ends on the seconds left until Christmas.
// (The match that starts it is borrowed from Andersen's little match girl.)
// Included inside namespace acts: it draws with the scenes' f[], bright[], seg() and led().
//
// What carries the story:
//   - Light is warmth. Scrooge's world is dim, sparse and blue-white; Christmas is gold, red and green. The tubes are
//     held back all evening and reach full brightness for the first time on Christmas morning.
//   - The two candles at the ends of the mantelpiece (the two outer lights), lit with a match in the prologue. They
//     burn low and pale in Scrooge's rooms, blue while the ghost is there, are out in the future, and at the end all
//     eight lights are candles.
//   - The clock plays the clock: it shows the last seconds before one, and strikes. One stroke of the bell brings the
//     first spirit, two the second, three (each fainter) the last.
//   - Time has a place: "PASt" stands at the left, "FUtUrE" at the right. The last spirit is not drawn at all: it is
//     the dark, coming from the right.
//   - People are upright strokes. The Cratchits are eight, one a tube: four children, three grown, and Tiny Tim, who
//     is a decimal point with a gold light under it. In the future his place is empty.
//   - Words come back changed: "bAH" in the cold, "HA HA HA" in the morning; "tOO LAtE" at the grave, "nOt tOO LAtE"
//     at daybreak; "SCrOOGE" as a cold title, as a name cut in a stone, and in gold.
//   - The living are upright; the dead man in the fourth stave is one level line.
// The words are chosen from letters that read well on seven segments (TUNING.md): no V, W, X or Z anywhere (so Fred
// is "his sister's son", Want is Need and nobody is called Fezziwig), K only in Dickens's name, and M only in
// Christmas, "merry", "HUMbUG" and two names. Sentences are drawn in capitals, which glyph() turns into the best
// shape of each.

namespace carol {
constexpr uint32_t FLAME = 0xFF8A18, PALE = 0xFFC878, FROST = 0x90B8FF, GHOST = 0x50FFC0, CORPSE = 0x50A0FF,
                   SPIRIT = 0xFFD8A0, ROSE = 0xFF4868, RUDDY = 0xFF9030, GRAVE = 0x5070FF, SHROUD = 0x5030C0,
                   BLOOD = 0xFF0000, BELL = 0xFFE0A0;
constexpr uint8_t COINS[4] = {0, 0x08, 0x48, 0x49};            // a pile of one, two, three coins: bars from the bottom
constexpr uint8_t UP_R = 0x02, UP_L = 0x20, LOW_R = 0x04, LOW_L = 0x10;  // the four upright segments
constexpr uint8_t FESTOON = 0x62;                              // a swag hanging from the top of a tube
// the Cratchits by the fire: children at the ends, the grown ones inside, Bob next to Tiny Tim's point
constexpr uint8_t FAMILY[DIGITS] = {LOW_R, LOW_R, UP_R | LOW_R, SEG_DP, UP_L | LOW_L, UP_L | LOW_L, LOW_L, LOW_L};
constexpr uint8_t BOWED[DIGITS] = {LOW_R, LOW_R, LOW_R, 0, LOW_L, LOW_L, LOW_L, LOW_L};  // heads down, his place empty
constexpr int TIM = 3;

int away(int i) { return i < DIGITS / 2 ? DIGITS / 2 - 1 - i : i - DIGITS / 2; }  // tubes from the middle: 0 .. 3
int fromEnd(int i) { return min(i, DIGITS - 1 - i); }                             // tubes from the nearer end: 0 .. 3
// 0..255 over a beat len ms long: up over in ms, down over out ms. Squared, so a fade looks even to the eye.
int swell(int t, int len, int in, int out) {
  int e = 255;
  if (in > 0) e = min(e, t * 255 / in);
  if (out > 0) e = min(e, (len - t) * 255 / out);
  e = constrain(e, 0, 255);
  return e * e / 255;
}
int mix(int a, int b, int t, int len) { return a + (b - a) * constrain(t, 0, len) / max(len, 1); }
uint32_t blend(uint32_t a, uint32_t b, int k) {  // from a (k = 0) to b (k = 255)
  k = constrain(k, 0, 255);
  auto ch = [&](int sh) { int x = a >> sh & 0xFF, y = b >> sh & 0xFF; return x + (y - x) * k / 255; };
  return rgb(ch(16), ch(8), ch(0));
}
// a flame's unsteadiness, 0..1: a new random level every period ms, eased from one to the next
float flutter(int i, int period = 120) {
  uint32_t n = millis(), k = n / period;
  float a = hash(k, i) % 1000 / 1000.0f, b = hash(k + 1, i) % 1000 / 1000.0f;
  return a + (b - a) * (n % period) / float(period);
}
bool alight(int i, int chance) { return int(hash(millis() / 30, i + 300) % 100) < chance; }  // a flame's upper half
void put(const char *s, int at, int b) {
  for (int k = 0; s[k]; ++k)
    if (at + k >= 0 && at + k < DIGITS && s[k] != ' ') seg(at + k, glyph(s[k]), b);
}
int centred(const char *s) { return max(0, (DIGITS - int(strlen(s))) / 2); }
void wash(uint32_t c, int share) { for (int i = 0; i < DIGITS; ++i) led(i, dimmed(c, share)); }
void soft(uint32_t c, int share) {  // the same, alive: each light drifts a little
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(c, share * (80 + int(20 * flutter(i + 200, 500))) / 100));
}
// a title card: the words swell in, stand, and fade. at < 0 centres them.
void card(int t, int len, const char *s, int peak, int at = -1, int in = 280, int out = 320) {
  put(s, at < 0 ? centred(s) : at, peak * swell(t, len, in, out) / 255);
}

// The narrator: a sentence stands for a second, passes through the tubes a tube every quarter second, and its end
// stands (as marqueeFrame() does it). tellMs() is how long that takes.
constexpr int TELL_STEP = 250;
constexpr int tellMs(const char *s) {
  int n = 0;
  while (s[n]) ++n;
  return MARQUEE_HOLD_MS + (n > DIGITS ? n - DIGITS : 0) * TELL_STEP + MARQUEE_END_MS;
}
void tell(int t, int len, const char *s, int peak) {
  int n = strlen(s), shift = constrain((t - MARQUEE_HOLD_MS) / TELL_STEP, 0, max(0, n - DIGITS));
  int at = n < DIGITS ? (DIGITS - n) / 2 : 0, b = peak * swell(t, len, 300, 300) / 255;
  for (int k = 0; k < DIGITS && shift + k < n; ++k)
    if (s[shift + k] != ' ') seg(at + k, glyph(toupper(s[shift + k])), b);
}

// A light held in the middle of the display (the first spirit's flame; in match.h, a match). What stands on the
// tubes is seen by it: bright near it, dim away from it, unsteady with it. burn() says how the light is doing.
float reach = 4;  // how far it carries, in tubes from the middle (4 = to the ends)
int life = 0;     // how strongly it burns, 0..255
float flick = 1;  // its unsteadiness at this instant
void burn(float r, int l) { reach = r; life = l; flick = 0.74f + 0.26f * flutter(77, 95); }
float shine(int i) {  // how much of it reaches tube i, 0..1
  float w = 1.0f - away(i) / (reach + 0.6f);
  return w <= 0 ? 0.0f : (0.15f + 0.85f * w) * flick * life / 255;
}
// Dims what has been drawn to what the light shows of it. pool: the light itself under every tube it reaches (for
// the narrator); otherwise only under the two middle tubes, where it is.
void byLight(uint32_t tint = FLAME, bool pool = true) {
  for (int i = 0; i < DIGITS; ++i) {
    bright[i] = int(bright[i] * shine(i));
    if (pool || away(i) == 0) led(i, dimmed(tint, int(255 * shine(i))));
  }
}

// The two candles at the ends of the mantelpiece. The level and the colour move gently from one beat to the next;
// after a beat without them they come up from dark. sticks: the candles themselves in the end tubes, a stick with a
// flame above it that flutters.
float candleNow = 0, candleRgb[3] = {};
uint32_t candleSeen = 0;
void candles(int level, uint32_t colour = FLAME, bool sticks = false) {
  uint32_t n = millis(), dt = n - candleSeen;
  candleSeen = n;
  bool fresh = dt > 200;  // not drawn for a while: from dark, and in the new colour at once
  if (fresh) { candleNow = 0; dt = 0; }
  float k = min(1.0f, dt / 400.0f);
  candleNow += (level - candleNow) * k;
  for (int c = 0; c < 3; ++c) candleRgb[c] += ((colour >> (16 - 8 * c) & 0xFF) - candleRgb[c]) * (fresh ? 1.0f : k);
  uint32_t col = rgb(int(candleRgb[0]), int(candleRgb[1]), int(candleRgb[2]));
  for (int j = 0; j < 2; ++j) {
    int i = j ? DIGITS - 1 : 0;
    float fl = 0.6f + 0.4f * flutter(i);
    led(i, dimmed(col, int(candleNow * fl)));
    if (sticks && candleNow > 12)
      seg(i, (j ? LOW_R : LOW_L) | (alight(i, 75) ? (j ? UP_R : UP_L) : 0), int(min(candleNow, 200.0f) * (0.5f + 0.35f * fl)));
  }
}

// ---- prologue
// Dark. A match is struck in the middle; its flame parts in two and is carried to both ends, where the candles catch.
void match(int t, int, bool) {
  constexpr int T_STRIKE = 1200, T_PART = 2100, T_CATCH = 3000;
  if (t < T_STRIKE) return;
  if (t < T_STRIKE + 110) {  // the scrape and the flare
    for (int i = 3; i <= 4; ++i) { seg(i, (tw[i] & 0x7F) | 0x08, 210); led(i, 0xFFFFFF); }
    return;
  }
  if (t < T_CATCH + 250) {
    float x = t < T_PART ? 0.0f : (t - T_PART) * 3.0f / (T_CATCH - T_PART);
    for (int i = 0; i < DIGITS; ++i) {
      float w = 1.0f - fabsf(x - away(i));
      if (w <= 0) continue;
      float fl = 0.65f + 0.35f * flutter(i + 8, 90);
      led(i, dimmed(FLAME, int(235 * w * fl)));
      if (w > 0.5f && alight(i, 82)) seg(i, i < 4 ? UP_R : UP_L, int(175 * fl));
    }
  }
  if (t >= T_CATCH) {
    candles(200, FLAME, true);
    int e = int(255 * pulse(t - T_CATCH, 140.0f));  // they catch with a flare
    led(0, dimmed(BELL, e));
    led(DIGITS - 1, dimmed(BELL, e));
  }
}
// the title passes between the candles
void title(int t, int len, bool) {
  marqueeFrame(f, "A Christmas Carol", t, 250);
  memset(bright, 175 * swell(t, len, 350, 300) / 255, sizeof bright);
  candles(200);
}

// ---- stave one: Scrooge
void frost(int share) {  // the cold of his rooms: a little blue-white under the six middle tubes
  for (int i = 1; i < DIGITS - 1; ++i) led(i, dimmed(FROST, share * (70 + int(30 * flutter(i + 40, 900))) / 100));
}
void shiver(int depth) {  // the tubes tremble, by up to depth percent
  for (int i = 0; i < DIGITS; ++i) bright[i] = bright[i] * (100 - int(depth * flutter(i + 60, 160))) / 100;
}
void glints(int chance) {  // gold catching the light, now and then, anywhere
  for (int i = 0; i < DIGITS; ++i)
    if (int(hash(millis() / 130, i + 50) % 100) < chance) led(i, dimmed(X_GOLD, 230));
}
// His gold: coins dropping onto eight piles, two at a time from the ends inwards, three coins high, faster and
// faster. Then a point of light goes along the row: he counts them.
void coins(int t, int, bool) {
  constexpr int T_FULL = 2728, T_COUNT = 3050;
  frost(26);
  candles(60, PALE);
  for (int k = 0; k < 12; ++k) {
    int x = t - (380 * k - 12 * k * k);
    if (x < 0) break;
    float e = pulse(x, 150.0f);
    for (int i : {k % 4, DIGITS - 1 - k % 4}) {
      f[i] = COINS[k / 4 + 1];
      bright[i] = max<int>(bright[i], 105 + int(110 * e));
      led(i, dimmed(X_GOLD, int(255 * e)));
    }
  }
  if (t >= T_FULL)
    for (int i = 0; i < DIGITS; ++i) led(i, dimmed(X_GOLD, 30 + int(50 * flutter(i + 70, 300))));
  int j = (t - T_COUNT) / 95;
  if (t >= T_COUNT && j < DIGITS) { f[j] |= SEG_DP; bright[j] = 220; led(j, dimmed(X_GOLD, 210)); }
}
// Christmas comes to his door: the candles leap up, red, green and gold light comes in from both ends and snow
// sparkles in the decimal points, over the piles of coins.
void carollers(int t, int len, bool) {
  candles(mix(60, 230, t, 1500));
  for (int i = 0; i < DIGITS; ++i) {
    f[i] = COINS[3];
    bright[i] = mix(105, 70, t, len);
    if (i == 0 || i == DIGITS - 1) continue;
    int x = t - fromEnd(i) * 600 + 300;  // tubes 2 and 7 at 0.3 s, 3 and 6 at 0.9 s, the middle two at 1.5 s
    if (x < 0) { led(i, dimmed(FROST, 26)); continue; }
    int share = min(170, x * 170 / 500);
    bool gold = hash(millis() / 240, i) % 5 == 0;
    led(i, gold ? dimmed(0xFFD080, share * 3 / 2) : dimmed(fromEnd(i) & 1 ? X_RED : X_GREEN, share));
    if (hash(millis() / 300, i + 40) % 3 == 0) f[i] |= SEG_DP;
  }
}
// "Bah!" Everything goes out at once; the word stands alone in the dark, hard and cold.
void bah(int t, int len, bool) {
  constexpr int BLACK = 170, HARD = 700;
  int x = t - BLACK;
  if (x < 0) return;
  put("bAH", centred("bAH"), x < HARD ? 200 - 80 * x / HARD : 120 * swell(x, len - BLACK, 0, 500) / 255);
  for (int i = 2; i <= 5; ++i) led(i, dimmed(FROST, int(220 * pulse(x, 180.0f))));
}

// ---- Marley
// A chain is dragged in from the left, link by link, in heavy pulls; the candles burn blue.
void chain(int t, int len, bool) {
  static const int PULL[9] = {200, 430, 660, 1250, 1430, 1610, 2200, 2380, 3050};
  int links = 0, last = -100000;
  for (int at : PULL)
    if (t >= at) { ++links; last = at; }
  float clank = pulse(t - last, 110.0f);
  int fade = swell(t, len, 0, 700);
  candles(85, CORPSE);
  for (int i = 0; i < min<int>(links, DIGITS); ++i) {
    float fl = flutter(i + 30, 140);
    seg(i, (links - i) & 1 ? 0x63 : 0x5C, (80 + int(40 * fl) + int(120 * clank)) * fade / 255);  // a ring high, a ring low
    led(i, dimmed(GHOST, (45 + int(60 * fl) + int(150 * clank)) * fade / 255));
  }
}
// a ghost's words: half there, a wave of brightness passing through them, in his green light under blue candles
void haunt(int t, int len) {
  int v = swell(t, len, 450, 450);
  for (int i = 0; i < DIGITS; ++i) {
    float w = 0.5f + 0.5f * sinf(2 * PI * (t / 1100.0f - i / 6.0f));
    bright[i] = bright[i] * (55 + int(45 * w)) / 100;
    led(i, dimmed(GHOST, (35 + int(55 * w)) * v / 255));
  }
  candles(85, CORPSE);
}

// ---- stave two: the past
// The bell: strokes of light and of the middle bars spreading from the middle like the sound, count of them, each
// keep percent of the one before.
void toll(int t, int count, int period, uint32_t colour, int ledPeak, int tubePeak, int keep = 100) {
  int gain = 100;
  for (int k = 0; k < count; ++k, gain = gain * keep / 100) {
    int x = t - k * period;
    if (x < 0) break;
    for (int i = 0; i < DIGITS; ++i) {
      float e = pulse(x - away(i) * 70, 380.0f) * gain / 100;
      if (e < 0.02f) continue;
      seg(i, SEG_G, int(tubePeak * e));
      led(i, dimmed(colour, int(ledPeak * e)));
    }
  }
}
// The clock on Scrooge's wall, which is this clock: the last three seconds before one, then the hour and one deep
// stroke, the light spreading from the middle and dying away.
void strikeOne(int t, int len, bool) {
  constexpr int T_ONE = 2700;
  candles(45);
  if (t < T_ONE) {
    clockFrame(f, 0, 59, 57 + t / 900, hours12);
    memset(bright, (55 + int(60 * pulse(t % 900, 140.0f))) * swell(t, T_ONE, 500, 0) / 255, sizeof bright);
    return;
  }
  int x = t - T_ONE, out = swell(x, len - T_ONE - 500, 0, 900);
  clockFrame(f, 1, 0, 0, hours12);
  for (int i = 0; i < DIGITS; ++i) {
    float e = pulse(x - away(i) * 45, 480.0f);
    bright[i] = (60 + int(140 * e)) * out / 255;
    led(i, dimmed(BELL, int(255 * e)));
  }
}
// The first spirit is a clear light: it grows from the middle, its flame standing over the two middle tubes.
void spiritLight(int t, int, bool) {
  candles(45);
  for (int i = 0; i < DIGITS; ++i) {
    int x = t - away(i) * 200;
    if (x > 0) led(i, dimmed(SPIRIT, min(130, x * 130 / 600) * (75 + int(25 * flutter(i, 400))) / 100));
  }
  for (int i = 3; i <= 4; ++i)
    if (alight(i, 85)) seg(i, i == 3 ? UP_R : UP_L, 60 + min(110, t / 8));
}
// The boy left alone at school: one small stroke in an empty row.
void alone(int t, int len, bool) {
  int v = swell(t, len, 400, 500);
  seg(3, LOW_R, 125 * v / 255);
  led(3, dimmed(SPIRIT, 100 * v / 255));
}
// A dance: two lines of dancers hopping, each a stroke that is up when its neighbour is down; on the last beat
// everyone stands tall. merry: Christmas morning, brighter and in red and green.
void dance(int t, int len, bool merry) {
  constexpr int BEAT = 430;
  int b = t / BEAT, last = len / BEAT - 1;
  float e = pulse(t % BEAT, 170.0f);
  int lift = merry ? 60 : 0, v = b >= last ? swell(t - last * BEAT, len - last * BEAT, 0, 300) : 255;
  for (int i = 0; i < DIGITS; ++i) {
    bool up = (away(i) + b) & 1, left = i < DIGITS / 2;
    uint8_t sg = b >= last ? (left ? UP_R | LOW_R : UP_L | LOW_L) : up ? (left ? UP_R : UP_L) : (left ? LOW_R : LOW_L);
    seg(i, sg, (110 + lift + int(85 * e)) * v / 255);
    uint32_t c = merry ? (up ? X_RED : X_GREEN) : (up ? X_GOLD : 0xFF3010);
    led(i, b >= last ? dimmed(X_GOLD, (120 + int(135 * e)) * v / 255) : dimmed(c, up ? 110 + int(145 * e) : 85));
  }
}
// Belle: her name in rose light that beats like a heart
void belle(int t, int len, bool) {
  int x = t % 1000;
  float e = max(pulse(x, 140.0f), 0.6f * pulse(x - 200, 140.0f));
  card(t, len, "bELLE", 150 + int(45 * e), -1, 500, 400);
  wash(ROSE, (75 + int(75 * e)) * swell(t, len, 500, 400) / 255);
}
// What he chose: the word between his piles of coins, one hard gleam, then cold.
void gold(int t, int len, bool) {
  float e = pulse(t, 280.0f);
  int v = swell(t, len, 0, 400);
  put("GOLd", 2, (100 + int(100 * e)) * v / 255);
  for (int i = 0; i < DIGITS; ++i) {
    if (i < 2 || i > 5) {
      seg(i, COINS[3], (80 + int(90 * e)) * v / 255);
      led(i, dimmed(X_GOLD, (55 + int(200 * e)) * v / 255));
    } else {
      led(i, dimmed(blend(FROST, X_GOLD, int(255 * e)), (40 + int(215 * e)) * v / 255));
    }
  }
}
// She goes: her name stands dim and goes out from both ends, until one letter is left, and then none.
void belleGoes(int t, int len, bool) {
  static const char NAME[] = "bELLE";
  for (int k = 0; k < 5; ++k) {
    int gone = 2100 - 600 * abs(k - 2);  // the ends at 0.9 s, the next two at 1.5 s, the middle letter at 2.1 s
    int v = min(swell(t, len, 350, 0), swell(t, gone + 450, 0, 450));
    seg(1 + k, glyph(NAME[k]), 110 * v / 255);
    led(1 + k, dimmed(ROSE, 75 * v / 255));
  }
}
// The spirit's light is pressed out: it shrinks to the middle and is gone.
void snuff(int t, int len, bool) {
  for (int i = 0; i < DIGITS; ++i) {
    int v = min(swell(t, len, 200, 0), swell(t, (3 - away(i)) * 250 + 370, 0, 220));
    led(i, dimmed(SPIRIT, 95 * v / 255));
    if (away(i) == 0 && v > 60 && alight(i, 70)) seg(i, i == 3 ? UP_R : UP_L, 120 * v / 255);
  }
}

// ---- stave three: the present
uint32_t hollyAt(int i, int share) {  // holly: red and green, the same on both sides of the middle, gold now and then
  if (hash(millis() / 280, i + 90) % 7 == 0) return dimmed(0xFFD080, min(255, share * 3 / 2));
  return dimmed(away(i) & 1 ? X_RED : X_GREEN, share);
}
void holly(int share) { for (int i = 0; i < DIGITS; ++i) led(i, hollyAt(i, share)); }
// The second spirit's room: the holly lights up from the middle outwards, festoons hang along the top.
void blaze(int t, int, bool) {
  candles(45);
  for (int i = 0; i < DIGITS; ++i) {
    int v = constrain((t - away(i) * 200) * 255 / 350, 0, 255);
    seg(i, FESTOON, 150 * v / 255);
    led(i, hollyAt(i, 165 * v / 255));
  }
}
// The fire in the grate: a bed of embers along the bottom, and up each side of every tube a tongue of flame that
// rises, stands, tears off at the top and is gone, each in its own time; highest in the middle. flames = false: only
// its light. share: how much of it each tube gets (0..1), for a fire seen by another light.
void hearth(int level, bool flames = true, float (*share)(int) = nullptr) {
  static const uint8_t TALL[DIGITS] = {1, 2, 3, 4, 4, 3, 2, 1};
  for (int i = 0; i < DIGITS; ++i) {
    float fl = flutter(i + 100, 110);
    int lv = share ? int(level * share(i)) : level;
    led(i, dimmed(blend(0xFF3000, 0xFFA020, int(255 * fl)), (70 + int(130 * fl)) * (40 + 15 * TALL[i]) / 100 * lv / 255));
    if (!flames) continue;
    uint8_t sg = 0x08;
    for (int side = 0; side < 2; ++side) {
      uint32_t k = millis() / (side ? 85 : 70) + hash(i, side) % 16, age = k % 6;
      int top = TALL[i] - int(hash(k / 6, i * 2 + side) % 3);  // how high this tongue gets: up to 4
      uint8_t low = side ? LOW_L : LOW_R, up = side ? UP_L : UP_R;
      if (age <= 2 && top >= 1) sg |= low;
      if (age >= 1 && age <= 3 && top >= 2) sg |= up;
      if (age == 4 && top >= 3) sg |= 0x01;  // the spark it leaves
    }
    seg(i, sg, (100 + int(105 * fl)) * lv / 255);
  }
}
// The Cratchits by the fire. They come in from both sides, the children first, Bob last; then Tiny Tim beside him:
// the smallest light on the display, and the one gold light under it.
void family(int t, int, bool) {
  constexpr int T_TIM = 1100;
  hearth(120, false);
  for (int i = 0; i < DIGITS; ++i) {
    if (i == TIM) continue;
    int v = swell(t - (fromEnd(i) < 3 ? fromEnd(i) * 200 : 700), 100000, 300, 0);
    seg(i, FAMILY[i], (125 + int(35 * flutter(i + 100, 110))) * v / 255);
  }
  if (t < T_TIM) return;
  float e = 0.5f - 0.5f * cosf(2 * PI * (t - T_TIM) / 1300.0f);
  int v = swell(t - T_TIM, 100000, 400, 0);
  seg(TIM, SEG_DP, (150 + int(50 * e)) * v / 255);
  led(TIM, dimmed(X_GOLD, (190 + int(65 * e)) * v / 255));
}
// The fire sinks. They go, from the ends inwards, Bob last; Tiny Tim's light is left alone in the dark, sinks, and
// goes out.
void familyFades(int t, int, bool) {
  constexpr int T_ALONE = 2100, T_OUT = 3050;
  hearth(mix(110, 0, t, 2200), false);
  for (int i = 0; i < DIGITS; ++i) {
    if (i == TIM) continue;
    int gone = fromEnd(i) < 3 ? 500 + fromEnd(i) * 400 : 1700;
    seg(i, FAMILY[i], 125 * swell(t, gone + 400, 0, 400) / 255);
  }
  if (t >= T_OUT) return;
  float fl = flutter(TIM, 150);
  seg(TIM, SEG_DP, mix(200, 48, t - T_ALONE, T_OUT - T_ALONE) - int(22 * fl));
  led(TIM, dimmed(X_GOLD, mix(210, 30, t - 1500, T_OUT - 1500) * (70 + int(30 * fl)) / 100));
}

// ---- stave four: the future
// The last spirit is not drawn: it is the dark. A thin fog lies along the tubes; from the right, where the future
// is, the darkness comes over it with one red point going before it (its hand), and leaves nothing.
void phantom(int t, int, bool) {
  constexpr int T_FOG = 900, T_COME = 2000, STEP = 380;
  if (t < T_FOG) return;
  int in = swell(t - T_FOG, 100000, 900, 0);
  float edge = t < T_COME ? 99.0f : DIGITS - (t - T_COME) / float(STEP);  // the tubes from here to the right are dark
  for (int i = 0; i < DIGITS && i < edge; ++i) {
    bool hand = i >= edge - 1.0f;
    float fl = flutter(i + 120, 260);
    seg(i, SEG_G, hand ? 95 : (28 + int(16 * fl)) * in / 255);
    led(i, hand ? dimmed(BLOOD, 85) : dimmed(SHROUD, (38 + int(20 * fl)) * in / 255));
  }
}
// The same hearth, cold. The place beside Bob is empty: nothing in the tube, no light under it. Once, something
// like the small light flickers there, and is not there; then they bow their heads, from the empty place outwards.
void emptyPlace(int t, int len, bool) {
  int v = swell(t, len, 600, 700);
  for (int i = 0; i < DIGITS; ++i) {
    if (i == TIM) continue;
    seg(i, t >= 2600 + abs(i - TIM) * 130 ? BOWED[i] : FAMILY[i], 72 * v / 255);
    led(i, dimmed(GRAVE, 34 * v / 255));
  }
  if (t >= 1400 && t < 2000 && hash(millis() / 70, 5) % 3) { seg(TIM, SEG_DP, 30); led(TIM, dimmed(X_GOLD, 40)); }
}
// The name on the stone, cut letter by letter, while a heart beats faster and faster in red; then he has read it,
// and shakes.
void stone(int t, int len, bool) {
  static const char NAME[] = "SCrOOGE";
  constexpr int T_FIRST = 500, EVERY = 380, T_READ = T_FIRST + 6 * EVERY + 300;
  for (int k = 0; k < 7; ++k) {
    int x = t - T_FIRST - k * EVERY;
    if (x < 0) break;
    seg(k, glyph(NAME[k]), t > T_READ ? 70 + int(70 * flutter(k + 140, 60)) : 85 + int(130 * pulse(x, 220.0f)));
  }
  float sec = t / 1000.0f, d = len / 1000.0f;
  float turns = 0.8f * sec + 0.75f * sec * sec / d, rate = 0.8f + 1.5f * sec / d;  // 0.8 beats a second, then 2.3
  int x = int((turns - floorf(turns)) * 1000 / rate);
  wash(BLOOD, int((40 + 90 * sec / d) * max(pulse(x, 110.0f), 0.6f * pulse(x - 180, 110.0f))));
}
// "Too late": the words stand, then gutter like a lamp running dry, and go out.
void tooLate(int t, int len, bool) {
  constexpr int STEADY = 900, OFF = 300;
  if (t > len - OFF) return;
  if (t > STEADY && int(hash(millis() / 75, 3) % 100) >= mix(92, 10, t - STEADY, len - OFF - STEADY)) return;
  put("tOO LAtE", 0, mix(125, 35, t, len));
  wash(BLOOD, mix(55, 0, t, len - 600));
}

// ---- stave five: the morning
// "... too late": the words grow to the first full brightness of the evening while gold runs in from both ends.
void notTooLate(int t, int, bool) {
  put("tOO LAtE", 0, mix(150, 255, t, 1400));
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(0xFFC040, constrain((t - fromEnd(i) * 260) * 255 / 700, 0, 255)));
  soft(X_GOLD, 110);  // the gold that was already in the room
  candles(220);
}
// The bells: "ding" on the left and "dong" on the right swing to and fro, then ring together.
void bells(int t, int len, bool) {
  constexpr int SWING = 430, N = 6;
  float e[2] = {0, 0};
  for (int k = 0; k * SWING <= t; ++k) {
    float p = pulse(t - k * SWING, 250.0f);
    if (k < N) e[k & 1] = max(e[k & 1], p);
    else e[0] = e[1] = max(max(e[0], e[1]), p);
  }
  int out = swell(t, len, 0, 250);
  for (int i = 0; i < DIGITS; ++i) {
    float x = e[i >= 4];
    if (i < 4 || t >= SWING) seg(i, glyph((i < 4 ? "dInG" : "dOnG")[i & 3]), (95 + int(160 * x)) * out / 255);
    led(i, dimmed(blend(X_GOLD, BELL, int(255 * x)), (80 + int(175 * x)) * out / 255));
  }
}
// His laugh: ha, ha, ha, one after the other, three times over, each lighting as it sounds.
void laugh(int t, int len, bool) {
  int out = swell(t, len, 0, 300);
  for (int n = 0; n < 3; ++n) {
    if (t < n * 230) break;
    float e = 0;
    for (int g = 0; g < 3; ++g) e = max(e, pulse(t - g * 880 - n * 230, 150.0f));
    for (int k = 0; k < 2; ++k) {
      seg(n * 3 + k, glyph("HA"[k]), (115 + int(140 * e)) * out / 255);
      led(n * 3 + k, dimmed(blend(n == 1 ? X_GREEN : X_RED, 0xFFE090, int(255 * e)), (95 + int(160 * e)) * out / 255));
    }
  }
}
// The shadow of what would have been, undone. The cold hearth with the empty place; the fire comes back, they lift
// their heads, and the small light comes on where it was missing, with every other light rising to meet it.
void timLives(int t, int, bool) {
  constexpr int T_WARM = 1100, T_RISE = 1900, T_TIM = 2900;
  int in = swell(t, 100000, 350, 0), warm = constrain((t - T_WARM) * 255 / 1500, 0, 255);
  float lift = pulse(t - T_TIM, 500.0f);
  for (int i = 0; i < DIGITS; ++i) {
    if (i == TIM) continue;
    float fl = flutter(i + 100, 110);
    seg(i, t >= T_RISE + abs(i - TIM) * 130 ? FAMILY[i] : BOWED[i], (72 + 88 * warm / 255 + int(60 * lift)) * in / 255);
    led(i, dimmed(blend(GRAVE, blend(0xFF3000, 0xFFA020, int(255 * fl)), warm), (34 + (60 + int(70 * fl)) * warm / 255) * in / 255));
  }
  if (t < T_TIM) return;
  int x = t - T_TIM, v = min(255, x * 255 / 500) * (215 + int(40 * (0.5f - 0.5f * cosf(2 * PI * x / 1200.0f)))) / 255;
  seg(TIM, SEG_DP, v);
  led(TIM, dimmed(0xFFD060, v));
}
void flames(int t, int level) {  // every light a candle flame, lit from the ends inwards
  for (int i = 0; i < DIGITS; ++i)
    led(i, dimmed(FLAME, int(constrain((t - fromEnd(i) * 240) * 255 / 400, 0, 255) * level / 255 * (0.6f + 0.4f * flutter(i)))));
}
// The last picture of a story: the seconds left until a moment (Christmas, the turn of the year), counting down on
// the tubes for as long as the scene lasts, each new second a beat in the tubes and the light. The light it starts
// in turns into the clock's own glow, so the clock simply goes on from there. left < 0: the moment is now; the time.
void counting(int t, int len, bool enter, int32_t left, uint32_t light) {
  static uint8_t lastS;
  static int tickAt;
  if (enter) { lastS = ss; tickAt = -100000; }
  if (ss != lastS) { lastS = ss; tickAt = t; }
  if (left < 0) timeFrame(f);
  else numberFrame(f, left);
  float tick = pulse(t - tickAt, 220.0f);
  memset(bright, (195 + int(60 * tick)) * swell(t, len, 600, 0) / 255, sizeof bright);
  int own = 255 * ledN * ledN / (LED_CAP * LED_CAP);  // the saved glow, as a share of LED_CAP
  for (int i = 0; i < DIGITS; ++i) {
    uint32_t c = blend(dimmed(light, 170), dimmed(glow[i], own), (t - (len - 5000)) * 255 / 4000);
    fxLed[i] = blend(c, 0xFFC060, int(100 * tick));
  }
}

// ---- more pictures
// London in fog: a thin grey bar along the tubes, drifting.
void fog(int t, int len, bool) {
  int v = swell(t, len, 700, 600);
  candles(55, PALE);
  for (int i = 0; i < DIGITS; ++i) {
    float fl = flutter(i + 120, 260);
    seg(i, SEG_G, (40 + int(30 * fl)) * v / 255);
    led(i, dimmed(FROST, (22 + int(16 * fl)) * v / 255));
  }
}
// Bob's fire: one coal. A single point with a dull red light under it, in a cold room.
void oneCoal(int t, int len, bool) {
  int v = swell(t, len, 400, 400);
  float fl = flutter(9, 200);
  frost(24);
  candles(60, PALE);
  seg(3, SEG_DP, (60 + int(50 * fl)) * v / 255);
  fxLed[3] = dimmed(0xFF2000, (50 + int(60 * fl)) * v / 255);
}
// Marley's face in the brass of the door: two eyes in a livid light. They look at him, blink, and are not there.
void face(int t, int len, bool) {
  candles(50, PALE);
  if (t < 350 || t > len - 400) return;
  float fl = flutter(5, 80);
  for (int i = 2; i <= 5; ++i) led(i, dimmed(GHOST, away(i) ? 40 : 90 + int(110 * fl)));
  if (t < 1250 || t > 1360)
    for (int i = 3; i <= 4; ++i) seg(i, 0x63, 120 + int(60 * fl));
}
// Every bell in the house rings: strokes from the middle one on top of the other, faster and faster.
void bellsRiot(int t, int, bool) {
  candles(50, PALE);
  for (int k = 0; k < 9; ++k) {
    int x = t - (260 * k - 9 * k * k);
    if (x < 0) break;
    for (int i = 0; i < DIGITS; ++i) {
      float e = pulse(x - away(i) * 40, 160.0f);
      if (e < 0.03f) continue;
      seg(i, SEG_G, int(150 * e));
      led(i, dimmed(0xC0FFD0, int(200 * e)));
    }
  }
}
// The air outside is full of them: links of chain drifting past, every other one the other way, in a wailing light.
void phantoms(int t, int len, bool) {
  int v = swell(t, len, 500, 700);
  for (int i = 0; i < DIGITS; ++i) {
    float w = 0.5f + 0.5f * sinf(2 * PI * (t / 900.0f - i / 5.0f));
    seg(i, ((i & 1 ? t / 230 : t / 310) + i) & 1 ? 0x63 : 0x5C, (60 + int(70 * w)) * v / 255);
    led(i, dimmed(GHOST, (30 + int(80 * w)) * v / 255));
  }
  candles(70, CORPSE);
}
// His sister comes for him: a second small stroke runs in from the right and stops beside him; then they go out
// together.
void fan(int t, int len, bool) {
  constexpr int T_IN = 300, T_GO = 2400;
  int v = swell(t, len, 300, 400), gone = t < T_GO ? 0 : (t - T_GO) / 150;  // half tubes they have gone, together
  soft(SPIRIT, 85 * v / 255);
  for (int h : {7 + gone, t < T_IN ? 99 : max(8, 15 - (t - T_IN) / 125) + gone}) {
    if (h > 15) continue;
    seg(h / 2, h & 1 ? LOW_R : LOW_L, 150 * v / 255);
    led(h / 2, dimmed(X_GOLD, 120 * v / 255));
  }
}
// The second spirit: a giant two tubes wide, robed in green, a torch held out on one side and Scrooge a small stroke
// on the other. old: the end of his one night: grey, the torch out, and two children in the shelter of his robe.
void giant(int t, int len, bool old) {
  int v = swell(t, len, 500, 500), b = (old ? 120 : 185) * v / 255;
  bool children = old && t > 900;
  seg(2, LOW_R, 130 * v / 255);
  seg(3, 0x31 | (children ? LOW_R : 0), b);
  seg(4, 0x07 | (children ? LOW_L : 0), b);
  for (int i = 0; i < DIGITS; ++i) led(i, hollyAt(i, (old ? 40 : 110) * v / 255));
  for (int i = 3; i <= 4; ++i) led(i, dimmed(old ? 0xB0A030 : X_GREEN, (old ? 110 : 190) * v / 255));
  if (old) return;
  if (alight(5, 85)) seg(5, UP_L, 190 * v / 255);
  led(5, dimmed(X_GOLD, int((140 + 115 * flutter(5, 90)) * v / 255)));
}
void brandy() {  // the pudding's blue flames, under the words
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(0x3050FF, 60 + int(120 * flutter(i, 90))));
}
// The den: three hunched over what they took from the dead man, by one foul lamp.
void den(int t, int len, bool) {
  int v = swell(t, len, 500, 500);
  seg(2, LOW_R, 90 * v / 255);
  seg(3, SEG_DP, 90 * v / 255);
  seg(4, LOW_L, 90 * v / 255);
  seg(5, LOW_L, 90 * v / 255);
  for (int i = 3; i <= 4; ++i) led(i, dimmed(0xA0B020, (60 + int(50 * flutter(3, 140))) * v / 255));
}
// The dead man: not upright like the living but one level line across four tubes, under a sheet, in a pale light.
void body(int t, int len, bool) {
  int v = swell(t, len, 700, 700);
  for (int i = 2; i <= 5; ++i) { seg(i, SEG_G, 85 * v / 255); led(i, dimmed(GRAVE, 40 * v / 255)); }
}
// The churchyard: four stones in the snow. The red point of the Spirit's hand comes along them from the right and
// stops over the empty place in the middle.
void graves(int t, int len, bool) {
  int v = swell(t, len, 600, 300);
  for (int i = 0; i < DIGITS; ++i) {
    if (i == 0 || i == 2 || i == 5 || i == 7) seg(i, 0x37, 70 * v / 255);
    else if (hash(millis() / 450, i + 40) % 4 == 0) seg(i, SEG_DP, 60 * v / 255);
    led(i, dimmed(GRAVE, 22 * v / 255));
  }
  int at = max(4, 7 - t / 450);
  led(at, dimmed(BLOOD, 110 * v / 255));
  if (at == 4) led(3, dimmed(BLOOD, 110 * v / 255));
}
// The boy and the prize bird, a 2 bigger than he is, hopping ahead of him across the display on the way to Bob's.
void prizeBird(int t, int, bool) {
  int at = 7 - t / 300;
  holly(150);
  if (at >= 0) { seg(at, t % 300 < 110 ? 0x43 : 0x5B, 255); led(at, dimmed(0xE08A20, 255)); }
  if (at + 1 >= 0 && at + 1 < DIGITS) seg(at + 1, LOW_L, 220);
}
// Bob is late. The clock plays the clock again: nine; a quarter past; eighteen minutes and a half past.
void lateBob(int t, int, bool) {
  static const uint8_t AT[3][2] = {{0, 0}, {15, 0}, {18, 30}};
  int k = min(2, t / 1100);
  clockFrame(f, 9, AT[k][0], AT[k][1], hours12);
  memset(bright, 150 + int(105 * pulse(t - k * 1100, 200.0f)), sizeof bright);
  holly(110);
}

// The show, beat by beat: what the narrator says (SAY: the sentence, how bright, the light it stands in), the
// pictures, and the title cards, each with how long it stands.
#define SAY(text, peak, ...) {[](int t, int d, bool) { tell(t, d, text, peak); __VA_ARGS__; }, tellMs(text)}
#define CHILL frost(30), candles(65, PALE)
#define LANTERN burn(4, 255), byLight(SPIRIT)
#define GLOOM wash(SHROUD, 16)
const Scene SCENES[] = {
  // prologue
  {match, 4500},
  {title, 4050},
  SAY("by Charles Dickens", 140, candles(200)),
  // stave one: Marley's ghost
  SAY("Old Marley is dead as a doornail", 125, shiver(25), frost(34), candles(mix(200, 70, t, 2500), PALE)),
  SAY("Scrooge his partner goes on alone", 125, shiver(25), CHILL),
  SAY("a tight fisted hand at the grindstone", 125, CHILL),
  SAY("hard and sharp as flint", 125, CHILL),
  SAY("secret and solitary as an oyster", 125, CHILL),
  SAY("It is the night before Christmas", 130, CHILL),
  SAY("London lies cold and biting in fog", 125, CHILL),
  {fog, 2600},
  SAY("In his office he counts his gold", 135, glints(12), CHILL),
  {coins, 4200},
  SAY("His helper Bob Cratchit has one coal for a fire", 125, CHILL),
  {oneCoal, 2200},
  SAY("In bursts Fred his sister's son", 145, frost(24), candles(mix(65, 210, t, 1500)), soft(X_GOLD, mix(0, 60, t, 2500))),
  SAY("A merry Christmas uncle", 175, candles(210), holly(mix(60, 130, t, 1500))),
  {bah, 1500},
  {[](int t, int d, bool) {
     card(t, d, "HUMbUG", 185, -1, 60, 450);
     for (int i = 1; i <= 6; ++i) led(i, dimmed(FROST, int(200 * pulse(t, 200.0f))));
   }, 1500},
  SAY("Boil such fools in their puddings", 130, frost(30), candles(45, PALE)),
  SAY("Fred still bids his uncle to dinner", 140, frost(24), candles(120), soft(X_GOLD, 40)),
  SAY("Scrooge refuses", 125, CHILL),
  SAY("A pair of callers beg a little for the poor", 130, CHILL),
  SAY("Are there no prisons says Scrooge", 135, CHILL),
  SAY("no poorhouses", 135, CHILL),
  SAY("Let the poor die", 135, frost(36), candles(55, PALE)),
  SAY("and decrease the surplus population", 135, frost(36), candles(55, PALE)),
  SAY("A boy sings a carol at his door", 140, frost(26), candles(mix(60, 150, t, d))),
  {carollers, 2600},
  {dark, 500},
  SAY("Scrooge chases the singer off", 125, frost(30), candles(45, PALE)),
  SAY("Bob gets Christmas day off grudgingly", 125, CHILL),
  SAY("Scrooge goes to his cold lonely house", 120, frost(26), candles(55, PALE)),
  SAY("On his door he sees Marley's face", 120, frost(22), candles(50, PALE)),
  {face, 2400},
  SAY("All the bells in the house start ringing", 125, frost(22), candles(50, PALE)),
  {bellsRiot, 2400},
  SAY("Then a chain clanging on the stairs", 125, frost(22), candles(55, t < 4500 ? PALE : CORPSE)),
  {chain, 4200},
  SAY("Through the door glides Marley's ghost", 150, haunt(t, d)),
  SAY("bound in a chain of ledgers deeds and steel purses", 150, haunt(t, d)),
  SAY("I forged this chain in life yard by yard", 150, haunt(t, d)),
  SAY("Yours is as long and longer", 150, haunt(t, d)),
  SAY("No rest no peace for us", 150, haunt(t, d)),
  SAY("The good of others should be our business", 150, haunt(t, d)),
  SAY("You can still escape this fate", 150, haunt(t, d)),
  SAY("Three Spirits shall haunt you", 155, haunt(t, d), wash(0xC0FFE0, int(200 * pulse(t - 500, 80.0f))),
      wash(0xC0FFE0, int(200 * pulse(t - 780, 80.0f))), wash(0xC0FFE0, int(200 * pulse(t - 1060, 80.0f)))),
  SAY("the first as the bell tolls one", 150, haunt(t, d)),
  SAY("Outside the air is full of ghosts in chains", 140, haunt(t, d)),
  {phantoms, 3200},
  {[](int, int, bool) { candles(45); }, 700},
  // stave two: the first of the three spirits
  {strikeOne, 5200},
  {spiritLight, 1500},
  SAY("The Ghost of Christmas Past", 170, LANTERN),
  SAY("a child yet so old on its head a clear light", 170, LANTERN),
  SAY("It leads Scrooge to his old school", 165, LANTERN),
  SAY("A boy sits there alone", 150, soft(SPIRIT, 80)),
  {alone, 1800},
  SAY("The boy is Scrooge", 150, soft(SPIRIT, 80)),
  SAY("His little sister Fan runs in", 160, soft(SPIRIT, 100)),
  {fan, 3600},
  SAY("Dear brother father sends for you", 165, soft(X_GOLD, 110)),
  SAY("She died young and left one child Fred", 150, soft(SPIRIT, 80)),
  SAY("Then his first boss a jolly old soul", 170, soft(X_GOLD, 125)),
  SAY("clears the floor for a Christmas ball", 175, soft(X_GOLD, 135)),
  {[](int t, int d, bool) { dance(t, d, false); }, 3870},
  SAY("So little gold so great a joy", 170, soft(X_GOLD, 120)),
  SAY("and Scrooge feels a pang for Bob", 155, soft(SPIRIT, 90)),
  {belle, 2000},
  SAY("A golden idol has replaced her she says", 150, wash(blend(ROSE, FROST, t * 255 / d), mix(110, 55, t, d))),
  {gold, 1700},
  SAY("Be happy in the life you chose", 135, wash(blend(ROSE, FROST, 128), 60)),
  {belleGoes, 2600},
  SAY("Spirit no further", 150, burn(4.0f - 1.5f * t / d, 255), byLight(SPIRIT)),
  {snuff, 1300},
  // stave three: the second of the three spirits
  {[](int t, int, bool) { toll(t, 2, 1300, RUDDY, 235, 190); candles(45); }, 2800},
  {blaze, 1200},
  SAY("The Ghost of Christmas Present", 195, holly(165)),
  SAY("a jolly giant in green holding a torch", 190, holly(150)),
  {[](int t, int d, bool) { giant(t, d, false); }, 2800},
  SAY("At Bob Cratchit's poor house", 185, hearth(150, false)),
  {[](int t, int d, bool) { hearth(swell(t, d, 400, 250)); }, 2600},
  SAY("No one has seen such a goose", 190, hearth(150, false)),
  SAY("and a pudding afire in brandy", 190, hearth(70, false), brandy()),
  SAY("Tiny Tim sits close to his father", 190, hearth(110, false), soft(X_GOLD, 70)),
  {family, 3600},
  {[](int t, int d, bool) {
     card(t, d, "bLESS US", mix(150, 195, t, 1200), -1, 450, 400);
     hearth(70, false);
     soft(X_GOLD, mix(90, 160, t, 1200));
   }, 2200},
  SAY("Spirit say he shall be spared", 175, hearth(90, false)),
  SAY("I see a seat unused and a crutch laid by", 160, hearth(70, false)),
  SAY("If nothing changes the child shall die", 155, hearth(55, false)),
  SAY("Then let it die and decrease the surplus population", 150, frost(40), hearth(30, false)),
  SAY("Scrooge hangs his head", 135, hearth(40, false)),
  {familyFades, 3700},
  SAY("At Fred's house laughter and riddles", 190, holly(165)),
  {[](int t, int d, bool) { dance(t, d, false); }, 2150},
  SAY("A beast that snarls and grunts about London", 185, holly(150)),
  SAY("It's uncle Scrooge", 195, holly(165), glints(20)),
  SAY("Still Fred lifts his glass to the old boy", 185, holly(150)),
  SAY("Under the Spirit's robe a boy and a girl hide", 150, holly(mix(120, 40, t, d))),
  {[](int t, int d, bool) { giant(t, d, true); }, 3200},
  SAY("The boy is Ignorance the girl is Need", 140, wash(0xB0A030, 50)),
  SAY("Are there no prisons says the Spirit", 135, frost(36)),
  SAY("no poorhouses", 135, frost(36)),
  // stave four: the last of the spirits
  {[](int t, int, bool) { toll(t - 1200, 3, 1500, 0x7050FF, 150, 120, 62); }, 5700},
  {phantom, 5600},
  SAY("The last Spirit is a hooded shape that only points", 90, GLOOM),
  SAY("Traders in the city laugh at a death", 90, GLOOM),
  SAY("It shall be a cheap funeral", 90, GLOOM),
  SAY("I shall go if a lunch is offered", 90, GLOOM),
  SAY("In a filthy shop three sell a dead one's goods", 90, GLOOM),
  {den, 2600},
  SAY("his spoons his shirt his bed curtains", 90, wash(0xA0B020, 22)),
  SAY("On a bare bed under a sheet lies a body", 88, GLOOM),
  {body, 3000},
  SAY("No one sheds a tear", 88, wash(GRAVE, 20)),
  SAY("At Bob's house all is still", 90, wash(GRAVE, 26)),
  {emptyPlace, 4400},
  SAY("Oh his little little child cries Bob", 95, wash(GRAVE, 26)),
  SAY("Then a cold neglected churchyard", 88, wash(GRAVE, 22)),
  {graves, 2800},
  SAY("The Spirit points to a stone", 90, wash(GRAVE, 22), led(3, dimmed(BLOOD, 100)), led(4, dimmed(BLOOD, 100))),
  {stone, 4400},
  SAY("No Spirit oh no no", 120, wash(BLOOD, 40)),
  SAY("I can change I shall change", 125, wash(BLOOD, 36)),
  SAY("I shall hold Christmas in this heart all the year", 125, wash(BLOOD, 32)),
  SAY("Let this stone be blotted clean", 125, wash(BLOOD, mix(32, 12, t, d))),
  {tooLate, 2600},
  {dark, 1300},
  // stave five: the end of it
  {[](int t, int, bool) { candles(mix(0, 120, t, 1200), FLAME, true); }, 1400},
  SAY("He is in his bed and it is his bedpost", 170, candles(170)),
  SAY("Best of all the years ahead are his", mix(170, 215, t, d), candles(200), soft(X_GOLD, mix(0, 110, t, d))),
  {[](int t, int d, bool) { card(t, d, "nOt", 170, -1, 350, 120); candles(200, FLAME, true); soft(X_GOLD, 110); }, 1300},
  {notTooLate, 2300},
  SAY("as light as a feather as happy as an angel", 255, soft(X_GOLD, 150), candles(220)),
  {laugh, 2800},
  SAY("He flings open the shutters", 255, soft(X_GOLD, mix(110, 200, t, d))),
  SAY("no fog but a clear bright golden day", 255, soft(0xFFD070, 200)),
  {bells, 3870},
  SAY("He calls to a boy for the date", 255, holly(150)),
  SAY("Today sir is Christmas day", 255, holly(165), glints(20)),
  SAY("The Spirits did it all in one night", 255, soft(X_GOLD, 150)),
  SAY("Go buy the great bird at the poulterer's", 255, holly(150)),
  {prizeBird, 2800},
  SAY("It is for Bob Cratchit's house", 255, holly(150)),
  SAY("To the poor he gifts a fortune", 255, soft(X_GOLD, 150), glints(25)),
  SAY("At Fred's door he begs to join the dinner", 255, holly(150)),
  SAY("Fred's joy nearly tears his hand off", 255, holly(165)),
  {[](int t, int d, bool) { dance(t, d, true); }, 2150},
  SAY("The day after Bob is late", 255, holly(110)),
  {lateBob, 3600},
  SAY("I shall not stand this any longer snarls Scrooge", 255, frost(60)),
  SAY("and so I shall raise your salary", 255, soft(X_GOLD, 170), wash(BELL, int(255 * pulse(t - 4300, 300.0f)))),
  SAY("Go buy coal before you dot another i Bob Cratchit", 255, hearth(150, false)),
  SAY("Scrooge did it all and far further", 255, soft(X_GOLD, 150)),
  {timLives, 4800},
  SAY("To Tiny Tim that did not die he is a second father", 255, flames(t, 200)),
  SAY("as good a friend as good a boss as good a soul", 255, flames(100000, 200)),
  SAY("as the good old city had", 255, flames(100000, 200)),
  SAY("People said none held Christmas as he did", 255, flames(100000, 200)),
  SAY("Let that be truly said of us all", 255, flames(100000, 205)),
  SAY("And so as Tiny Tim said", 255, flames(100000, 205)),
  {[](int t, int d, bool) { card(t, d, "GOd", 255); flames(100000, 210); }, 1500},
  {[](int t, int d, bool) { card(t, d, "bLESS US", 255); flames(100000, 215); }, 2000},
  {[](int t, int d, bool) { card(t, d, "EVErYOnE", 255, -1, 300, 600); flames(100000, 225); }, 2600},
  // and how long it is until Christmas
  {[](int t, int d, bool) {
     tell(t, d, christmasNow() ? "Merry Christmas" : "Seconds until Christmas", 255);
     flames(100000, 215);
   }, tellMs("Seconds until Christmas")},
  {[](int t, int d, bool enter) { counting(t, d, enter, christmasNow() ? -1 : secondsToChristmas(), FLAME); }, 12000},
};
#undef CHILL
#undef LANTERN
#undef GLOOM
constexpr int N = sizeof SCENES / sizeof *SCENES;
}  // namespace carol
