// The shows on a PC: the firmware itself (../src/main.cpp) built against the stubs in stubs/, its clock stepped by
// hand. Prints what the tubes and the lights would show: one line per step, tab separated:
//   ms   8 x segments (hex)   8 x tube brightness share (hex)   8 x light (hex RRGGBB, FF = the lights' cap)
//        8 x the fainter set of segments (hex)   8 x its brightness share (hex)
// usage: sim [carol|match|grinch|nut|christmas|grand|ceremony] [step ms, default 20]      (sheet.py turns the output into pictures)
//        sim [fireside|snowglobe|advent|pane|sleigh] [step ms] [seconds] [start second] [day of December] [pokes]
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

static void printFrame(uint32_t ms) {
  printf("%u\t", unsigned(ms));
  for (int i = 0; i < DIGITS; ++i) printf("%02X%c", frame[i], i < DIGITS - 1 ? ' ' : '\t');
  for (int i = 0; i < DIGITS; ++i) printf("%02X%c", fxBright[i], i < DIGITS - 1 ? ' ' : '\t');
  for (int i = 0; i < DIGITS; ++i) printf("%06X%c", unsigned(fxLed[i]), i < DIGITS - 1 ? ' ' : '\t');
  for (int i = 0; i < DIGITS; ++i) printf("%02X%c", fxFaint[i], i < DIGITS - 1 ? ' ' : '\t');
  for (int i = 0; i < DIGITS; ++i) printf("%02X%c", fxFaintBright[i], i < DIGITS - 1 ? ' ' : '\n');
}

int main(int argc, char **argv) {
  std::string which = argc > 1 ? argv[1] : "carol";
  int step = argc > 2 ? atoi(argv[2]) : 20;
  buildPaths();
  for (auto &c : glow) c = hueColour(ledHue);
  timeValid = true;
  filming = getenv("FILM") != nullptr;  // FILM=1: as on camera (the Match Girl's count is from Christmas Day)
  const uint32_t start = 5000;
  // the pages without an end: sim NAME [step ms] [seconds to run] [second of the minute to start at] [day of December]
  //                                    [pokes, as ms:+1,ms:-1,...]
  static const char *const AMBIENT[] = {"fireside", "snowglobe", "advent", "pane", "sleigh"};
  for (int k = 0; k < 5; ++k) {
    if (which != AMBIENT[k]) continue;
    int secs = argc > 3 ? atoi(argv[3]) : 60, from = argc > 4 ? atoi(argv[4]) : 0, day = argc > 5 ? atoi(argv[5]) : 6;
    std::string pokes = argc > 6 ? argv[6] : "";
    for (uint32_t now = start; now < start + secs * 1000u; now += step) {
      simMs = now;
      uint32_t clock = 20 * 3600 + 14 * 60 + from + (now - start) / 1000;
      hh = clock / 3600 % 24; mm = clock / 60 % 60; ss = clock % 60;
      locNow = {2026, 12, int8_t(day), int8_t(hh), int8_t(mm), int8_t(ss)};
      int poke = 0;
      for (size_t at = 0; at < pokes.size(); at = pokes.find(',', at) == std::string::npos ? pokes.size() : pokes.find(',', at) + 1) {
        int ms, dir;
        if (sscanf(pokes.c_str() + at, "%d:%d", &ms, &dir) == 2 && uint32_t(ms) >= now - start && uint32_t(ms) < now - start + step) poke = dir;
      }
      memset(fxBright, 255, sizeof fxBright);
      memset(fxFaint, 0, sizeof fxFaint);
      memset(fxFaintBright, 0, sizeof fxFaintBright);
      acts::ambient(now, acts::yule::PAGES[k], poke);
      printFrame(now - start);
    }
    return 0;
  }
  const acts::Scene *sc = acts::carol::SCENES;
  int n = acts::carol::N;
  if (which == "match") { sc = acts::girl::SCENES; n = acts::girl::N; }
  if (which == "grinch") { sc = acts::grinch::SCENES; n = acts::grinch::N; }
  if (which == "nut") { sc = acts::nut::SCENES; n = acts::nut::N; }
  if (which == "christmas") { sc = acts::XMAS; n = acts::N_XMAS; }
  if (which == "grand") { sc = acts::GRAND; n = sizeof acts::GRAND / sizeof *acts::GRAND; }
  if (which == "ceremony") { sc = acts::CEREMONY; n = sizeof acts::CEREMONY / sizeof *acts::CEREMONY; }
  for (uint32_t now = start;; now += step) {
    simMs = now;
    hh = 20; mm = 14 + (now / 60000) % 40; ss = (now / 1000) % 60;
    locNow = {2026, 12, 6, int8_t(hh), int8_t(mm), int8_t(ss)};
    memset(fxBright, 255, sizeof fxBright);
    memset(fxFaint, 0, sizeof fxFaint);
    memset(fxFaintBright, 0, sizeof fxFaintBright);
    if (!acts::playScenes(now, sc, n)) break;
    printFrame(now - start);
  }
  int total = 0;
  for (int k = 0; k < n; ++k) {
    if (getenv("SCENES")) fprintf(stderr, "%d %d %d\n", k, total, sc[k].dur);  // SCENES=1: where each scene begins
    total += sc[k].dur;
  }
  fprintf(stderr, "%s: %d scenes, %d.%d s\n", which.c_str(), n, total / 1000, total % 1000 / 100);
}
