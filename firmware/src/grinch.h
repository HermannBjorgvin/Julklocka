// The Grinch: Dr. Seuss's story of the Grinch who stole Christmas, retold in this clock's own plain words (none of
// the book's verse), with pictures of segments and light between the sentences. Nine and a half minutes. Included by
// main.cpp inside namespace acts, after carol.h, whose storyteller it uses.
//
// What things are:
//   - The hill is the two tubes on the left, cold blue; the city is the six on the right. The Grinch is a tall
//     stooped figure in a sour green light, his dog a small shape beside him. Once he has made his coat his light is
//     red.
//   - His heart is in his own tube: a faint point that beats twice, slowly, in every picture of him. It beats once
//     aloud when Cindy Lou goes to bed. Its colour is rose, and nothing else is rose but her light and the song.
//   - Houses are faint outlines; people are upright strokes. While he robs, an ember still glows under each house he
//     has not come to, and it is black behind him.
//   - What he steals goes up and out of the top of its tube, and what he brings back comes down the same way. The
//     tree goes last and comes back first.
//   - On the hilltop: black. Then the song begins without a word from the narrator: one very small light, hers.
//     Its light climbs the hill, and when it reaches him his heart answers. The heart's light then grows from his
//     tube out over the city, as the green of his idea once did, and the tubes reach full brightness for the first
//     time.
//   - "This year it has to stop" comes back at the end as "No one can stop it", over the seconds left until
//     Christmas.
// The words use no K, V, W, X or Z (so nobody is a Who, and nothing hangs in a stocking), and M only in Christmas.
namespace grinch {
using namespace carol;
constexpr uint32_t SOUR = 0x70FF10, HEART = 0xFF3078, COAT = 0xFF0800, CAVE = 0x3858FF, PANE = 0xFF9A30,
                   PINK = 0xFF7090, FIR = 0x20FF30, FIRSTLIGHT = 0xFFB090;
constexpr uint8_t TOP = 0x01, BASE = 0x08, HIM = 0x31, DOG = 0x44, TREE = 0x77, SACK = 0x5C, SACK_UP = 0x63;
constexpr int TOWN = 2;  // the city's first tube
const uint8_t FOLK[DIGITS] = {0, UP_R | LOW_R, LOW_R, UP_R | LOW_R, LOW_L, UP_L | LOW_L, LOW_R, UP_L | LOW_L};

uint8_t house(int i) { return i & 1 ? 0x74 : 0x54; }  // every other one has a chimney
void town(int walls, int lights) {
  for (int i = TOWN; i < DIGITS; ++i) {
    if (walls) faint(i, house(i), walls);
    if (lights) led(i, dimmed(PANE, lights * (75 + int(25 * flutter(i + 400, 600))) / 100));
  }
}
float lubDub(int t, int period) {  // a heart's two beats, 0..1
  int ph = t % period;
  return max(pulse(ph, 110.0f), 0.7f * pulse(ph - 230, 110.0f));
}
// He, wherever he stands: the figure, his light, and in the same tube his heart, a faint point beating slowly.
void he(int at, int t, int b, uint32_t light, int share) {
  seg(at, HIM, b);
  led(at, dimmed(light, share));
  if (b > 20) faint(at, SEG_DP, 40 + int(50 * lubDub(t, 1500)));
}

// the lights the narrator stands in
void aloft(int green = 70) {  // up on the hill
  led(0, dimmed(SOUR, green));
  for (int i = 1; i < DIGITS; ++i) led(i, dimmed(CAVE, i == 1 ? 44 : 16));
}
void below(int lights) {  // in the city
  for (int i = 0; i < TOWN; ++i) led(i, dimmed(CAVE, 22));
  town(0, lights);
}
void thief(int share = 80) { led(0, dimmed(COAT, share)); }  // on the hill, in his coat
void robbing(int k) {  // he is in house k: an ember still glows under those he has not come to, and none behind him
  for (int i = TOWN; i < DIGITS; ++i) {
    if (i == k) led(i, dimmed(COAT, 95));
    else if (i > k) led(i, dimmed(FLAME, 26 + int(12 * flutter(i + 30, 500))));
  }
}
void atTree(int k = 4) {  // in the house with the tree: he at 4, the tree at 5
  robbing(k);
  fxLed[5] = dimmed(FIR, 70);
}
void beyondTree() {  // in a picture at the tree: the embers still glow in the houses he has not come to
  robbing(4);
  fxLed[4] = fxLed[5] = 0;  // his light and the tree's are the picture's own
}
void talk(int who) {  // the two of them at the tree; who speaks has the light: 0 she, 1 he, 2 both
  atTree();
  fxLed[4] = dimmed(COAT, who == 0 ? 45 : 115);
  led(3, dimmed(PINK, who == 1 ? 55 : 150));
}
void sung(int share) {  // the song's light, where the people are
  for (int i = TOWN; i < DIGITS; ++i) led(i, dimmed(HEART, share * (70 + int(30 * flutter(i + 80, 450))) / 100));
}

// His heart, size 0..3: its light, from his tube out over the city, beating. figure: he himself with the point of it
// (the point bright, he faint, until it is whole); at size 3 the people stand in its light.
void heart(int t, int size, int strength, int period, bool figure = true) {
  static const float REACH[4] = {0.7f, 2.4f, 4.6f, 12.0f};
  float e = lubDub(t, period);
  for (int i = 0; i < DIGITS; ++i) {
    float w = 1.0f - i / REACH[size];
    if (w > 0) led(i, dimmed(HEART, int(strength * w * (0.25f + 0.75f * e))));
  }
  if (!figure) return;
  int b = strength * (45 + int(55 * e)) / 100;
  seg(0, SEG_DP, b);
  if (size < 3) { faint(0, HIM, 60 + size * 22); return; }
  seg(0, HIM, b);
  for (int i = TOWN; i < DIGITS; ++i) seg(i, FOLK[i], b * 4 / 5);
}

// ---- pictures
void hill(int t, int len, bool) {  // he, his dog, and the city below
  int v = swell(t, len, 500, 500);
  he(0, t, 150 * v / 255, SOUR, 120 * v / 255);
  seg(1, DOG, 105 * v / 255);
  led(1, dimmed(CAVE, 44 * v / 255));
  town(60 * v / 255, 115 * v / 255);
}
void tooLittle(int t, int len, bool) {  // alone in the dark with it
  int v = swell(t, len, 500, 500);
  heart(t, 0, 80 * v / 255, 1500);
}
void din(int t, int len, bool) {  // the city's noise, as he hears it: everything at once. He shudders.
  int v = swell(t, len, 300, 400);
  uint32_t n = millis();
  for (int i = TOWN; i < DIGITS; ++i) {
    uint32_t h = hash(n / 90, i);
    seg(i, (h & 1 ? SEG_G : 0) | (h & 2 ? TOP : 0) | (h & 4 ? UP_L | UP_R : 0) | (h & 8 ? SEG_DP : 0) | BASE,
        (110 + int(h >> 8 & 63)) * v / 255);
    led(i, dimmed(hueColour((h >> 4) % 360), 200 * v / 255));
  }
  he(0, t, (60 + int(hash(n / 50, 99) % 80)) * v / 255, SOUR, 110 * v / 255);
}
void idea(int t, int, bool) {  // dark; then it strikes him, and the green of it runs out over the city
  if (t < 500) return;
  float e = pulse(t - 500, 550.0f);
  he(0, t, 90 + int(110 * e), SOUR, 110 + int(145 * e));
  for (int i = 1; i < DIGITS; ++i) led(i, dimmed(SOUR, int(170 * e * max(0.0f, 1.0f - i / 6.0f))));
}
void coat(int t, int len, bool) {  // his light turns from green to red; the dog gets its branch
  int v = swell(t, len, 300, 400);
  he(0, t, 150 * v / 255, blend(SOUR, COAT, (t - 500) * 255 / 1400), 150 * v / 255);
  seg(1, DOG | (t > 2300 ? UP_R : 0), 115 * v / 255);
  led(1, dimmed(CAVE, 44 * v / 255));
  led(1, dimmed(0xFFD060, int(200 * pulse(t - 2300, 250.0f))));
}
// The sleigh: a bar with a light under it and a fainter one behind, at the height the ground has there (the top of
// the hill, the slope, the city). at: its tube, 0..7.
void sleighAt(int at, int b, uint32_t light = COAT) {
  auto level = [](int i) -> uint8_t { return i < 2 ? TOP : i < 4 ? SEG_G : BASE; };
  if (at < 0 || at >= DIGITS) return;
  seg(at, level(at), b);
  fxLed[at] = dimmed(light, 220);
  if (at > 0) { faint(at - 1, level(at - 1), b / 3); led(at - 1, dimmed(light, 70)); }
}
void descent(int t, int len, bool) {  // down to the sleeping city
  town(48, 0);
  robbing(1);
  sleighAt(t * 9 / len, 170);
}
void hung(int t, int, bool) {  // what hangs by every fire goes up, one after the other; the embers stay
  robbing(2);
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - 600 - (i - TOWN) * 380;
    if (x < 0) seg(i, FESTOON, 130);
    else if (x < 140) seg(i, 0x23, 130);
    else if (x < 280) seg(i, TOP, 130);
  }
}
void loot(int t, int, bool) {  // the parcels, from the far end back, faster now
  robbing(3);
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - 500 - (DIGITS - 1 - i) * 300;
    if (x < 0) seg(i, SACK | (i & 1 ? 0 : SEG_DP), 130);
    else if (x < 110) seg(i, SACK_UP, 130);
    else if (x < 220) seg(i, TOP, 130);
  }
}
void crust(int t, int, bool) {  // one crust left in the house he is in; his light comes down on it, and it is gone
  town(40, 0);
  robbing(3);
  if (t < 1500) seg(3, SEG_DP, 95);
  if (t > 800) fxLed[3] = dimmed(COAT, t < 1500 ? 95 + (t - 800) * 100 / 700 : mix(195, 95, t - 1500, 500));
}
void cindy(int t, int len, bool) {  // caught at the tree: behind him, a very small light
  int v = swell(t, len, 500, 300), she = swell(t - 900, len, 500, 0) * v / 255;
  beyondTree();
  seg(5, TREE, 120 * v / 255);
  led(5, dimmed(FIR, 80 * v / 255));
  he(4, t, 140 * v / 255, COAT, 130 * v / 255);
  if (t > 900) { seg(3, SEG_DP, 170 * she / 255); led(3, dimmed(PINK, 150 * she / 255)); }
}
void toBed(int t, int len, bool) {  // she goes, into the dark he has left; and as her light goes out, his heart beats once, aloud
  constexpr int T_BEAT = 1900;
  int at = 3 - min(1, t / 600), v = mix(255, 0, t - 900, 800);
  float e = t < T_BEAT ? 0.0f : lubDub(t - T_BEAT, 100000);
  beyondTree();
  seg(4, HIM, 120);
  led(4, dimmed(COAT, 100));
  seg(5, TREE, 110);
  led(5, dimmed(FIR, 70));
  seg(at, SEG_DP, 160 * v / 255);
  led(at, dimmed(PINK, 140 * v / 255));
  if (e > 0.05f) { seg(4, SEG_DP, 120); fxLed[4] = blend(dimmed(COAT, 100), dimmed(HEART, 230), int(255 * e)); }
  else faint(4, SEG_DP, 46);
}
void treeGoes(int t, int, bool) {
  beyondTree();
  he(4, t, 140, COAT, 130);
  if (t < 500) seg(5, TREE, 120);
  else if (t < 800) seg(5, 0x23, 120);
  else if (t < 1100) seg(5, TOP, 120);
  led(5, dimmed(FIR, mix(80, 0, t - 300, 800)));
}
// House after house: the embers that are left (from the house the story has reached) go out along the row, and the
// houses fade after them, all of them.
void sweep(int t, int, bool) {
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - 400 - (i - TOWN) * 520;
    int walls = x < 0 ? 52 : mix(52, 0, x - 500, 1800);
    if (walls >= 7) faint(i, house(i), walls);
    if (i < 5) continue;
    if (x < 0) led(i, i == 5 ? dimmed(COAT, 95) : dimmed(FLAME, 26 + int(12 * flutter(i + 30, 500))));  // he is in 5
    else if (x < 300) fxLed[i] = dimmed(COAT, 150 * (300 - x) / 300);
  }
}
void climb(int t, int len, bool) {  // out of the black: the load, hauled back up the hill in jerks, as the sky pales
  int at = 7 - min(7, t / 430);
  wash(FIRSTLIGHT, mix(0, 36, t, len));
  sleighAt(at, 170);
  if (at < DIGITS - 1 && at > 0) seg(at, SACK_UP, 150);  // it is piled high
  if (at == 0) { he(0, t, 150, COAT, 220); seg(1, SACK_UP | UP_R, 150); led(1, dimmed(COAT, 60)); }
}
void listen(int t, int len, bool) {  // on the top, a hand to his ear. Nothing, for a long time; then not even he.
  int v = swell(t, len, 400, 1400);
  he(0, t, 105 * v / 255, COAT, 80 * v / 255);
  seg(1, SACK_UP, 70 * v / 255);
}
// The song. first: only its beginning, unannounced: one very small light comes out into the dark, in the place and
// the colour that were Cindy Lou's. Then the others come out round her, one after the other, and the song goes
// along them as light. No window is lit: the light is the song's, and it is the colour of his heart.
void song(int t, int len, bool first) {
  int v = swell(t, len, 0, first ? 0 : 700), she = first ? min(255, max(0, t - 600) * 255 / 900) : 255;
  seg(3, SEG_DP, 190 * she / 255 * v / 255);
  led(3, dimmed(PINK, (130 + int(50 * sinf(t / 270.0f))) * she / 255 * v / 255));
  if (first) return;
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - abs(i - 3) * 600;
    if (i == 3 || x < 0) continue;
    float w = 0.5f + 0.5f * sinf(2 * PI * (t / 1700.0f - i / 7.0f));
    int in = min(255, x * 255 / 900) * v / 255;
    seg(i, FOLK[i], (75 + int(95 * w)) * in / 255);
    led(i, dimmed(HEART, (45 + int(120 * w)) * in / 255));
  }
  he(0, t, 95 * v / 255, COAT, 60 * v / 255);
}
// He stands in the frost and does not move. The song's light comes up the hill: under the dog's tube, then under
// his; and when it is there, his heart answers it.
void ponder(int t, int len, bool) {
  constexpr int T_DOG = 1600, T_HIM = 3000;
  int v = swell(t, len, 400, 500);
  uint32_t n = millis();
  seg(0, HIM, 110 * v / 255);
  led(0, dimmed(COAT, mix(70, 0, t - T_HIM, 900) * v / 255));
  for (int i = 1; i < DIGITS; ++i) {
    if (hash(n / 750, i + 20) % 3 == 0) faint(i, girl::FALL_L[(n / 150 + i * 2) % 5], 62 * v / 255);
    if (i >= TOWN) led(i, dimmed(HEART, (40 + int(40 * flutter(i + 80, 450))) * v / 255));
  }
  led(1, dimmed(HEART, mix(0, 60, t - T_DOG, 900) * v / 255));
  if (t < T_HIM) { faint(0, SEG_DP, 46 * v / 255); return; }
  float e = lubDub(t - T_HIM, 1100);
  seg(0, SEG_DP, 110 * v / 255);
  led(0, dimmed(HEART, (60 + int(170 * e)) * v / 255));
}
void slip(int t, int, bool) {  // the load goes over the edge, bar by bar; he has it, and brings it up again
  static const uint8_t DOWN[5] = {SACK_UP, 0x54, SACK, BASE, BASE};
  int k = t < 1500 ? min(4, t / 300) : t < 1800 ? 4 : max(0, 4 - (t - 1800) / 380);
  seg(1, DOWN[k], 200);
  led(1, dimmed(COAT, 90));
  seg(0, HIM | SEG_DP, 215);
  led(0, dimmed(HEART, 120 + int(135 * lubDub(t, 560))));
}
void rideDown(int t, int, bool) {  // into the city with the horn going: his own din. Every window he passes lights up.
  int at = t / 300;
  for (int i = TOWN; i < DIGITS; ++i) {
    faint(i, house(i), 70);
    if (i < at) led(i, dimmed(PANE, 130 * (75 + int(25 * flutter(i + 400, 600))) / 100));
  }
  sleighAt(at, 200);
  if (at < DIGITS) fxLed[at] = dimmed(hueColour(hash(millis() / 90, 7) % 360), 255);
}
// First of all the tree, down the way it went. Behind him, the very small light; and his heart beats aloud again.
void treeBack(int t, int len, bool) {
  constexpr int T_SHE = 1700;
  int v = swell(t, len, 0, 500);
  float e = t < T_SHE + 400 ? 0.0f : lubDub(t - T_SHE - 400, 100000);
  seg(4, HIM | SEG_DP, 190 * v / 255);
  led(4, blend(dimmed(COAT, 140 * v / 255), dimmed(HEART, 240 * v / 255), int(255 * e)));
  if (t >= 500) seg(5, t < 800 ? TOP : t < 1100 ? 0x23 : TREE, 190 * v / 255);
  led(5, dimmed(FIR, mix(0, 150, t - 500, 900) * v / 255));
  if (t > T_SHE) { seg(3, SEG_DP, 200 * v / 255); led(3, dimmed(PINK, mix(0, 190, t - T_SHE, 500) * v / 255)); }
}
void givesBack(int t, int, bool) {  // it all comes down again, the way it went
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - 400 - (i - TOWN) * 340;
    if (x >= 0) seg(i, (x < 140 ? TOP : x < 280 ? 0x23 : FESTOON) | (x > 700 ? SEG_DP : 0), 200);
    if (x >= 0) led(i, blend(dimmed(0xFFE0A0, 255), hollyAt(i, 165), x * 255 / 350));
    else led(i, dimmed(PANE, 90));
  }
  he(0, t, 200, COAT, 150);
}
// All of them at one table: he at the head of it, his heart going; his dog beside him, and next to the dog a very
// small light.
void feast(int t, int len, bool) {
  int v = swell(t, len, 500, 700);
  float e = lubDub(t, 800);
  for (int i = 3; i < DIGITS; ++i) {
    seg(i, FOLK[i], (185 + int(40 * flutter(i + 30, 400))) * v / 255);
    led(i, hollyAt(i, 160 * v / 255));
  }
  seg(2, SEG_DP, 230 * v / 255);
  led(2, dimmed(PINK, 200 * v / 255));
  seg(1, DOG, 200 * v / 255);
  led(1, hollyAt(1, 120 * v / 255));
  seg(0, HIM | SEG_DP, 255 * v / 255);
  led(0, dimmed(HEART, (110 + int(145 * e)) * v / 255));
}
// The seconds left until Christmas, each one a beat of his heart: it beats as the number changes.
void ending(int t, int len, bool enter) {
  static uint8_t lastS;
  static int tickAt;
  if (enter) { lastS = ss; tickAt = -100000; }
  if (ss != lastS) { lastS = ss; tickAt = t; }
  counting(t, len, enter, christmasNow() ? -1 : secondsToChristmas(), HEART);
  if (t < len - 4000)
    for (int i = 0; i < DIGITS; ++i) led(i, dimmed(HEART, int(170 * lubDub(t - tickAt, 100000))));
}

#define SAY(text, peak, ...) {[](int t, int d, bool) { tell(t, d, text, peak); __VA_ARGS__; }, tellMs(text)}
const Scene SCENES[] = {
  {[](int t, int d, bool) { tell(t, d, "The Grinch that stole Christmas", 150); aloft(mix(0, 110, t, 2000)); },
   tellMs("The Grinch that stole Christmas")},
  SAY("after Dr Seuss", 120, aloft(90)),
  // the hill
  SAY("High on a cold hill north of a little city", 125, aloft(0)),
  SAY("in a den in the hill sits the Grinch", 130, aloft(mix(0, 90, t, 2000))),
  SAY("alone but for his dog", 125, aloft()),
  {hill, 3600},
  SAY("He is green he is sour", 130, aloft(130)),
  SAY("and his heart is far too little", 125, led(1, dimmed(CAVE, 44)), heart(t, 0, 70, 1500, false)),
  {tooLittle, 3200},
  SAY("In the city the people adore Christmas", 140, below(mix(40, 130, t, d))),
  SAY("The Grinch can not stand it", 130, aloft(110)),
  SAY("the bells the horns the singing", 140, below(130), glints(30)),
  {din, 3200},
  {dark, 500},
  SAY("Year after year he has endured it", 125, aloft()),
  SAY("This year it has to stop", 135, aloft(110)),
  SAY("Then he has an idea", 130, aloft(60)),
  {idea, 2300},
  SAY("a horrid idea", 150, aloft(170)),
  // the disguise
  SAY("He cuts a red coat and a red hat", 130, aloft(110)),
  {coat, 3400},
  SAY("and ties a branch on the head of his dog", 130, thief(110), led(1, dimmed(CAVE, 44))),
  SAY("It is no reindeer but it shall do", 130, thief(110), led(1, dimmed(CAVE, 44))),
  SAY("He loads old bags on a rattling sleigh", 130, thief(110), shiver(18)),
  SAY("and slides off to the sleeping city", 130, thief(110), robbing(1)),
  {descent, 2700},
  // the theft: the red light is in the house he is in
  SAY("Not a pane is lit", 110, robbing(1)),
  SAY("In each hearth a last coal", 110, robbing(1)),
  SAY("Up on the first roof and in by the flue", 115, robbing(2)),
  SAY("First the things hung by the fire", 115, robbing(2)),
  {hung, 3300},
  SAY("then the gifts the dolls the trains the toy horns", 115, robbing(3)),
  {loot, 3000},
  SAY("He strips the larder bare", 110, robbing(3)),
  SAY("the pudding the roast the last tin of beans", 110, robbing(3)),
  SAY("Not a single crust is left", 105, robbing(3)),
  {crust, 2400},
  SAY("Last of all the tree", 115, atTree()),
  SAY("A tiny sound behind the thief", 110, atTree(), led(3, dimmed(PINK, mix(0, 90, t - 2500, 1500)))),
  SAY("It is little Cindy Lou", 135, talk(0)),
  {cindy, 3400},
  SAY("Santa she says is that not our tree", 140, talk(0)),
  SAY("The old liar is fast", 120, talk(1)),
  SAY("A light on it is out dear child", 135, talk(1)),
  SAY("I shall repair it up north and bring it right again", 135, talk(1)),
  SAY("He pats her head fills her cup and sends her to bed", 130, talk(2)),
  {toBed, 3400},
  SAY("Then up the flue goes the tree", 115, atTree()),
  {treeGoes, 1700},
  SAY("In the hearth only cold ashes", 105, robbing(5)),
  SAY("House after house he does it again", 110, robbing(5)),
  {sweep, 5200},
  {dark, 2200},
  // the top of the hill
  {climb, 3700},
  SAY("Up here he shall tip it all off the cliff", 125, thief(110), wash(FIRSTLIGHT, 30)),
  SAY("First he listens", 115, thief(90)),
  SAY("Soon they shall all cry and he can gloat", 125, thief(120)),
  {listen, 4800},
  {dark, 900},
  {[](int t, int d, bool) { song(t, d, true); }, 3200},
  SAY("It is not crying", 125, led(3, dimmed(PINK, 150))),
  SAY("It is singing", 150, sung(mix(40, 110, t, d))),
  {[](int t, int d, bool) { song(t, d, false); }, 7200},
  SAY("All of the people hand in hand", 150, sung(110)),
  SAY("No gifts no feast no tree and still they sing", 150, sung(110)),
  SAY("He has not stopped Christmas", 135, thief(90), sung(70)),
  SAY("For hours the Grinch stands in the frost pondering", 125, thief(70), sung(50)),
  {ponder, 5600},
  SAY("His heart that is far too little", 150, heart(t, 0, 130, 1000, false), led(1, dimmed(HEART, 60)), sung(40)),
  {[](int t, int, bool) { heart(t, 0, 150, 1000); }, 1900},
  SAY("gets bigger", 170, heart(t, 1, 150, 900, false)),
  {[](int t, int, bool) { heart(t, 1, 175, 900); }, 1900},
  SAY("and bigger", 190, heart(t, 2, 180, 800, false)),
  {[](int t, int, bool) { heart(t, 2, 200, 800); }, 1900},
  SAY("thrice as big", 255, heart(t, 3, 220, 700, false)),
  {[](int t, int, bool) { heart(t, 3, 255, 700); }, 4600},
  SAY("The sleigh is slipping off the ledge", 200, led(0, dimmed(HEART, 150)), led(1, dimmed(COAT, mix(60, 200, t, d)))),
  {slip, 3900},
  // the return
  SAY("He rides into the city blasting a toy horn", 200, led(0, dimmed(HEART, 150)), below(60)),
  SAY("the loudest horn of all", 200, led(0, dimmed(hueColour(hash(millis() / 90, 7) % 360), 230)), below(60)),
  {rideDown, 3000},
  SAY("First of all the tree", 200, soft(PANE, 110), led(5, dimmed(FIR, 150))),
  {treeBack, 4400},
  SAY("right again as the old liar said", 200, soft(PANE, 110), led(3, dimmed(PINK, 190))),
  SAY("He brings it all in again", 200, soft(PANE, 130)),
  SAY("the toys the food the things hung by the fire", 200, holly(140)),
  {givesBack, 3600},
  SAY("They set a seat for the Grinch at the feast", 200, holly(150)),
  SAY("and it is he that slices the roast", 255, holly(165), glints(20)),
  {feast, 5500},
  SAY("the first slice for his dog", 255, holly(165), led(0, dimmed(HEART, 200))),
  {[](int t, int d, bool) {
     tell(t, d, christmasNow() ? "It is Christmas" : "Seconds until Christmas", 230);
     heart(t, 3, 150, 1000, false);
   }, tellMs("Seconds until Christmas")},
  SAY("No one can stop it", 255, heart(t, 3, 190, 1000, false)),
  {ending, 12000},
};
constexpr int N = sizeof SCENES / sizeof *SCENES;
}  // namespace grinch
