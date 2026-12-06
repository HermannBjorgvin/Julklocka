// The Grinch: Dr. Seuss's story of the Grinch who stole Christmas, retold in this clock's own plain words (none of
// the book's verse), with pictures of segments and light between the sentences. Nine minutes. Included by main.cpp
// inside namespace acts, after carol.h, whose storyteller it uses.
//
// What things are:
//   - The hill is the two tubes on the left, cold blue; the town is the six on the right, warm. The Grinch is a
//     tall stooped figure in a sour green light, his dog a small shape beside him. Once he has made his coat his
//     light is red.
//   - Houses are faint outlines with a window of gold light under each; people are upright strokes.
//   - His heart is a red point in the middle that beats twice like a heart. It is shown three times: too small; then
//     growing, a point to a small ring to a ring to a ring two tubes wide; and at the feast, under him.
//   - What he steals goes up and out of the top of its tube, and what he brings back comes down the same way.
//   - The tubes stay below full brightness until the heart has grown.
// The words use no K, V, W, X or Z (so nobody is a Who, and nothing hangs in a stocking), and M only in Christmas.
namespace grinch {
using namespace carol;
constexpr uint32_t SOUR = 0x70FF10, HEART = 0xFF1028, COAT = 0xFF0800, CAVE = 0x3858FF, PANE = 0xFF9A30,
                   PINK = 0xFF7090, FIR = 0x20FF30, FIRSTLIGHT = 0xFFB090;
constexpr uint8_t TOP = 0x01, BASE = 0x08, HIM = 0x31, DOG = 0x44, TREE = 0x77, SACK = 0x5C, SACK_UP = 0x63;
constexpr int TOWN = 2;  // the town's first tube
const uint8_t FOLK[DIGITS] = {0, UP_R | LOW_R, LOW_R, UP_R | LOW_R, LOW_L, UP_L | LOW_L, LOW_R, UP_L | LOW_L};

uint8_t house(int i) { return i & 1 ? 0x74 : 0x54; }  // every other one has a chimney
void town(int walls, int lights) {
  for (int i = TOWN; i < DIGITS; ++i) {
    if (walls) faint(i, house(i), walls);
    if (lights) led(i, dimmed(PANE, lights * (75 + int(25 * flutter(i + 400, 600))) / 100));
  }
}
// the lights the narrator stands in
void aloft(int green = 70) {  // up on the hill
  led(0, dimmed(SOUR, green));
  for (int i = 1; i < DIGITS; ++i) led(i, dimmed(CAVE, i == 1 ? 44 : 16));
}
void below(int lights) {  // in the town
  for (int i = 0; i < TOWN; ++i) led(i, dimmed(CAVE, 22));
  town(0, lights);
}
void thief(int share = 80) { led(0, dimmed(COAT, share)); }  // about in the dark
void talk() { led(3, dimmed(COAT, 80)); led(4, dimmed(PINK, 110)); }

// His heart, size 0..3: a point, a small ring, a ring, a ring two tubes wide, and its light. shape = false: only the
// light, under the narrator's words.
void heart(int t, int size, int strength, int period, bool shape = true) {
  static const float WIDE[4] = {0.4f, 0.6f, 1.2f, 3.0f};
  int ph = t % period;
  float e = max(pulse(ph, 110.0f), 0.7f * pulse(ph - 230, 110.0f)), mid = size < 3 ? 3.0f : 3.5f;
  int b = strength * (35 + int(65 * e)) / 100;
  if (shape) {
    if (size == 0) seg(3, SEG_DP, b);
    else if (size == 1) seg(3, 0x5C, b);
    else if (size == 2) seg(3, 0x3F, b);
    else { seg(3, 0x39, b); seg(4, 0x0F, b); }
  }
  for (int i = 0; i < DIGITS; ++i) {
    float w = 1.0f - fabsf(i - mid) / WIDE[size];
    if (w > 0) led(i, dimmed(HEART, int(strength * w * (0.25f + 0.75f * e))));
  }
}

// ---- pictures
void hill(int t, int len, bool) {  // he, his dog, and the town below
  int v = swell(t, len, 500, 500);
  seg(0, HIM, 150 * v / 255);
  led(0, dimmed(SOUR, 120 * v / 255));
  seg(1, DOG, 105 * v / 255);
  led(1, dimmed(CAVE, 44 * v / 255));
  town(60 * v / 255, 115 * v / 255);
}
void din(int t, int len, bool) {  // the town's noise, as he hears it: everything at once. He shudders.
  int v = swell(t, len, 300, 400);
  uint32_t n = millis();
  for (int i = TOWN; i < DIGITS; ++i) {
    uint32_t h = hash(n / 90, i);
    seg(i, (h & 1 ? SEG_G : 0) | (h & 2 ? TOP : 0) | (h & 4 ? UP_L | UP_R : 0) | (h & 8 ? SEG_DP : 0) | BASE,
        (110 + int(h >> 8 & 63)) * v / 255);
    led(i, dimmed(hueColour((h >> 4) % 360), 200 * v / 255));
  }
  seg(0, HIM, (60 + int(hash(n / 50, 99) % 80)) * v / 255);
  led(0, dimmed(SOUR, 110 * v / 255));
}
void idea(int t, int, bool) {  // dark; then it strikes him, and the green of it runs out over the town
  if (t < 500) return;
  float e = pulse(t - 500, 550.0f);
  seg(0, HIM, 90 + int(110 * e));
  led(0, dimmed(SOUR, 110 + int(145 * e)));
  for (int i = 1; i < DIGITS; ++i) led(i, dimmed(SOUR, int(170 * e * max(0.0f, 1.0f - i / 6.0f))));
}
void coat(int t, int len, bool) {  // his light turns from green to red; the dog gets its horn
  int v = swell(t, len, 300, 400);
  seg(0, HIM, 150 * v / 255);
  led(0, dimmed(blend(SOUR, COAT, (t - 500) * 255 / 1400), 150 * v / 255));
  seg(1, DOG | (t > 2300 ? UP_R : 0), 115 * v / 255);
  led(1, dimmed(CAVE, 44 * v / 255));
  led(1, dimmed(0xFFD060, int(200 * pulse(t - 2300, 250.0f))));
}
// The sleigh: a bar with a red light under it and a fainter one behind, at the height the ground has there (the top
// of the hill, the slope, the town). at: its tube, 0..7.
void sleighAt(int at, int b, uint32_t light = COAT) {
  auto level = [](int i) -> uint8_t { return i < 2 ? TOP : i < 4 ? SEG_G : BASE; };
  if (at < 0 || at >= DIGITS) return;
  seg(at, level(at), b);
  fxLed[at] = dimmed(light, 220);
  int behind = at > 0 ? at - 1 : -1;
  if (behind >= 0) { faint(behind, level(behind), b / 3); led(behind, dimmed(light, 70)); }
}
void descent(int t, int len, bool) {  // down to the sleeping town
  town(48, 0);
  sleighAt(t * 9 / len, 170);
}
void hung(int t, int, bool) {  // what hangs by every fire: he comes along the row, and one after the other it goes up
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - 600 - (i - TOWN) * 380;  // since he got to it
    if (x < 0) { seg(i, FESTOON, 130); led(i, dimmed(FLAME, 45)); }
    else if (x < 140) seg(i, 0x23, 130);
    else if (x < 280) seg(i, TOP, 130);
    if (x >= -150 && x < 330) fxLed[i] = dimmed(COAT, 150);
  }
}
void loot(int t, int, bool) {  // the parcels, from the far end back
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - 500 - (DIGITS - 1 - i) * 420;
    if (x < 0) { seg(i, SACK | (i & 1 ? 0 : SEG_DP), 130); led(i, hollyAt(i, 60)); }
    else if (x < 150) seg(i, SACK_UP, 130);
    else if (x < 300) seg(i, TOP, 130);
    if (x >= -150 && x < 350) fxLed[i] = dimmed(COAT, 150);
  }
}
void crust(int t, int, bool) {  // one crust left in a dark house; a red light comes over it, and it is gone
  town(40, 0);
  if (t < 1500) seg(5, SEG_DP, 95);
  if (t > 800) led(5, dimmed(COAT, t < 1500 ? (t - 800) * 140 / 700 : mix(140, 0, t - 1500, 500)));
}
void cindy(int t, int len, bool) {  // caught at the tree: a very small light beside him
  int v = swell(t, len, 500, 300), she = swell(t - 900, len, 500, 0) * v / 255;
  seg(5, TREE, 120 * v / 255);
  led(5, dimmed(FIR, 80 * v / 255));
  seg(3, HIM, 140 * v / 255);
  led(3, dimmed(COAT, 130 * v / 255));
  if (t > 900) { seg(4, SEG_DP, 170 * she / 255); led(4, dimmed(PINK, 150 * she / 255)); }
}
void toBed(int t, int len, bool) {  // she goes; he waits
  int at = 4 + min(3, t / 450), v = mix(255, 0, t - 900, len - 1100);
  seg(3, HIM, 120);
  led(3, dimmed(COAT, 100));
  seg(5, TREE, 110);
  led(5, dimmed(FIR, 70));
  if (at != 5) seg(at, SEG_DP, 160 * v / 255);
  led(at, dimmed(PINK, 140 * v / 255));
}
void treeGoes(int t, int, bool) {
  seg(4, HIM, 140);
  led(4, dimmed(COAT, 130));
  if (t < 500) seg(5, TREE, 120);
  else if (t < 800) seg(5, 0x23, 120);
  else if (t < 1100) seg(5, TOP, 120);
  led(5, dimmed(FIR, mix(80, 0, t - 300, 800)));
}
void sweep(int t, int, bool) {  // house after house: their lights go out along the row, and the houses after them
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - 400 - (i - TOWN) * 520;
    int walls = x < 0 ? 52 : mix(52, 0, x - 500, 1800);
    if (walls >= 7) faint(i, house(i), walls);
    if (x < 0) led(i, hollyAt(i, 80));
    else if (x < 300) fxLed[i] = dimmed(COAT, 150 * (300 - x) / 300);
  }
}
void climb(int t, int len, bool) {  // the load, hauled back up the hill in jerks, as the sky begins to pale
  int at = 7 - min(7, t / 430);
  wash(FIRSTLIGHT, mix(0, 36, t, len));
  sleighAt(at, 170);
  if (at < DIGITS - 1 && at > 0) seg(at, SACK_UP, 150);  // it is piled high
  if (at == 0) { seg(0, HIM, 150); seg(1, SACK_UP, 150); led(1, dimmed(COAT, 60)); }
}
void listen(int t, int len, bool) {  // on the top, a hand to his ear. Nothing.
  int v = swell(t, len, 400, 300);
  seg(0, HIM, 105 * v / 255);
  led(0, dimmed(COAT, 80 * v / 255));
  seg(1, SACK_UP, 70 * v / 255);
}
// They come out one after the other and stand in a row, and the song goes along them as light: no window is lit,
// the glow is theirs.
void song(int t, int len, bool) {
  int v = swell(t, len, 0, 600);
  seg(0, HIM, 95 * v / 255);
  led(0, dimmed(COAT, 60 * v / 255));
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - 300 - (i < 4 ? 3 - i : i - 4) * 550;  // from the middle of the town outwards
    if (x < 0) continue;
    float w = 0.5f + 0.5f * sinf(2 * PI * (t / 1700.0f - i / 7.0f));
    int in = min(255, x * 255 / 600) * v / 255;
    seg(i, FOLK[i], (75 + int(95 * w)) * in / 255);
    led(i, dimmed(FLAME, (50 + int(125 * w)) * in / 255));
  }
}
void ponder(int t, int len, bool) {  // he stands in the frost and does not move
  int v = swell(t, len, 400, 400);
  uint32_t n = millis();
  seg(0, HIM, 110 * v / 255);
  led(0, dimmed(COAT, 70 * v / 255));
  for (int i = 1; i < DIGITS; ++i) {
    if (hash(n / 750, i + 20) % 3 == 0) faint(i, girl::FALL_L[(n / 150 + i * 2) % 5], 62 * v / 255);
    led(i, dimmed(FROST, 20 * v / 255));
  }
}
void slip(int t, int, bool) {  // the load goes over the edge, bar by bar; he has it, and brings it up again
  static const uint8_t DOWN[5] = {SACK_UP, 0x54, SACK, BASE, BASE};
  int k = t < 1500 ? min(4, t / 300) : t < 1800 ? 4 : max(0, 4 - (t - 1800) / 380);
  float e = pulse(t % 560, 130.0f);
  seg(1, DOWN[k], 215);
  led(1, dimmed(COAT, 90));
  seg(0, HIM, 255);
  led(0, dimmed(HEART, 120 + int(135 * e)));
}
void rideDown(int t, int len, bool) {  // into the town with his horn going; every window he passes lights up
  int at = t / 300;
  for (int i = TOWN; i < DIGITS; ++i) {
    faint(i, house(i), 70);
    if (i < at) led(i, dimmed(PANE, 130 * (75 + int(25 * flutter(i + 400, 600))) / 100));
  }
  sleighAt(at, 255);
  if (at < DIGITS && (t / 90 & 1)) fxLed[at] = dimmed(0xFFD060, 255);  // the horn
}
void givesBack(int t, int, bool) {  // it all comes down again, the way it went
  for (int i = TOWN; i < DIGITS; ++i) {
    int x = t - 400 - (i - TOWN) * 340;
    if (x >= 0) seg(i, (x < 140 ? TOP : x < 280 ? 0x23 : FESTOON) | (x > 700 ? SEG_DP : 0), 255);
    if (x >= 0) led(i, blend(dimmed(0xFFE0A0, 255), hollyAt(i, 165), x * 255 / 350));
    else led(i, dimmed(PANE, 90));
  }
  seg(0, HIM, 255);
  led(0, dimmed(COAT, 150));
}
void feast(int t, int len, bool) {  // all of them at one table, he at the head of it, his heart going
  int v = swell(t, len, 500, 700);
  float e = max(pulse(t % 800, 110.0f), 0.7f * pulse(t % 800 - 230, 110.0f));
  for (int i = 1; i < DIGITS; ++i) {
    seg(i, FOLK[i], (185 + int(40 * flutter(i + 30, 400))) * v / 255);
    led(i, hollyAt(i, 160 * v / 255));
  }
  seg(0, HIM, 255 * v / 255);
  led(0, dimmed(HEART, (110 + int(145 * e)) * v / 255));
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
  SAY("and his heart is far too little", 125, aloft(40), heart(t, 0, 60, 1300, false)),
  {[](int t, int, bool) { heart(t, 0, 70, 1300); }, 3000},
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
  SAY("He cuts a red coat and a red hat", 130, led(0, dimmed(blend(SOUR, COAT, t * 255 / d), 110)), led(1, dimmed(CAVE, 44))),
  {coat, 3400},
  SAY("and ties a horn on the head of his dog", 130, thief(110), led(1, dimmed(CAVE, 44))),
  SAY("It is no reindeer but it shall do", 130, thief(110), led(1, dimmed(CAVE, 44))),
  SAY("He loads old bags on a rattling sleigh", 130, thief(110), shiver(18)),
  SAY("and slides off to the sleeping city", 130, thief(110)),
  {descent, 2700},
  // the theft
  SAY("Not a light in the place", 110, thief(60)),
  SAY("Up on the first roof and in by the flue", 115, thief()),
  SAY("First the things hung by the fire", 115, thief(), led(4, dimmed(FLAME, 40)), led(5, dimmed(FLAME, 40))),
  {hung, 3300},
  SAY("then the gifts the dolls the trains the toy horns", 115, thief()),
  SAY("He stuffs it all in bags and up the flue", 115, thief()),
  {loot, 3400},
  SAY("He strips the larder bare", 110, thief()),
  SAY("the pudding the roast the last tin of beans", 110, thief()),
  SAY("Not a single crust is left", 105, thief(60)),
  {crust, 2400},
  SAY("Last of all the tree", 115, thief(), led(5, dimmed(FIR, 70))),
  SAY("A tiny sound behind the thief", 110, thief(40), led(4, dimmed(PINK, mix(0, 90, t - 2500, 1500)))),
  SAY("It is little Cindy Lou", 135, talk()),
  {cindy, 3400},
  SAY("Santa she says is that not our tree", 140, talk()),
  SAY("The old liar is fast", 120, talk()),
  SAY("A light on it is out dear child", 135, talk()),
  SAY("I shall repair it up north and bring it right again", 135, talk()),
  SAY("He pats her head fills her cup and sends her to bed", 130, talk()),
  {toBed, 2400},
  SAY("Then up the flue goes the tree", 115, thief(), led(5, dimmed(FIR, 70))),
  {treeGoes, 1700},
  SAY("In the hearth only cold ashes", 105, thief(50)),
  SAY("House after house he does it again", 110, thief()),
  {sweep, 5200},
  {dark, 2200},
  // the top of the hill
  SAY("At first light he hauls his load to the top of the hill", 120, thief(), wash(FIRSTLIGHT, mix(0, 22, t, d))),
  {climb, 3700},
  SAY("to tip it all off the cliff", 125, thief(110), wash(FIRSTLIGHT, 30)),
  SAY("First he listens", 115, thief(90)),
  SAY("Soon they shall all cry and he can gloat", 125, thief(120)),
  {listen, 3400},
  SAY("A sound rises out of the city", 120, thief(60), below(mix(0, 40, t, d))),
  SAY("It is not crying", 125, thief(60), below(40)),
  SAY("It is singing", 150, thief(40), soft(FLAME, mix(40, 110, t, d))),
  {song, 6000},
  SAY("All of the people hand in hand", 150, soft(FLAME, 110)),
  SAY("No gifts no feast no tree and still they sing", 150, soft(FLAME, 110)),
  SAY("He has not stopped Christmas", 135, thief(90), wash(FIRSTLIGHT, 30)),
  SAY("It is here in spite of all", 145, soft(FLAME, 90)),
  SAY("For hours the Grinch stands in the frost pondering", 125, thief(70), frost(26)),
  {ponder, 3000},
  SAY("Perhaps Christmas is not a thing one can steal", 140, thief(70), heart(t, 0, 80, 1200, false)),
  SAY("Perhaps it is in the people", 150, soft(FLAME, 70), heart(t, 0, 100, 1100, false)),
  SAY("And they say in that city that his little heart", 150, heart(t, 0, 120, 1000, false)),
  {[](int t, int, bool) { heart(t, 0, 140, 1000); }, 1800},
  SAY("got bigger", 170, heart(t, 1, 150, 900, false)),
  {[](int t, int, bool) { heart(t, 1, 170, 900); }, 1900},
  SAY("and bigger", 190, heart(t, 2, 180, 800, false)),
  {[](int t, int, bool) { heart(t, 2, 200, 800); }, 1900},
  SAY("thrice as big", 255, heart(t, 3, 220, 700, false)),
  {[](int t, int, bool) { heart(t, 3, 255, 700); }, 4200},
  SAY("The sleigh is slipping off the ledge", 220, led(0, dimmed(HEART, 150)), led(1, dimmed(COAT, mix(60, 200, t, d)))),
  {slip, 3900},
  SAY("but his heart is strong and he hauls it up again", 255, heart(t, 3, 200, 700, false)),
  // the return
  SAY("Then he rides into the city blasting his horn", 255, soft(X_GOLD, 120), glints(25)),
  {rideDown, 3000},
  SAY("He brings it all in again", 255, soft(PANE, 150)),
  SAY("the toys the food the tree", 255, holly(150)),
  {givesBack, 3600},
  SAY("They set a seat for the Grinch at the feast", 255, holly(150)),
  SAY("and it is he that slices the roast", 255, holly(165), glints(20)),
  {feast, 5500},
  {[](int t, int d, bool enter) { counting(t, d, enter, -1, HEART); }, 9000},  // the time, in the light of it
};
constexpr int N = sizeof SCENES / sizeof *SCENES;
}  // namespace grinch
