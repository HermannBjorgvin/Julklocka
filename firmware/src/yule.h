// Five Christmas pages without an end, for a clock left on of an evening; SET moves on. Included by main.cpp inside
// namespace acts, after carol.h, whose tools they use.
//
// All five are built on the tubes' second, fainter set of segments (faint()): one tube can show two brightnesses at
// once, so a picture has a near and a far, a thing and what moves past it.
//   fireside    "HEArtH"     a fire: bright roots, faint tongues and sparks over a bed of coals. It keeps the minutes:
//                            as each one turns the flames sink and the time glows in the embers, then a new log
//                            lands, sparks fly, it catches and burns down again. UP throws a log on, DOWN looks at
//                            the embers.
//   snow globe  "SnO.GLObE"  snow falls through all eight tubes, faint; where it settles it stays, bright, and it only
//                            settles in the shape of the time. When a digit changes its snow slides off and the new
//                            one snows in. UP or DOWN shakes the globe (it is also shaken on the hour).
//   candles     "CAndLES"    the four Advent candles at the ends, as many burning as the calendar says (one from the
//                            first Sunday of Advent, all four from the fourth and for the rest of the year), the
//                            earliest burned down low. The time stands between them and is only as bright as their
//                            light on it. A draught passes now and then. UP lights one more, DOWN puts one out.
//   pane        "FrOSt"      the time behind a window pane. Frost ferns creep in from both ends until the pane is
//                            white; as the minute turns a warm coin is pressed to the glass (Kay and Gerda's
//                            peephole in The Snow Queen) and it thaws from the middle. UP or DOWN presses the coin.
//   sleigh      "SLEIGH"     a street of eight houses: the windows go dark one by one, a sleigh crosses the roofs
//                            behind a red nose, something drops down every chimney, and in the morning the street
//                            lights up red, green and gold. 46 s, round and round.
namespace yule {
using namespace carol;
using Run = void (*)(uint32_t t, bool enter, int poke);

constexpr uint8_t S_TOP = 0x01, S_BOT = 0x08;
constexpr uint32_t WINDOW = 0xFF9A30, NIGHT = 0x1828C0;

int since(uint32_t t, uint32_t at) { return int32_t(t - at); }
// milliseconds into the minute by the clock's own seconds, so that things can happen as the minute turns
int minuteMs() {
  static uint8_t lastS = 255;
  static uint32_t at = 0;
  uint32_t now = millis();
  if (!timeValid) return now % 60000;
  if (ss != lastS) { lastS = ss; at = now; }
  return ss * 1000 + min<uint32_t>(now - at, 999);
}
// the hours and minutes for the four middle tubes, a point between them (12-hour: no leading zero)
void hoursMinutes(uint8_t *d) {
  int h = hours12 ? (hh % 12 ? hh % 12 : 12) : hh;
  d[0] = hours12 && h < 10 ? 0 : FONT[h / 10];
  d[1] = FONT[h % 10] | SEG_DP;
  d[2] = FONT[mm / 10];
  d[3] = FONT[mm % 10];
}

// ---------------------------------------------------------------- the fireside
// Two tongues of flame to a tube, each licking upwards again and again: its root in the lower upright (bright), its
// tip in the upper one and a spark on the top bar (faint), over the coals on the bottom bar. The fire is highest in
// the middle. burn says how strongly it burns: a new log 4.5 s into every minute, the blaze, the dying down.
void fireside(uint32_t t, bool enter, int poke) {
  static const uint8_t TALL[DIGITS] = {1, 2, 3, 4, 4, 3, 2, 1};
  constexpr int T_LOG = 4500;
  static uint32_t logAt, peekAt;  // a log thrown on by hand; a look at the embers
  if (enter) logAt = peekAt = t - 600000;
  if (poke > 0 && since(t, logAt) > 1500) logAt = t;
  if (poke < 0 && since(t, peekAt) > 5200) peekAt = t;
  int m = minuteMs(), lx = since(t, logAt), px = since(t, peekAt);
  float burn = m < T_LOG ? 0.10f
             : m < 11000 ? 0.30f + 0.70f * (m - T_LOG) / 6500.0f
             : m < 40000 ? 1.00f - 0.15f * (m - 11000) / 29000.0f
             : m < 57000 ? 0.85f - 0.50f * (m - 40000) / 17000.0f
             : 0.35f - 0.25f * (m - 57000) / 3000.0f;
  float embers = m < 3800 ? 1.0f : m < T_LOG ? (T_LOG - m) / 700.0f : m > 58800 ? (m - 58800) / 1200.0f : 0.0f;
  float peek = px < 0 ? 0.0f : px < 600 ? px / 600.0f : px < 4200 ? 1.0f : px < 5000 ? (5000 - px) / 800.0f : 0.0f;
  bool byHand = lx >= 0 && lx < 60000;
  if (byHand && lx < 8000) embers = peek = 0;  // a fresh log: flames, not embers
  embers = max(embers, peek);
  burn = burn * (1.0f - 0.9f * peek) + (byHand ? 0.7f * expf(-lx / 12000.0f) : 0.0f);
  int landed = min(m >= T_LOG ? m - T_LOG : 100000, byHand ? lx : 100000);  // since the last log came down
  bool thud = landed < 250;
  float sparks = landed >= 250 && landed < 1900 ? 1.0f - (landed - 250) / 1650.0f : 0.0f;
  burn = constrain(thud ? burn * 0.35f : burn, 0.0f, 1.45f);

  uint8_t time8[DIGITS];
  clockFrame(time8, hh, mm, ss, hours12);
  uint32_t n = millis();
  int pop = hash(n / 90, 900) % 300;  // now and then a knot of resin goes off in one tube
  for (int i = 0; i < DIGITS; ++i) {
    float fl = flutter(i + 100, 110), coal = flutter(i + 160, 900);
    float heat = min(1.0f, burn * (0.40f + 0.15f * TALL[i]) * (0.55f + 0.45f * fl));
    led(i, dimmed(blend(0xFF2000, 0xFFA020, int(255 * heat)), (thud ? 20 : 36) + int(219 * heat)));
    if (embers >= 0.15f) {  // the time, glowing like coals: every tube breathes by itself, and its light with it
      float e = (embers - 0.15f) / 0.85f;
      seg(i, time8[i], int((80 + 80 * coal) * e));
      led(i, dimmed(0xFF2800, int((60 + 90 * coal) * e)));
      continue;
    }
    uint8_t hot = 0, cool = S_BOT;
    int reach = int(TALL[i] * (0.35f + 0.95f * burn));
    for (int side = 0; side < 2; ++side) {
      uint32_t k = n / (side ? 85 : 70) + hash(i, side) % 16, age = k % 6;
      int top = reach - int(hash(k / 6, i * 2 + side) % 3);  // how high this lick gets
      if (age <= 2 && top >= 1) hot |= side ? LOW_L : LOW_R;
      if (age >= 1 && age <= 3 && top >= 2) cool |= side ? UP_L : UP_R;
      if (age == 4 && top >= 3) cool |= S_TOP;  // the spark it leaves
    }
    int b = int((150 + 105 * fl) * min(1.0f, 0.45f + 0.6f * burn));
    if (hot) seg(i, hot, b);
    faint(i, cool, max(52 + int(34 * coal), b * 2 / 5));
    if (sparks > 0 && int(hash(n / 45, i + 60) % 100) < int(60 * sparks) * TALL[i] / 4) {
      seg(i, S_TOP, 230);
      led(i, dimmed(0xFFD060, 210));
    }
    if (burn > 0.5f && pop == i && TALL[i] >= 2) {
      seg(i, S_TOP | hot, 255);
      led(i, dimmed(0xFFE8B0, 255));
    }
  }
}

// ---------------------------------------------------------------- the snow globe
// A flake comes down a tube by its left or its right side (WAY), one segment at a time. On the four middle tubes it
// stays on the lowest segment of the time that is still bare on its way, so every digit builds from the bottom up;
// anywhere else it falls through.
constexpr int FLAKES = 40, FIRST = 2;  // the time stands on tubes 2..5
const uint8_t WAY[2][6] = {{S_TOP, UP_L, SEG_G, LOW_L, S_BOT, 0}, {S_TOP, UP_R, SEG_G, LOW_R, S_BOT, SEG_DP}};
struct Flake { uint32_t next; uint16_t stepMs; uint8_t tube, side, pos; bool live, loose; };  // loose: slid off, will not settle
Flake flakes[FLAKES];
uint8_t want[4], lying[4];  // the time's segments on the four tubes; those that have snow on them
uint32_t landAt[DIGITS], shakeAt, flakeAt, wholeAt;
bool wasWhole;

void drop(uint32_t t, int tube, int side, int pos, bool loose, int wait = 0) {
  for (auto &k : flakes) {
    if (k.live) continue;
    k = {0, uint16_t(150 + random(100)), uint8_t(tube), uint8_t(side), uint8_t(pos), true, loose};
    k.next = t + wait + k.stepMs;
    return;
  }
}
uint8_t bareIn(int tube) {  // the segments of the time still without snow in a tube
  int k = tube - FIRST;
  return k >= 0 && k < 4 ? want[k] & ~lying[k] : 0;
}
bool leads(int side, int from, uint8_t segs) {  // does this way down, from here on, pass any of these segments?
  for (int q = from; q < 6; ++q)
    if (WAY[side][q] & segs) return true;
  return false;
}
void snowGlobe(uint32_t t, bool enter, int poke) {
  if (enter) {
    memset(flakes, 0, sizeof flakes);
    memset(want, 0, sizeof want);
    memset(lying, 0, sizeof lying);
    for (auto &a : landAt) a = t - 60000;
    shakeAt = t - 1500;  // as if it had just been shaken: it comes down thick at first
    flakeAt = t;
    wasWhole = false;
  }
  int sx = since(t, shakeAt);
  if ((poke || (timeValid && mm == 0 && ss == 0)) && sx > 4000) {  // shaken
    shakeAt = t;
    sx = 0;
    memset(flakes, 0, sizeof flakes);
    memset(lying, 0, sizeof lying);
  }
  uint32_t n = millis();
  if (sx >= 0 && sx < 1500) {  // everything in it whirls
    int v = sx < 1100 ? 255 : (1500 - sx) * 255 / 400;
    for (int i = 0; i < DIGITS; ++i) {
      int ph = n / 55 + i * 2;
      seg(i, LOOP[ph % 6], 215 * v / 255);
      faint(i, LOOP[(ph + 2) % 6] | LOOP[(ph + 4) % 6] | (hash(n / 80, i) & 1 ? SEG_G : 0), 100 * v / 255);
      led(i, dimmed(0xC0D8FF, int((90 + 120 * (0.5f + 0.5f * sinf(n / 90.0f - i * 0.9f))) * v / 255)));
    }
    return;
  }
  uint8_t now4[4];
  hoursMinutes(now4);
  for (int k = 0; k < 4; ++k) {  // a digit has changed: the snow that lay there slides off
    if (now4[k] == want[k]) continue;
    for (int pos = 0; pos < 6; ++pos) {
      int first = random(2);
      for (int j = 0; j < 2; ++j) {
        uint8_t sg = WAY[first ^ j][pos];
        if (sg & lying[k]) { lying[k] &= ~sg; drop(t, FIRST + k, first ^ j, pos, true, random(400)); }
      }
    }
    want[k] = now4[k];
  }
  for (auto &k : flakes) {
    if (!k.live || since(t, k.next) < 0) continue;
    k.next = t + k.stepMs;
    uint8_t bare = k.loose ? 0 : bareIn(k.tube);
    if ((WAY[k.side][k.pos] & bare) && !leads(k.side, k.pos + 1, bare)) {  // nothing bare below it: here it stays
      lying[k.tube - FIRST] |= WAY[k.side][k.pos];
      landAt[k.tube] = t;
      k.live = false;
      continue;
    }
    ++k.pos;
    if (k.pos > 5 || !WAY[k.side][k.pos] || (k.pos == 5 && !(bare & SEG_DP))) k.live = false;
  }
  if (since(t, flakeAt) >= 0) {
    bool thick = sx < 10000;
    flakeAt = t + (thick ? 110 + random(140) : 220 + random(380));
    int tube = random(DIGITS), side = random(2);
    if (random(2)) {  // every other flake goes where the time is still bare
      int needy[4], nn = 0;
      for (int k = 0; k < 4; ++k)
        if (want[k] & ~lying[k]) needy[nn++] = FIRST + k;
      if (nn) tube = needy[random(nn)];
    }
    uint8_t bare = bareIn(tube);
    if (bare && leads(0, 0, bare) != leads(1, 0, bare)) side = leads(1, 0, bare);
    bool busy = false, timeTube = tube >= FIRST && tube < FIRST + 4;
    for (auto &k : flakes) busy |= k.live && k.tube == tube && k.side == side && k.pos < 2;
    if (!busy && (bare || !timeTube || random(4) == 0)) drop(t, tube, side, 0, false);  // few pass a finished digit
  }

  bool whole = true;
  for (int k = 0; k < 4; ++k) whole &= want[k] == lying[k];
  if (whole && !wasWhole) wholeAt = t;
  wasWhole = whole;
  int calm = whole ? min(255, since(t, wholeAt) * 255 / 1500) : 0;  // the time is all there: moonlight on it
  for (auto &k : flakes)
    if (k.live) faint(k.tube, WAY[k.side][k.pos], k.tube >= FIRST && k.tube < FIRST + 4 ? 62 : 90);  // fainter past the time
  for (int i = 0; i < DIGITS; ++i) {
    int k = i - FIRST, drift = int(26 * flutter(i + 300, 1300));
    float land = pulse(since(t, landAt[i]), 280.0f);
    bool timeTube = k >= 0 && k < 4;
    if (timeTube && lying[k]) seg(i, lying[k], 205 + int(50 * land));
    uint32_t night = dimmed(0x3050FF, 44 + drift);
    led(i, timeTube ? blend(night, dimmed(0x90B0FF, 74 + drift), calm) : night);
    led(i, dimmed(0xFFFFFF, int(180 * land)));  // a flake has settled
  }
}

// ---------------------------------------------------------------- the Advent candles
// how many of the four burn today: one from the first Sunday of Advent, one more each Sunday, all four from the
// fourth (the Sunday before Christmas Day) and for the rest of the year
int adventCandles() {
  if (!timeValid) return 4;
  int32_t days = dayNumber(locNow.y, 12, sundayFrom(locNow.y, 12, 18)) - dayNumber(locNow.y, locNow.mo, locNow.d);
  return days <= 0 || days > 21 ? 4 : 4 - (days + 6) / 7;  // days: until the fourth Sunday
}
// A candle is the left side of its tube: wax in the lower upright (faint), the flame in the upper one (bright,
// unsteady, with its light underneath). One that has burned on three Sundays is short: its flame sits in the lower
// upright. An unlit one is all wax. The time on the four middle tubes is lit by them: each tube as bright as the
// candlelight that reaches it, so with one candle it is dim and brighter on that side, and with four it is bright.
void advent(uint32_t t, bool enter, int poke) {
  static const uint8_t STAND[4] = {0, 7, 1, 6};  // the tubes they stand on, in the order they are lit
  static bool lit[4];
  static uint32_t at[4], nextAt, pokeAt;  // when each was lit or put out
  static int8_t hand;                     // how many more (or fewer) than the calendar's, by UP and DOWN
  if (enter) {
    memset(lit, 0, sizeof lit);
    for (auto &a : at) a = t - 60000;
    hand = 0;
    nextAt = t + 500;
    pokeAt = t - 1000;
  }
  int n = adventCandles();
  if (poke && since(t, pokeAt) > 300) { pokeAt = t; hand = constrain(n + hand + poke, 0, 4) - n; }
  int count = constrain(n + hand, 0, 4), burning = 0;
  for (bool b : lit) burning += b;
  if (burning != count && since(t, nextAt) >= 0) {  // they are lit one after the other, and put out the same way
    int k = burning < count ? burning : burning - 1;
    lit[k] = burning < count;
    at[k] = t;
    nextAt = t + 650;
  }
  int dph = t % 27000;  // every 27 s a draught comes through from the left
  float light[DIGITS] = {};
  for (int k = 0; k < 4; ++k) {
    int c = STAND[k], x = since(t, at[k]);
    bool low = n - k >= 3;
    if (!lit[k]) {
      uint8_t smoke = 0;  // just put out: a wisp goes up from the wick
      if (x < 750 && (hash(millis() / 80, c) & 1)) smoke = low && x < 350 ? UP_L : S_TOP;
      faint(c, (low ? LOW_L : LOW_L | UP_L) | smoke, 55);
      if (x < 900) led(c, dimmed(0x8098B0, 70 * (900 - x) / 900));
      continue;
    }
    float fl = 0.62f + 0.38f * flutter(c + 20, 105);
    int gx = dph - (c + 1) * 155;  // since the draught reached this candle
    bool lean = gx >= 0 && gx < 280;
    float b = fl * (1.0f - 0.72f * pulse(gx, 380.0f)) * min(1.0f, 0.3f + x / 250.0f);
    seg(c, lean ? (low ? SEG_G : S_TOP) : (low ? LOW_L : UP_L), int(255 * b));  // blown over for a moment
    if (!low) faint(c, LOW_L, 58);
    led(c, dimmed(blend(FLAME, 0xFFE8C0, int(255 * pulse(x, 180.0f))), int(255 * b)));
    for (int i = 2; i <= 5; ++i) {
      float far = abs(i - c) / 1.6f;
      light[i] += b / (1 + far * far);
    }
  }
  uint8_t d[4];
  hoursMinutes(d);
  for (int k = 0; k < 4; ++k) {
    seg(2 + k, d[k], min(255, 22 + int(250 * light[2 + k])));
    led(2 + k, dimmed(FLAME, int(70 * min(1.0f, light[2 + k]))));
  }
}

// ---------------------------------------------------------------- the frosted pane
// ice[i]: how much frost is on tube i, 0..1. It grows from the ends: a fern of three crystals a tube, one after the
// other (faint; slanting strokes with one bar, which no digit is made of), while the digit behind it dims and at
// last is gone. The thaw runs the
// other way, from the middle outwards, with a copper light under the tubes where the coin is and a drop of meltwater
// on each decimal point.
void pane(uint32_t t, bool enter, int poke) {
  static const int START[4] = {45000, 31000, 17000, 5000};  // ms after a thaw at which the frost reaches a tube, by away()
  static const float AT[3] = {0.12f, 0.42f, 0.72f};  // how much frost it takes for each crystal
  // the ferns of the four left-hand tubes, each in the order it forms (from the outside); the right half mirrors them
  static const uint8_t FERN[4][3] = {{UP_L, S_BOT, LOW_R}, {LOW_L, S_TOP, UP_R}, {UP_L, S_TOP, LOW_R}, {LOW_L, S_BOT, UP_R}};
  auto mirrored = [](uint8_t sg) -> uint8_t {
    return sg == UP_L ? UP_R : sg == UP_R ? UP_L : sg == LOW_L ? LOW_R : sg == LOW_R ? LOW_L : sg;
  };
  constexpr int GROW = 12000, MELT = 2600;
  static uint32_t thawAt;
  static float ice[DIGITS], from[DIGITS];
  static int lastM;
  int m = minuteMs();
  if (enter) {  // as far frosted as this minute has got
    thawAt = t - m;
    for (auto &x : from) x = 0;
    lastM = m;
  }
  bool turned = m < lastM - 30000;
  lastM = m;
  if ((turned || poke) && since(t, thawAt) > MELT) {
    thawAt = t;
    memcpy(from, ice, sizeof from);
  }
  int x = since(t, thawAt);
  uint8_t d[DIGITS];
  clockFrame(d, hh, mm, ss, hours12);
  uint32_t n = millis();
  for (int i = 0; i < DIGITS; ++i) {
    int w = away(i), mx = x - w * 350;  // the thaw reaches a tube 350 ms after its inner neighbour
    float a = x < MELT ? from[i] * (1.0f - constrain(mx / 700.0f, 0.0f, 1.0f))
                       : constrain((x - START[w]) / float(GROW), 0.0f, 1.0f);
    ice[i] = a;
    if (a < 0.97f) seg(i, d[i], int(255 * (1.0f - a)));
    int grown = 0;
    while (grown < 3 && a > AT[grown]) ++grown;
    uint8_t fern = 0;
    for (int j = 0; j < grown; ++j) fern |= i < DIGITS / 2 ? FERN[i][j] : mirrored(FERN[DIGITS - 1 - i][j]);
    if (fern) faint(i, fern, 42 + int(58 * a));
    float glint = 0;
    if (x >= MELT && grown) glint = pulse(x - START[w] - int(AT[grown - 1] * GROW), 240.0f);  // a crystal has just formed
    if (a > 0.5f && hash(n / 150, i + 900) % 45 == 0) glint = max(glint, 0.7f);
    led(i, blend(dimmed(FLAME, 40), dimmed(FROST, 150), int(255 * min(1.0f, a * 1.4f))));  // the room's warmth, or ice
    led(i, dimmed(0xFFFFFF, int(170 * glint)));
    if (x < MELT && mx >= 0) {
      fxLed[i] = blend(fxLed[i], dimmed(0xFF5A10, 240), int(255 * pulse(mx, 800.0f) * (w ? 0.55f : 1.0f)));  // the coin
      if (from[i] > 0.3f && mx > 700 && mx < 1000) seg(i, SEG_DP, 255);
    }
  }
}

// ---------------------------------------------------------------- the sleigh
// Houses are the lower half of a tube (faint), every other one with a chimney; a window is the light under it. The
// sky is the upper half: stars on the top bar, then two reindeer and a sleigh (bright), Rudolph's nose a red light
// leading them and gold dust behind. What comes down a chimney ends as the decimal point: a present by the door.
void sleigh(uint32_t t, bool, int) {
  constexpr int LOOP_MS = 46000, T_BED = 3000, T_FLY = 12000, STEP = 300, T_LAND = T_FLY + 11 * STEP, T_DAWN = 20000,
                T_WAKE = 24000, T_DUSK = 42000;
  static const uint8_t HOUSE[DIGITS] = {0x54, 0x74, 0x54, 0x74, 0x56, 0x54, 0x56, 0x54};
  static const uint8_t BED[DIGITS] = {5, 1, 7, 3, 0, 6, 2, 4};  // the order in which they go to bed
  int x = t % LOOP_MS;
  uint32_t n = millis();
  int lead = x >= T_FLY && x < T_LAND ? (x - T_FLY) / STEP : -99;  // the tube Rudolph is over
  bool gallop = (x - T_FLY) / (STEP / 2) & 1;
  for (int i = 0; i < DIGITS; ++i) {
    bool left = i < DIGITS / 2, chimney = HOUSE[i] != 0x54;
    int bed = T_BED + BED[i] * 750, wake = T_WAKE + (7 - BED[i]) * 450;
    bool up = x < bed || x >= wake;  // somebody in the house is awake
    int wall = x < bed ? 72 : x < wake ? 52 : x < T_DUSK ? 100 : mix(100, 72, x - T_DUSK, LOOP_MS - T_DUSK);
    uint8_t sky = 0;
    if (chimney && up && (hash(n / 400, i + 600) & 1)) sky |= S_TOP;  // smoke from the chimney
    if (x > T_BED + 6500 && x < T_DAWN + 2000 && (x < T_FLY - 600 || x > T_LAND + 400) && hash(x / 1900, i + 700) % 4 == 0)
      sky |= S_TOP;  // a star
    faint(i, HOUSE[i] | sky, wall);
    // the light under it: the window in the evening, the night sky, the dawn, Christmas morning
    uint32_t night = dimmed(NIGHT, 26), c;
    if (x < bed) c = dimmed(WINDOW, 95 + int(30 * flutter(i + 400, 600)));
    else if (x < T_DAWN) c = blend(dimmed(WINDOW, 95), night, (x - bed) * 255 / 500);
    else if (x < wake) c = blend(night, dimmed(0xFF5070, 60), (x - T_DAWN) * 255 / (T_WAKE - T_DAWN));
    else if (x < T_DUSK) c = blend(dimmed(0xFFE0A0, 255), hollyAt(i, 165), (x - wake) * 255 / 350);
    else c = blend(hollyAt(i, 165), dimmed(WINDOW, 110), (x - T_DUSK) * 255 / (LOOP_MS - T_DUSK));
    led(i, c);
    // the team
    if (i == lead) { seg(i, gallop ? 0x03 : 0x21, 235); fxLed[i] = dimmed(0xFF0000, 255); }
    if (i == lead - 1) { seg(i, gallop ? 0x21 : 0x03, 235); led(i, dimmed(0xFFC040, 110)); }
    if (i == lead - 2) { seg(i, UP_L | SEG_G, 235); led(i, dimmed(0xFFC040, 200)); }
    if (lead > -99 && (i == lead - 3 || i == lead - 4))
      led(i, dimmed(0xFFC040, (i == lead - 3 ? 130 : 60) * (55 + int(hash(n / 70, i) % 46)) / 100));
    // down the chimney
    int y = x - (T_FLY + (i + 2) * STEP + STEP / 2);
    if (y >= 0 && x < T_DUSK) {
      if (y < 180) seg(i, left ? UP_L : UP_R, 235);
      else if (y < 360) seg(i, left ? LOW_L : LOW_R, 235);
      else seg(i, SEG_DP, x >= wake ? (hash(n / 200, i + 800) & 1 ? 255 : 150) : 95 + int(55 * flutter(i + 500, 400)));
      led(i, dimmed(0xFFD060, int(220 * pulse(y - 360, 300.0f))));
    }
  }
}

const Run PAGES[] = {fireside, snowGlobe, advent, pane, sleigh};
}  // namespace yule
