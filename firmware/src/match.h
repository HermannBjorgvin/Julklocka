// The Little Match Girl: Hans Christian Andersen's tale, almost all of it, told the way A Christmas Carol is (carol.h,
// whose narrator and tools it uses): sentences passing through the tubes, pictures of segments and light between
// them. Ten minutes; it ends on the seconds left of the old year. Included inside namespace acts, after carol.h.
//
// What carries the story:
//   - Cold and light. The street is dim and frost-blue, colder after every match. A match is the only warm thing in
//     it: the two middle lights are its flame, and whatever stands on the tubes while it burns is seen by its light,
//     bright in the middle, dim towards the ends, unsteady. As a match burns down its light draws in to the middle
//     and what she sees goes with it.
//   - Each match is brighter than the one before. The tubes reach full brightness, and the lights turn white, only
//     when she lights the whole bundle: "brighter than day".
//   - She is a small upright stroke just left of the middle. The houses stand on both sides with warm windows; the
//     corner between them, where she sits, is the one place without a light. Her grandmother is a tall stroke
//     beside her. At the end both stand in the upper half of their tubes.
//   - Snow falls down through the segments. The candles of the Christmas tree rise up through them the same way
//     and stay at the top as stars, and one falls back across the whole display.
//   - "rItSCH" is Andersen's own word for a match being struck.
// The sentences use no K, V, W, X or Z, so there is no "snow", "warm", "wall", "window", "dark" or "strike" in them,
// and the grandmother is Granny; M comes only in "match" and "Christmas".

namespace girl {
using namespace carol;
constexpr int HER = 3, BESIDE = 4;  // her tube, and the one her match and her grandmother stand in
constexpr uint8_t HOUSE = 0x37, TALL_R = UP_R | LOW_R, TALL_L = UP_L | LOW_L;
constexpr uint32_t WINDOW = 0xFF9A30, CLOTH = 0xFFF0E0, STAR = 0xC0D8FF, GLORY = 0xFFF2DC, DAWN = 0xFFB090;
const uint8_t FALL_L[5] = {0x01, 0x20, 0x40, 0x10, 0x08}, FALL_R[5] = {0x01, 0x02, 0x40, 0x04, 0x08};  // down a tube

// ---- the cold
// The street while the narrator speaks: frost-blue under every tube, and now and then a flake in a decimal point.
void cold(int share, bool flake = true) {
  for (int i = 0; i < DIGITS; ++i) {
    led(i, dimmed(FROST, share * (70 + int(30 * flutter(i + 40, 900))) / 100));
    if (flake && hash(millis() / 450, i + 40) % 7 == 0) seg(i, SEG_DP, 70);
  }
}
// Snow: a flake drifts down through a tube (the top, a side, the middle, the side again, the bottom), here and
// there. thick: how many of the tubes have one, in percent; none in tube skip.
void flakes(int b, int thick, int skip = -1) {
  uint32_t tick = millis() / 190;
  for (int i = 0; i < DIGITS; ++i) {
    uint32_t k = tick + hash(i, 5) % 23, r = hash(k / 7, i + 11);
    if (i == skip || k % 7 >= 5 || int(r % 100) >= thick) continue;
    seg(i, (r >> 8 & 1 ? FALL_L : FALL_R)[k % 7], b);
    led(i, dimmed(X_SNOW, b / 2));
  }
}
void windows(int share) {  // the light of the houses, under the three tubes at each end
  for (int i = 0; i < DIGITS; ++i)
    if (i != HER && i != BESIDE) led(i, dimmed(WINDOW, share * (60 + int(40 * flutter(i + 50, 700))) / 100));
}
// The street: three houses on each side with light in their windows; between them the corner, with none, and her
// in it. lights: how many houses on each side are lit, counted from the ends (0..3; a fraction is one coming on).
void street(int b, float lights, int she) {
  for (int i = 0; i < DIGITS; ++i) {
    if (i == HER || i == BESIDE) { led(i, dimmed(FROST, 20)); continue; }
    seg(i, HOUSE, b);
    float on = constrain(lights - fromEnd(i), 0.0f, 1.0f);
    led(i, dimmed(WINDOW, int(150 * on * (0.6f + 0.4f * flutter(i + 50, 700)))));
    led(i, dimmed(FROST, 14));
  }
  if (she) seg(HER, LOW_R, she);
}

// ---- part one: the street
// She comes along the street from the left, a small stroke, step by step through the falling snow, to the middle.
void walk(int t, int, bool) {
  static const int STEP[8] = {300, 800, 1250, 1800, 2200, 2900, 3300, 3800};  // not evenly: she is tired
  int p = -1;
  for (int at : STEP)
    if (t >= at) ++p;
  flakes(60, 35, p / 2);  // fainter than she is, and never in her tube: a flake on its way down looks like a stroke
  cold(26, false);
  if (p >= 0) seg(p / 2, p & 1 ? LOW_R : LOW_L, 165);
}
// Two coaches tear past, one each way, lamps lit, two wheels each; she is in the road between them.
void coaches(int t, int, bool) {
  cold(24, false);
  seg(HER, LOW_R, 115);
  for (int c = 0; c < 2; ++c) {
    int x = t - (c ? 1250 : 250);
    if (x < 0 || x > 620) continue;
    int rear = c ? DIGITS - x / 55 : x / 55 - 2;
    for (int i = rear; i <= rear + 1; ++i) {
      if (i < 0 || i >= DIGITS) continue;
      seg(i, 0x5C, 185);
      led(i, dimmed(0xFFC040, 200));
    }
  }
}
// People go by from both sides, tall strokes each with a lantern's light, and none of them stops.
void passersBy(int t, int, bool) {
  static const struct { int16_t start, pace; int8_t dir; } WHO[5] = {{200, 150, 1}, {700, 125, -1}, {1700, 170, 1},
                                                                    {2300, 135, -1}, {3100, 115, 1}};
  cold(26);
  seg(HER, LOW_R, 110);
  for (const auto &w : WHO) {
    int x = t - w.start, h = w.dir > 0 ? x / w.pace : 15 - x / w.pace;  // half tubes from the left
    if (x < 0 || h < 0 || h > 15) continue;
    seg(h / 2, h & 1 ? TALL_R : TALL_L, 150);
    led(h / 2, dimmed(WINDOW, 110));
  }
}

// ---- the matches
// "Ritsch!" The match is drawn across the stone: a white flare in the middle, the word in the light as it spreads.
void strike(int t, int len, int power) {
  burn(min(4.0f, t / 140.0f), 255);
  put("rItSCH", 1, mix(power + 30, power, t, 600) * swell(t, len, 0, 250) / 255);
  if (t < 90)
    for (int i = HER; i <= BESIDE; ++i) seg(i, tw[i] & 0x7F, power);
  byLight();
  for (int i = HER; i <= BESIDE; ++i) led(i, dimmed(0xFFFFFF, int(255 * pulse(t, 110.0f))));
}
// She holds it up: the small stroke, and beside it, higher, the flame. The houses stand at the edge of its light.
void holdsItUp(int t, int len, bool) {
  burn(4, 255 * swell(t, len, 0, 300) / 255);
  for (int i = 0; i < DIGITS; ++i)
    if (i != HER && i != BESIDE) seg(i, HOUSE, 150);
  seg(HER, LOW_R, 175);
  if (alight(BESIDE, 85)) seg(BESIDE, UP_L, 195);
  byLight();
}
// After a match: the street as it was, a little colder, and in her hand the burnt stub (the point beside her).
void stub(int t, int len, bool) {
  int v = swell(t, len, 500, 500);
  street(70 * v / 255, 0, 0);
  seg(HER, LOW_R | SEG_DP, 90 * v / 255);
}
// The second match: the house in front of her flickers and is not there; behind it, white light.
void houseClears(int t, int, bool) {
  burn(4, 255);
  seg(HER, LOW_R, 175);
  for (int i = 0; i < DIGITS; ++i) {
    if (i == HER || i == BESIDE) continue;
    int x = t - 300 - (away(i) - 1) * 500;  // from the middle outwards
    if (x < 450 && (x < 0 || hash(millis() / 50, i) % 3)) seg(i, HOUSE, 150);
    led(i, dimmed(CLOTH, int(constrain(x * 110 / 450, 0, 110) * shine(i))));
  }
  byLight(FLAME, false);
}
// The table, its white cloth along the whole display, and on it at the right the roast goose. It hops down and comes
// to her, hop by hop, until it stands beside her; and the match goes out.
void goose(int t, int len, bool) {
  constexpr int T_HOP = 1700, HOP = 620, T_OUT = 3900;
  bool out = t >= T_OUT;
  burn(out ? 4.0f * (len - t) / (len - T_OUT) : 4.0f, out ? mix(255, 110, t - T_OUT, len - T_OUT) : 255);
  int hops = constrain((t - T_HOP) / HOP, 0, 2), x = t < T_HOP || hops == 2 ? HOP : (t - T_HOP) % HOP;
  int at = 6 - hops;  // where it stands, or is hopping from
  for (int i = 0; i < DIGITS; ++i) {
    if (i != HER) seg(i, 0x08, 115);
    led(i, dimmed(CLOTH, int(105 * shine(i))));
  }
  seg(HER, LOW_R, 175);
  int bird = x < 140 ? at : at - 1;  // crouching where it stood, then in the air over the next tube, then down on it
  if (x >= HOP) bird = at;
  uint8_t shape = x < 140 ? 0x58 : x < 330 ? 0x43 : 0x5B;  // crouched, in the air, a 2: the goose
  seg(bird, shape, 170 + int(45 * pulse(x - 330, 120.0f)));
  led(bird, dimmed(0xE08A20, int(255 * shine(bird))));
  byLight(FLAME, false);
}
// The third match: the Christmas tree grows in three tiers and its star lights; baubles twinkle in the green; then
// its candles are lit, from the middle outwards, and every light is a flame.
void fir(int t, int len, bool) {
  constexpr int T_STAR = 1500, T_CANDLES = 2900;
  static const uint32_t BAUBLE[4] = {X_RED, X_GOLD, 0x2060FF, 0xFF30A0};
  burn(4, 255 * swell(t, len, 400, 0) / 255);
  for (int i = 0; i < DIGITS; ++i) {
    uint8_t sg = 0x08;
    if (t >= 450 && i >= 2 && i <= 5) sg |= SEG_G;
    if (t >= 900 && (i == 3 || i == 4)) sg |= 0x01;
    uint32_t h = hash(millis() / 320, i);
    uint32_t c = h % 3 == 0 ? BAUBLE[(h >> 4) % 4] : X_GREEN;
    int share = h % 3 == 0 ? 255 : 120, lit = constrain((t - T_CANDLES - away(i) * 220) * 255 / 400, 0, 255);
    if (lit > 128 && fromEnd(i) < 2 && alight(i, 70)) sg |= i < 4 ? UP_R : UP_L;  // a flame on the tip of each bough
    seg(i, sg, 185);
    c = blend(c, FLAME, lit * 4 / 5);
    share = share + (150 + int(105 * flutter(i)) - share) * lit / 255;
    led(i, dimmed(c, int(share * shine(i))));
  }
  if (t >= T_STAR) {  // the star: the points of the two middle tubes, gold
    float e = 0.45f + 0.55f * pulse((t - T_STAR) % 1400, 300.0f);
    for (int i = HER; i <= BESIDE; ++i) { f[i] |= SEG_DP; led(i, dimmed(0xFFE090, int(255 * e * shine(i)))); }
  }
  byLight(FLAME, false);
}
void lights(int share) {  // the tree's candles, when the tree is gone: a small gold light under every tube
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(FLAME, share * (55 + int(45 * flutter(i))) / 100));
}
void starry(int share) {  // starlight: cold, each twinkling for itself
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(STAR, share * (30 + int(70 * flutter(i + 160, 230))) / 100));
}
// The match is out but the candles are not: their lights rise through the tubes the way the snow fell, each in its
// own time, and stay at the top. They are the stars.
void lightsRise(int t, int, bool) {
  for (int i = 0; i < DIGITS; ++i) {
    int x = t - 300 - int(hash(i, 21) % 1500), stage = x < 0 ? 0 : min(4, x / 280);  // 0 at the bottom .. 4 at the top
    float twinkle = flutter(i + 160, 230);
    seg(i, (hash(i, 22) & 1 ? FALL_L : FALL_R)[4 - stage], stage < 4 ? 150 : 70 + int(60 * twinkle));
    led(i, dimmed(blend(FLAME, STAR, (x - 500) / 4), stage < 4 ? 150 : 40 + int(70 * twinkle)));
  }
}
// The stars stand along the top. One falls, from the top right to the bottom left across the whole display, with
// a tail of fire and of light.
void starFalls(int t, int len, bool) {
  static const Cell PATH[9] = {{7, 0x01}, {6, 0x01}, {5, UP_R}, {5, SEG_G}, {4, SEG_G}, {3, LOW_R}, {3, 0x08}, {2, 0x08}, {1, 0x08}};
  constexpr int T_FALL = 600, PACE = 75;
  int v = swell(t, len, 0, 500);
  for (int i = 0; i < DIGITS; ++i) seg(i, 0x01, (70 + int(60 * flutter(i + 160, 230))) * v / 255);
  starry(70 * v / 255);
  int head = (t - T_FALL) / PACE;
  for (int k = 0; k < 9; ++k) {
    int x = t - T_FALL - k * PACE;  // since the star reached this cell
    if (x < 0) break;
    if (head - k < 3) seg(PATH[k].tube, PATH[k].sg, 215);
    led(PATH[k].tube, dimmed(0xFFFFFF, int(235 * pulse(x, 260.0f))));
  }
}
// The fourth match: nothing but light, and in it her grandmother, a tall stroke beside the small one.
void granny(int t, int, bool) {
  burn(4, 255);
  seg(HER, LOW_R, 180);
  seg(BESIDE, TALL_L, 215 * swell(t - 500, 100000, 900, 0) / 255);
  byLight(SPIRIT);
}
// She lights the whole bundle. One flare after another runs out from the middle to both ends, each leaving a
// flame; the light turns from flame to white and climbs to the brightest the clock can show.
void blaze(int t, int len, bool) {
  static const int AT[4] = {150, 480, 760, 990};
  constexpr int T_WHITE = 1500;
  int k = constrain((t - T_WHITE) * 255 / (len - T_WHITE - 700), 0, 255);  // 0: flames .. 255: white, and full
  for (int i = 0; i < DIGITS; ++i) {
    int x = t - AT[away(i)];
    float fl = 0.7f + 0.3f * flutter(i, 90);
    int b = mix(int(190 * fl), 255, k, 255);
    if (i == HER) seg(i, LOW_R, b);
    if (i == BESIDE) seg(i, TALL_L, b);
    if (x < 0) continue;
    if (away(i) > 0 && (k > 200 || alight(i, 85))) seg(i, i < 4 ? UP_R : UP_L, b);
    led(i, dimmed(blend(FLAME, 0xFFFFFF, k), mix(int(215 * fl), 255, k, 255)));
    led(i, dimmed(0xFFFFFF, int(255 * pulse(x, 120.0f))));
  }
}
void glory(int share) {  // the light they are in: white, a little gold, breathing
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(GLORY, share * (88 + int(12 * flutter(i + 200, 600))) / 100));
}
// She lifts her up: the small stroke grows to the height of the tall one and stands in the upper half beside it.
void lift(int t, int, bool) {
  seg(HER, t < 800 ? LOW_R : t < 1150 ? TALL_R : UP_R, 255);
  seg(BESIDE, TALL_L, 255);
  glory(210);
}
// And they rise: off the ground, to the top of their tubes, out of them. A wave of light goes out along the top
// from where they went; what is left is only light.
void ascend(int t, int len, bool) {
  constexpr int T_UP = 900, T_TOP = 1900, T_GONE = 2900;
  if (t < T_GONE) {
    seg(HER, t < T_TOP ? UP_R : 0x01, 255);
    seg(BESIDE, t < T_UP ? TALL_L : t < T_TOP ? UP_L : 0x01, 255);
  }
  for (int i = 0; i < DIGITS; ++i) {
    float e = pulse(t - T_GONE - away(i) * 160, 420.0f);
    if (e > 0.04f) seg(i, 0x01, int(255 * e));
    led(i, dimmed(GLORY, max(mix(210, 150, t - T_GONE, len - T_GONE), int(255 * e))));
  }
}

// ---- the morning
// The light of the morning under tube i: blue-grey, turning to a pale gold as the sun comes (0..255). The sun is low
// behind the corner where she sits, so the middle is warmer and stronger than the ends.
uint32_t dayLight(int i, int sun) {
  int near = DIGITS / 2 - 1 - away(i);  // 3 in the middle .. 0 at the ends
  return dimmed(blend(GRAVE, DAWN, min(255, sun + near * 30)), 34 + 60 * sun / 255 + near * 9);
}
void daybreak(int sun) {
  for (int i = 0; i < DIGITS; ++i) {
    led(i, dayLight(i, sun));
    if (hash(millis() / 450, i + 40) % 9 == 0) seg(i, SEG_DP, 70);
  }
}
// The light they went into goes out, and it is night: nothing but the stars she saw, high in the tubes. Then the
// day. A red light comes up in the middle and goes out to both ends, paling as it rises, and the houses stand out of
// the dark one after the other as it reaches them. The stars go out in it. It ends in the light of daybreak(DAWN_0).
constexpr int DAWN_0 = 90;
void nightToDawn(int t, int len, bool) {
  constexpr int T_DARK = 1700, T_SUN = 3900, REACH = 500;  // the glory is gone; the first light; ms from tube to tube
  if (t < T_DARK) { glory(mix(170, 0, t, T_DARK)); return; }
  int stars = swell(t - T_DARK, 100000, 900, 0) * (255 - constrain((t - T_SUN) * 255 / 2200, 0, 255)) / 255;
  for (int i = 0; i < DIGITS; ++i) {
    float twinkle = flutter(i + 160, 230);
    if (hash(i, 23) % 3) seg(i, 0x01, (50 + int(60 * twinkle)) * stars / 255);
    led(i, dimmed(STAR, (12 + int(28 * twinkle)) * stars / 255));
    int x = t - T_SUN - away(i) * REACH;  // since the light reached this tube
    if (x < 0) continue;
    int up = constrain(x * 255 / 2700, 0, 255);  // 0: the first red .. 255: day
    uint32_t red = dimmed(blend(0xFF3010, DAWN, up), mix(0, 120, x, 600));
    led(i, blend(red, dayLight(i, DAWN_0), up * up / 255));
    if (i != HER && i != BESIDE) seg(i, HOUSE, 80 * constrain(x - 300, 0, 900) / 900);
  }
}
// She sits where she sat, the burnt matches as points beside her, a little red in the light under her. The sun
// comes up; people come from both sides and stand round her.
void morning(int t, int len, bool) {
  static const struct { int16_t start; int8_t from, to; } WHO[4] = {{1200, -1, 3}, {1900, -1, 5}, {1500, 16, 10}, {2300, 16, 12}};
  int v = swell(t, len, 700, 500);
  daybreak(mix(120, 255, t, 3200));
  seg(HER, LOW_R | SEG_DP, 95 * v / 255);
  seg(BESIDE, SEG_DP, 95 * v / 255);
  led(HER, dimmed(ROSE, 70 * v / 255));
  for (const auto &w : WHO) {
    int x = t - w.start, dir = w.to > w.from ? 1 : -1;
    if (x < 0) continue;
    int h = w.from + dir * min(abs(w.to - w.from), x / 170);  // half tubes from the left; they stop at their place
    if (h >= 0 && h <= 15) seg(h / 2, h & 1 ? TALL_R : TALL_L, 115 * v / 255);
  }
}
// What no one saw. The people stand where they stood, dim. Over the place where she sat the light of the last
// match comes back, and in it, high in the two middle tubes, the small stroke and the tall one.
void unseen(int t, int len, bool) {
  int v = swell(t, len, 600, 900), up = swell(t - 900, 100000, 1600, 0);
  for (int i = 0; i < DIGITS; ++i) {
    if (i == 1 || i == 2) seg(i, TALL_R, 60 * v / 255);
    if (i == 5 || i == 6) seg(i, TALL_L, 60 * v / 255);
    led(i, dimmed(blend(GRAVE, DAWN, 200), 70 * v / 255));
    led(i, dimmed(GLORY, int(255 * max(0.0f, 1.0f - away(i) / 2.4f)) * up / 255 * v / 255));
  }
  seg(HER, UP_R, 255 * up / 255 * v / 255);
  seg(BESIDE, UP_L, 255 * up / 255 * v / 255);
}

// The story, beat by beat (SAY: what the narrator says, how bright, and the light it stands in).
const Scene SCENES[] = {
  {[](int t, int d, bool) { flakes(110 * swell(t, d, 1200, 0) / 255, 55); cold(mix(0, 30, t, 1500), false); }, 3200},
  SAY("The Little Match Girl", 150, cold(30)),
  SAY("A tale by H C Andersen", 115, cold(30)),
  // the street
  SAY("It is bitter cold", 110, cold(30)),
  SAY("on the last night of the year", 110, cold(30)),
  SAY("A poor little girl goes along the street", 110, cold(30)),
  {walk, 4300},
  SAY("no hat on her head no shoes on her feet", 110, cold(30)),
  SAY("She lost her slippers running across the road", 110, cold(30)),
  {coaches, 2400},
  SAY("So her bare feet are red and blue", 110, cold(26), fxLed[HER] = dimmed(X_RED, 85), fxLed[BESIDE] = dimmed(0x2040FF, 95)),
  SAY("In her apron she carries matches", 110, cold(30)),
  SAY("No one has bought a single one all day", 110, cold(30)),
  {passersBy, 5600},
  SAY("She is hungry and so cold", 105, cold(28)),
  SAY("In all the houses lights are shining", 115, cold(22), windows(mix(0, 120, t, 2500))),
  {[](int t, int d, bool) { street(115 * swell(t, d, 900, 400) / 255, (t - 900) / 700.0f, 100 * swell(t, d, 900, 400) / 255); }, 4400},
  SAY("and the air is rich of roast goose", 110, cold(22), windows(120)),
  // the corner
  SAY("She sits in a corner by a house", 105, cold(24), windows(mix(120, 60, t, d))),
  SAY("She dares not go to her father", 105, cold(24), windows(60)),
  SAY("She has sold nothing and he shall beat her", 105, cold(24), windows(mix(60, 0, t, d))),
  {[](int t, int d, bool) { street(mix(105, 70, t, d) * swell(t, d, 600, 400) / 255, 3.0f - t / 800.0f, 95 * swell(t, d, 600, 400) / 255); }, 3600},
  // the first match
  SAY("Her hands are nearly dead of cold", 100, cold(20)),
  SAY("Oh one match could do her good", 105, cold(20)),
  SAY("She pulls one out", 105, cold(20)),
  {[](int t, int d, bool) { strike(t, d, 175); }, 1300},
  {holdsItUp, 3000},
  SAY("It burns bright as a candle in her hand", 180, burn(4, 255), byLight()),
  SAY("as if she sat by a great iron hearth", 180, burn(4, 255), byLight(blend(FLAME, 0xFF5008, t * 255 / d))),
  {[](int t, int d, bool) { burn(4, 255); hearth(swell(t, d, 700, 0), true, shine); }, 4300},
  SAY("She puts out her feet to heat those too", 180, burn(4.0f - 1.8f * t / d, 255), byLight(0xFF6010)),
  {[](int t, int d, bool) { burn(2.2f * (d - t) / d, mix(255, 90, t, d)); hearth(255, true, shine); }, 1700},
  SAY("The light goes out and the hearth is gone", 95, cold(18)),
  SAY("In her hand a burnt stub", 95, cold(18)),
  {stub, 2400},
  // the second
  SAY("She lights another", 100, cold(18)),
  {[](int t, int d, bool) { strike(t, d, 190); }, 1300},
  SAY("In its light the house turns clear as glass", 190, burn(4, 255), byLight()),
  {houseClears, 2600},
  SAY("A table is laid and on it a roast goose", 190, burn(4, 255), byLight(blend(FLAME, CLOTH, 130))),
  SAY("The goose hops off its dish and runs to her", 190, burn(4, 255), byLight(blend(FLAME, CLOTH, 130))),
  {goose, 5200},
  SAY("The light goes out on cold hard stone", 92, cold(15)),
  // the third
  SAY("She lights a third", 95, cold(15)),
  {[](int t, int d, bool) { strike(t, d, 200); }, 1300},
  SAY("She is sitting under a great Christmas tree", 195, burn(4, 255), byLight(blend(FLAME, X_GREEN, 110))),
  {fir, 5800},
  SAY("A thousand candles burn on its green boughs", 200, burn(4, 255), byLight()),
  SAY("She reaches out both hands", 200, burn(4.0f - 3.7f * t / d, mix(255, 140, t, d)), byLight()),
  SAY("The candles rise higher and higher", 90, lights(110)),
  {lightsRise, 4600},
  SAY("She sees they are the stars", 90, starry(70)),
  SAY("One falls and trails a long line of fire", 90, starry(70)),
  {starFalls, 2600},
  SAY("A soul is dying says the little girl", 95, starry(60)),
  SAY("Old Granny the only one good to her", 95, starry(55)),
  SAY("had said a star falls as a soul rises to God", 95, starry(55)),
  // the fourth, and all the rest
  SAY("She lights a fourth", 95, cold(12)),
  {[](int t, int d, bool) { strike(t, d, 210); }, 1300},
  SAY("All is light and in the light stands old Granny", 210, burn(4, 255), byLight(SPIRIT)),
  {granny, 3800},
  SAY("so bright so gentle so blessed", 210, burn(4, 255), byLight(SPIRIT)),
  {[](int t, int d, bool) { card(t, d, "GrAnnY", 215, -1, 150, 300); burn(4, 255); byLight(SPIRIT); }, 1500},
  SAY("Oh stay do not go as the light goes", 210, burn(4.0f - 0.6f * t / d, 255), byLight(SPIRIT)),
  SAY("as the hearth as the goose as the great tree", 205, burn(3.4f - 0.8f * t / d, 255), byLight(SPIRIT)),
  SAY("She lights all the rest to hold Granny fast", 200, burn(2.6f - 1.0f * t / d, mix(255, 200, t, d)), byLight(SPIRIT)),
  {blaze, 4200},
  SAY("It is brighter than day", 255, glory(mix(255, 200, t, 1500))),
  SAY("Granny is so tall and so beautiful", 255, glory(200)),
  SAY("She lifts the little girl up", 255, glory(200)),
  {lift, 2200},
  SAY("and in light and joy both fly high so high", 255, glory(210)),
  {ascend, 5000},
  SAY("to a place of no cold no hunger no fear", 255, glory(mix(150, 170, t, d))),
  SAY("They are at God's side", 255, glory(170)),
  // the morning
  {nightToDawn, 8600},
  SAY("But in the corner by the house at sunrise", 110, daybreak(DAWN_0)),
  SAY("sits the little girl her face rosy and full of joy", 110, daybreak(105)),
  SAY("dead of cold on the last night of the old year", 105, daybreak(120)),
  {morning, 5600},
  SAY("The first sun of the year rises on her", 115, daybreak(200)),
  SAY("She tried to heat herself people said", 115, daybreak(220)),
  SAY("No one could guess the beautiful things she had seen", 120, daybreak(235)),
  SAY("nor the glory she had gone into at Granny's side", mix(125, 170, t, d), daybreak(255), glory(mix(0, 70, t, d))),
  SAY("into the joy of a fresh year", mix(170, 225, t, d), glory(mix(70, 130, t, d))),
  {unseen, 6000},
  // and what is left of the old year
  SAY("Seconds left of the old year", 150, cold(30)),
  {[](int t, int d, bool enter) { counting(t, d, enter, secondsToNewYear(), FROST); }, 12000},
};
#undef SAY
constexpr int N = sizeof SCENES / sizeof *SCENES;
}  // namespace girl
