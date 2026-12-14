// The shows on a PC: the firmware itself (../src/main.cpp) built against the stubs in stubs/, its clock stepped by
// hand. Prints what the tubes and the lights would show: one line per step, tab separated:
//   ms   8 x segments (hex)   8 x tube brightness share (hex)   8 x light (hex RRGGBB, FF = the lights' cap)
//        8 x the fainter set of segments (hex)   8 x its brightness share (hex)
// usage: sim [carol|match|grinch|nut|christmas|grand|ceremony] [step ms, default 20]      (sheet.py turns the output into pictures)
//        sim [fireside|snowglobe|advent|pane|sleigh] [step ms] [seconds] [start second] [day of December] [pokes]
//        sim ui < SCRIPT    the whole clock, buttons and all: setup() and loop() run against a pretended RTC, a
//                           settings store, three buttons and the serial port. One command a line (see ui() below);
//                           prints what the tubes say as text. For trying the pages and setting the clock.
//        sim tz             every zone's offset from UTC at the start of 2026 and each change in twelve years, for
//                           checking the clock's zone rules against the tz database (tools/check_tz.py)
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
uint32_t simMs = 0;
SerialStub Serial;
TwoWire Wire;
std::map<std::string, std::string> simPrefs;
bool simPressed[32];
int64_t simRtcSeconds = 851'472'000;  // 2026-12-25 00:00:00, until a script says otherwise
uint32_t simRtcAt = 0;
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

// ---- sim tz
// "Region/City offset-in-minutes" (the zone's name in the tz database) for the first second of 2026 (UTC), then "  yyyy-mm-dd hh:mm offset" for every change
// (UTC, found to the quarter hour: no zone changes at any other time).
static void zones() {
  for (int z = 0; z < tz::ZONES; ++z) {
    DateTime u{2026, 1, 1, 0, 0, 0};
    int32_t off = tz::offset(z, u);
    printf("%s %d\n", tz::ZONE[z].name, off / 60);
    for (int q = 0; q < 12 * 366 * 96; ++q, u = plusSeconds(u, 900)) {
      int32_t o = tz::offset(z, u);
      if (o != off) printf("  %04d-%02d-%02d %02d:%02d %d\n", u.y, u.mo, u.d, u.h, u.mi, o / 60);
      off = o;
      DateTime back = toUtc(toLocal(u, z), z);  // there and back again must be the same moment
      if (secondsBetween(u, back) != 0 && tz::offset(z, back) == o) printf("  %04d-%02d-%02d %02d:%02d does not come back\n", u.y, u.mo, u.d, u.h, u.mi);
    }
  }
}

// ---- sim ui
// What a tube shows, as a character: a digit or letter with those segments, "_" for dark, "#" for anything else.
static char shownChar(uint8_t v) {
  v &= 0x7F;
  if (!v) return '_';
  if (v == SEG_G) return '-';
  for (int d = 0; d < 10; ++d) if (FONT[d] == v) return '0' + d;
  for (const char *c = "AbCcdEFGHhIiJLnOoPqrtUuYKMW"; *c; ++c) if (SEG7_ASCII[*c - 32] == v) return *c;
  return '#';
}
static std::string shownText() {
  std::string t;
  for (int i = 0; i < DIGITS; ++i) { t += shownChar(frame[i]); if (frame[i] & SEG_DP) t += '.'; }
  return t;
}
// the light under tube i as updateLeds() works it out, FF = the lights' cap (LED_CAP)
static uint32_t shownLight(int i, uint32_t now) {
  uint32_t c = glow[i], n = ledN;
  if (mode != Mode::Run) { c = (setFirst < 0 || i == setFirst || i == setFirst + 1) && ((now / 250) & 1) == 0 ? 0x0040FF : 0; n = LED_FX; }
  else if (fxLedOn) { c = fxLed[i]; n = LED_CAP; }
  else if (page == Page::LightShow) { c = hueColour((now / 8 + i * 45) % 360); n = LED_FX; }
  return tubesOn ? dimmed(c, 255 * n * n / (LED_CAP * LED_CAP)) : 0;
}
static void pass() { loop(); ++simMs; }  // one pass of the firmware's loop takes a millisecond, as on the clock
static void run(uint32_t ms) { for (uint32_t end = simMs + ms; simMs != end;) pass(); }
static void said() {  // what the clock printed on its serial port since the last time
  if (!Serial.out.empty()) printf("%s", Serial.out.c_str());
  Serial.out.clear();
}
// The script, one command a line:
//   pref KEY N           a saved setting (one byte), put in before the clock starts: "pref zone 1"
//   prefs KEY TEXT       the same for a text: "prefs tz Europe/Stockholm"
//   rtc yyyy-mm-dd hh:mm:ss   what the RTC holds (before or after boot)
//   boot                 power on: setup()
//   > LINE               LINE typed on the serial port; the clock's answer is printed
//   key set|up|down MS   that button held for MS milliseconds
//   run MS               let MS milliseconds pass
//   show                 print the tubes as text, with the time in ms since the script began
//   watch MS             let MS milliseconds pass and print the tubes each time they change
//   frames MS            let MS milliseconds pass and print a line every 40 ms in the format of the shows (above),
//                        the lights as they would look (the glow, the rainbow and the blue of set mode included)
//   # ...                a comment, printed as it stands
static int ui() {
  const uint32_t start = 5000;
  simMs = start;
  char line[256];
  auto stamp = [&] { printf("%8.2f  %s\n", (simMs - start) / 1000.0, shownText().c_str()); };
  while (fgets(line, sizeof line, stdin)) {
    line[strcspn(line, "\r\n")] = 0;
    char a[64], b[128];
    int n, y, mo, d, h, mi, sec;
    if (line[0] == '#' || !line[0]) { printf("%s\n", line); continue; }
    if (sscanf(line, "pref %63s %d", a, &n) == 2) { uint8_t v = n; simPrefs[a] = std::string((const char *)&v, 1); }
    else if (sscanf(line, "prefs %63s %127s", a, b) == 2) simPrefs[a] = b;
    else if (sscanf(line, "rtc %d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &sec) == 6) {
      simRtcSeconds = TwoWire::days(y, mo, d) * 86400 + h * 3600 + mi * 60 + sec;
      simRtcAt = simMs;
    }
    else if (!strcmp(line, "boot")) { setup(); said(); }
    else if (line[0] == '>') { Serial.in += line + (line[1] == ' ' ? 2 : 1); Serial.in += '\n'; run(30); said(); }
    else if (sscanf(line, "key %63s %d", a, &n) == 2) {
      int p = !strcmp(a, "set") ? pin::SET : !strcmp(a, "up") ? pin::UP : pin::DOWN;
      simPressed[p] = true; run(n); simPressed[p] = false; run(40);
    }
    else if (sscanf(line, "run %d", &n) == 1) run(n);
    else if (!strcmp(line, "show")) stamp();
    else if (sscanf(line, "watch %d", &n) == 1) {
      std::string last;
      for (uint32_t end = simMs + n; simMs != end;) {
        pass();
        if (std::string t = shownText(); t != last) { last = t; stamp(); }
      }
    }
    else if (sscanf(line, "frames %d", &n) == 1) {
      for (uint32_t end = simMs + n; simMs != end;) {
        pass();
        if ((simMs - start) % 40) continue;
        printf("%u\t", unsigned(simMs - start));
        for (int i = 0; i < DIGITS; ++i) printf("%02X%c", frame[i], i < DIGITS - 1 ? ' ' : '\t');
        for (int i = 0; i < DIGITS; ++i) printf("%02X%c", tubesOn ? fxBright[i] : 0, i < DIGITS - 1 ? ' ' : '\t');
        for (int i = 0; i < DIGITS; ++i) printf("%06X%c", unsigned(shownLight(i, simMs)), i < DIGITS - 1 ? ' ' : '\t');
        for (int i = 0; i < DIGITS; ++i) printf("%02X%c", fxFaint[i], i < DIGITS - 1 ? ' ' : '\t');
        for (int i = 0; i < DIGITS; ++i) printf("%02X%c", fxFaintBright[i], i < DIGITS - 1 ? ' ' : '\n');
      }
    }
    else { fprintf(stderr, "sim ui: what is \"%s\"?\n", line); return 1; }
    said();
  }
  return 0;
}

int main(int argc, char **argv) {
  std::string which = argc > 1 ? argv[1] : "carol";
  int step = argc > 2 ? atoi(argv[2]) : 20;
  if (which == "tz") { zones(); return 0; }
  if (which == "ui") return ui();
  buildPaths();
  for (auto &c : glow) c = hueColour(ledHue);
  timeValid = true;
  zoneIx = max(tz::find("Atlantic/Reykjavik"), 0);  // as setup() has it on a clock that was never set: UTC, the day first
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
