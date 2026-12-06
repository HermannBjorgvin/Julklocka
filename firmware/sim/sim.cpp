// The shows on a PC: the firmware itself (../src/main.cpp) built against the stubs in stubs/, its clock stepped by
// hand. Prints what the tubes and the lights would show: one line per step, tab separated:
//   ms   8 x segments (hex)   8 x tube brightness share (hex)   8 x light (hex RRGGBB, FF = the lights' cap)
// usage: sim [carol|match|christmas|grand|ceremony] [step ms, default 20]      (sheet.py turns the output into pictures)
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
uint32_t simMs = 0;
SerialStub Serial;
TwoWire Wire;
static uint32_t seed = 1;
long random(long n) {
  seed = seed * 1664525u + 1013904223u;
  return n > 0 ? long((seed >> 8) % uint32_t(n)) : 0;
}
void randomSeed(unsigned long s) { seed = s; }

#include "../src/main.cpp"

int main(int argc, char **argv) {
  std::string which = argc > 1 ? argv[1] : "carol";
  int step = argc > 2 ? atoi(argv[2]) : 20;
  const acts::Scene *sc = acts::carol::SCENES;
  int n = acts::carol::N;
  if (which == "match") { sc = acts::girl::SCENES; n = acts::girl::N; }
  if (which == "christmas") { sc = acts::XMAS; n = acts::N_XMAS; }
  if (which == "grand") { sc = acts::GRAND; n = sizeof acts::GRAND / sizeof *acts::GRAND; }
  if (which == "ceremony") { sc = acts::CEREMONY; n = sizeof acts::CEREMONY / sizeof *acts::CEREMONY; }
  buildPaths();
  for (auto &c : glow) c = hueColour(ledHue);
  timeValid = true;
  const uint32_t start = 5000;
  for (uint32_t now = start;; now += step) {
    simMs = now;
    hh = 20; mm = 14 + (now / 60000) % 40; ss = (now / 1000) % 60;
    locNow = {2026, 12, 6, int8_t(hh), int8_t(mm), int8_t(ss)};
    memset(fxBright, 255, sizeof fxBright);
    if (!acts::playScenes(now, sc, n)) break;
    printf("%u\t", unsigned(now - start));
    for (int i = 0; i < DIGITS; ++i) printf("%02X%c", frame[i], i < DIGITS - 1 ? ' ' : '\t');
    for (int i = 0; i < DIGITS; ++i) printf("%02X%c", fxBright[i], i < DIGITS - 1 ? ' ' : '\t');
    for (int i = 0; i < DIGITS; ++i) printf("%06X%c", unsigned(fxLed[i]), i < DIGITS - 1 ? ' ' : '\n');
  }
  int total = 0;
  for (int k = 0; k < n; ++k) total += sc[k].dur;
  fprintf(stderr, "%s: %d scenes, %d.%d s\n", which.c_str(), n, total / 1000, total % 1000 / 100);
}
