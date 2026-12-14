// IV-3A eight-tube VFD clock, firmware v1 (no Wi-Fi). Shows HH-MM-SS; the dashes are the g segments of tubes 3 and 6.
//
// Hardware (see ../hardware): ESP32-C3-WROOM-02, HV5812 VFD driver behind 74AHCT1G125 5 V buffers (multiplexed:
// HVOUT2-9 = segments a..g, dp; HVOUT19..12 = grids of tubes 1..8), TPS61170 boost + charge-pump tripler (up to
// 70 V, the top of the IV-3A's 50-70 V pulsed-drive range; set by PWM on HV_EN, default 70 V),
// filament return switch FIL_EN, RX8130CE RTC with CR2032 backup on I2C. Brightness is the lit share of each
// digit's slot (BLANK), set per tube in half ticks, so effects can fade single tubes. A tube can also be loaded a
// second time within its slot, which gives it two brightnesses at once (ghost[]).
//
// Buttons (right-hand end, rear to front SET / UP / DOWN). A short press on SET steps through the pages:
//   faces (the one in use is saved and comes back at power-on)
//     time           "HOUrS", then HH-MM-SS. UP / DOWN move the clock one second forwards or back (drift trim)
//     datetime       "dAtE", then the time with the date shown for two seconds in every ten
//     countdown      "Seconds until Christmas 2026" passes through, then the seconds left count down for 20 s, repeat
//   setting
//     set time       "SEt tIME", then "And dAtE", turn about. UP or DOWN starts setting the clock, as holding SET
//                    does (below): zone, 12 or 24 hours, date, time. Back to the face after 30 s without a button
//   (The pages for tuning a clock are not on SET: tube brightness "b 9", tube supply "U 70.0", brightness of the
//   lights "L 15" and their hue "H 139" open with "P 3" to "P 6" over USB; UP / DOWN change them.)
//   effects
//     light show     a rainbow running along the lights, the clock keeps showing the time
//     sparkle        segments switching on and off at random
//     fireworks      a rocket runs along the tubes and bursts in segments and coloured light
//     wave           the time, with a wave of brightness travelling along the tubes
//     rain           drops falling through the segments, a blue splash under each
//     snake          a snake of segments: round the outside, zigzagging through the tubes, a figure of eight
//     slots          the time; every ten seconds the digits spin and lock in from the left
//     show           the grand show (92 s), once, then back to the face
//     christmas      the Christmas show (43 s): snow, candles, "Merry Christmas", candy cane, the tree, fireworks, the time
//     carol          "CHr.CArOL", then A Christmas Carol (17 min): Dickens's story told in scrolling sentences, pictures
//                    and light, ending on the seconds left until Christmas; see carol.h
//     match girl     "MAtCH.GrL", then The Little Match Girl (10 min): Andersen's tale told the same way, ending on the
//                    seconds left of the old year; see match.h
//     grinch         "GrInCH", then The Grinch (9 min): the story of the Grinch who stole Christmas, retold; see
//                    grinch.h
//     nutcracker     "nUt.CrACK", then The Nutcracker (10.5 min): the ballet, its music played as light; see nut.h
//     hearth         "HEArtH": a fire that burns down through every minute; as the minute turns the time glows in
//                    its embers and a new log lands. UP throws a log on, DOWN looks at the embers
//     snow globe     "SnO.GLObE": snow falls and settles in the shape of the time. UP / DOWN shake it
//     candles        "CAndLES": the Advent candles, as many burning as the calendar says, and the time by their
//                    light. UP lights one more, DOWN puts one out
//     frost          "FrOSt": the time behind a pane that frosts over and is thawed as each minute turns. UP / DOWN
//                    thaw it
//     sleigh         "SLEIGH": night over a street of eight houses, a sleigh, Christmas morning; 46 s, round and round
//   In the six shows UP and DOWN skip ten seconds forwards and back (hold to keep going). The five Christmas pages
//   (yule.h) have no end: they stay until SET.
//   features.h says which of these pages a build includes (tools/make_features.py writes it); SET passes over the rest.
// Christmas (Christmas Eve 18:00 to the end of the second day; in the zones of the USA Christmas Day): red and green
//   lights and snow in the decimal points on the time and datetime faces, a Christmas scene every five minutes, the
//   whole Christmas show on the hour in place of the strike, and the scenes in a loop on the countdown face.
// Hold SET for 1 s to set the clock:
//   the zone, in two steps: its region ("AFrICA", "AMErICA", ... "EUrOPE", ... "UtC"), then its city ("rEYKJAVIK",
//     "StOCKHOLM", "nEW YOrK"). These are the IANA tz database's zones, every one of them (tzdata.h), so the clock
//     knows each place's offset from UTC and its summer time; there is no summer-time setting. The cities of a region
//     are in alphabetical order: a press of UP / DOWN is the next or the one before, holding one goes from letter to
//     letter. A name longer than the tubes stands for a second, then passes through. The name does not blink; the
//     lights under it do.
//   "24 H" or "12 H" (12-hour: no leading zero, the last decimal point is PM),
//   year, month, day, hours, minutes: the time in the zone just chosen.
//   UP / DOWN change the blinking field (hold to repeat), SET goes on; after the minutes it is all saved. If the
//   date or the time was changed the clock starts from it at seconds = 0; if only the zone or the hours were, it
//   runs on undisturbed. No button for 30 s leaves without saving. The zone comes first because the rest depends on it: the
//   time on the tubes, the order of the date (month first in the USA) and the countdown's Christmas (the USA:
//   Christmas Day 00:00, elsewhere Christmas Eve 18:00). The RTC itself runs on UTC.
// Power-on: a 30 s ceremony (an ember, three attempts to catch, the glow spreads, a spin-up, the digits race, black,
//   then the time and a coda) or the 92 s grand show (the same story with fireflies, rope, rain, snake, rave and
//   fireworks in the middle);
//   see namespace acts. Any button skips it. On the hour (clock page) the new time spins in and the clock strikes the
//   hour: one pulse of gold light and tube brightness per hour, 1..12.
//   Everything set this way is saved. The setting pages go back to the clock after 30 s without a button.
// USB serial (115200): "T hh:mm:ss" sets the time and "D yyyy-mm-dd" the date (both local, as displayed), "B n" sets
//   brightness 1..9, "?" prints the time and the settings, "Z Europe/Stockholm" sets the zone by its IANA name (the
//   time on the tubes follows; "Z" alone prints the zone, "Z Europe" lists a region's zones),
//   "M 12" / "M 24" the hour format,
//   "V v" sets the tube supply to v volts (50..70.3, saved),
//   "N a b" turns the tubes off from hour a to hour b every night to save tube life (default 1 to 6; "N 0 0" = never),
//   "G n" sets the brightness of the lights (0..25, saved), "H deg" their hue (all eight, saved),
//   "L t r g b" sets the colour under tube t (1..8 left to right, 0 = all; r g b 0..255, saved; "G" still dims it),
//   "F t r g b s" flashes tube t's light in that colour for s seconds (a simple notification hook),
//   "C n" sets when the clock strikes: 0 never, 1 on the hour, 2 every minute (to show it off); saved,
//   "W n" sets the power-on show: 0 none, 1 the ceremony, 2 the grand show; saved,
//   "U n" lifts every light n times up the L scale (1..4; 4 turns the cap of 25 into 100, sixteen times the light):
//   for trying the lights behind a cover or a diffuser (not saved),
//   "Y 1" / "Y 0" turns filming on and off: the tubes refresh at exactly 200 Hz, for a camera at 1/100 or 1/50 s,
//   and before Christmas Day the Match Girl counts what is left of the year as if it were that day (not saved),
//   "R" prints what the tubes show right now (one hex byte a tube, left to right), the lights, each tube's
//   share of the brightness, and the fainter second set of segments with its share,
//   "X hh" lights the segments in hex byte hh (bit 0 = a ... bit 6 = g, bit 7 = decimal point) on all tubes for 5 s,
//   "P n" jumps to page n (0 time, 1 datetime, 2 countdown, 3 tube brightness, 4 volts, 5 light brightness, 6 hue,
//   7 setting the clock, 9 light show, 10 sparkle, 11 fireworks, 12 wave, 13 rain, 14 snake, 15 slots,
//   16 the grand show, 17 the Christmas show, 18 A Christmas Carol, 19 The Little Match Girl, 20 The Grinch,
//   21 The Nutcracker, 22 the hearth, 23 the snow globe, 24 the Advent candles, 25 the frosted pane, 26 the sleigh),
//   "K 1" / "K -1" act as a press of UP / DOWN, "K 0" as a press of SET and "K 2" as holding SET,
//   "J 1" makes the clock behave as if it were Christmas until the next power-on ("J 0" ends it).
//
// RGB LEDs: one SK6812-EC20 in each tube ring, chained right to left on IO20 (through a 5 V buffer), so the first
// light on the line sits under the right-hand tube. In set mode the lights under the field being set blink blue.

#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include "driver/rmt.h"
#include "soc/gpio_reg.h"
#include "features.h"
#include "seg7_ascii.h"

// Everything up to setup() and loop() is private to this file. That is what lets a feature be left out (features.h):
// a function that nothing calls is then not compiled at all. (The linker cannot be left to drop it: on the ESP32-C3
// the unwind tables are kept whole, and they refer to every function there is.)
namespace {
#include "tzdata.h"  // tz::ZONE and tz::RULE, which namespace tz below works with

namespace pin {
constexpr int SET = 0, UP = 1, DOWN = 2, SCL = 3, DIN = 4, STROBE = 5, CLK = 6, BLANK = 7, HV_EN = 8, SDA = 10,
              LEDS = 20, FIL_EN = 21;
}

// ---------------------------------------------------------------- display (timer ISR multiplex)
constexpr uint8_t DIGITS = 8;
constexpr uint32_t TICK_US = 50;
constexpr uint8_t SLOT_TICKS = 12;  // 50 us ticks per digit -> 600 us per digit, ~208 Hz refresh
constexpr uint8_t SEG_G = 0x40, SEG_DP = 0x80;
// Bit k of a 20-bit word drives HVOUT(k+1). Grids of tubes 1..8 (left to right as seen from the front) are HVOUT19..12
// on the driver's tube-facing row. Tables read in the timer interrupt live in RAM (flash is unreadable while NVS writes).
DRAM_ATTR const uint8_t GRID_OUT[DIGITS] = {18, 17, 16, 15, 14, 13, 12, 11};
// segments a..g, dp are HVOUT2..9 (bits 1..8)
static inline uint32_t IRAM_ATTR segWord(uint8_t f) { return uint32_t(f) << 1; }
const uint8_t FONT[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};  // bit0 = a ... bit6 = g
// brightness level 1..9 -> ticks lit per slot (the last tick of every slot is always blank). Level 9 = 10 of 96 ticks
// per tube = 10.4 % duty (~10.1 % actually lit, the load runs while blanked), at the IV-3A pulsed rating of 1/10.
const uint8_t LEVEL_TICKS[10] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 10};

static volatile uint8_t frame[DIGITS];
// A second set of segments for each tube, lit for a time of its own (ghostQ, in half ticks like onQ): two
// brightnesses within one tube, so falling snow can be fainter than the digit it falls past. The interrupt lights
// both sets and, when the shorter one's time is up, loads the tube again with the other alone, so a segment in both
// sets is lit for the longer of the two times. Effects fill fxFaint[] / fxFaintBright[]; applyBrightness() hands them over.
static volatile uint8_t ghost[DIGITS], ghostQ[DIGITS];
// lit time of each tube's slot in half ticks (0..20); an odd half alternates between 0 and 1 tick from frame to frame
static volatile uint8_t onQ[DIGITS] = {20, 20, 20, 20, 20, 20, 20, 20};
static volatile bool tubesOn = true;  // false: everything blanked (night-off window)
// Filming ("Y 1"): four dark ticks after the eighth tube make a refresh exactly 5 ms (200 Hz), so a camera at 1/100
// or 1/50 s sees a whole number of refreshes in every frame and the tubes do not flicker on video. Not saved.
static volatile bool filming = false;
uint8_t level = 9;
uint8_t fxBright[DIGITS] = {255, 255, 255, 255, 255, 255, 255, 255};  // an effect's share of the level, per tube
uint8_t fxFaint[DIGITS], fxFaintBright[DIGITS];  // an effect's second set of segments, and its share of the level
static hw_timer_t *timer = nullptr;

static inline void IRAM_ATTR pinHi(int p) { REG_WRITE(GPIO_OUT_W1TS_REG, 1u << p); }
static inline void IRAM_ATTR pinLo(int p) { REG_WRITE(GPIO_OUT_W1TC_REG, 1u << p); }
// 32 cycles = 200 ns at 160 MHz: the HV5812 wants CLK high and low >= 150 ns, data set-up and hold >= 75 ns, last
// CLK to STROBE >= 300 ns, STROBE >= 100 ns. Unrolled on purpose: a counted loop costs ~4 cycles per pass and made
// each digit load ~40 us long, long enough to starve the LED (RMT) refill interrupt. A whole load takes ~13 us.
static inline void IRAM_ATTR settle() {
  __asm__ __volatile__("nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop;"
                       "nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop");
}

// Data enters at HVOUT1 and moves toward HVOUT20 on each rising CLK, so HVOUT20's bit (bit 19) is sent first.
// STROBE high copies the shift register into the output latches.
static void IRAM_ATTR shiftOut20(uint32_t word) {
  for (int i = 19; i >= 0; --i) {
    if (word & (1u << i)) pinHi(pin::DIN); else pinLo(pin::DIN);
    settle();
    pinHi(pin::CLK);
    settle();
    pinLo(pin::CLK);
  }
  settle();
  settle();
  pinHi(pin::STROBE);
  settle();
  pinLo(pin::STROBE);
}

static void IRAM_ATTR onTick() {
  static uint8_t t = 0, d = 0, fr = 0, lim = 0, cut = 0, pad = 0;
  static uint32_t rest = 0;
  if (pad) { --pad; return; }  // filming: the dark ticks between two refreshes (the last tube is blanked by now)
  // display is blanked here: load the next digit, then light it. A digit with no segments stays dark (a grid lit with
  // nothing to land on takes all the electron current and wears the tube). a: the frame's segments, lit for la ticks;
  // b: the fainter set, lit for lb. Both are lit at first; at the shorter time (cut) the tube is loaded again with
  // the longer-lit set alone (rest), and at the longer one (lim) it is blanked. Without a second set this is what it
  // always was: cut = 0, lim = la.
  if (t == 0) {
    uint8_t odd = (fr + d) & 1, a = frame[d], b = ghost[d];
    uint8_t la = a ? (onQ[d] + odd) >> 1 : 0, lb = b ? (ghostQ[d] + odd) >> 1 : 0;
    if (!la) a = 0;
    if (!lb) b = 0;
    if (la >= lb && !(b & ~a)) lb = 0;       // the second set adds nothing
    else if (lb >= la && !(a & ~b)) la = 0;  // nor does the first
    lim = la > lb ? la : lb;
    cut = la < lb ? la : lb;
    rest = segWord(la > lb ? a : b) | (1u << GRID_OUT[d]);
    if (tubesOn && lim) {
      shiftOut20(segWord(a | b) | (1u << GRID_OUT[d]));
      pinLo(pin::BLANK);
    } else {
      lim = 0;
    }
  }
  if (t >= lim) pinHi(pin::BLANK);
  else if (t && t == cut) shiftOut20(rest);
  if (++t >= SLOT_TICKS) {
    t = 0;
    if (++d >= DIGITS) { d = 0; ++fr; if (filming) pad = 4; }
  }
}

// ---------------------------------------------------------------- RGB LEDs under the tubes
// Colours are scaled to LED_MAX/255. At 128 (half) all eight lights at full white draw about 150 mA, which keeps the
// whole clock under 500 mA so it runs from any USB port. Never go above ~178 (70 %): the SK6812-EC20 datasheet limits
// all three colours lit together to 70 % grayscale.
constexpr uint8_t LED_MAX = 128;
// Light brightness is given on the "L" scale: a level n lights the LEDs at (n / 100)^2 of LED_MAX. The tubes are not
// bright and the lights compete with them for attention, so (found on the first finished clock, see ../../TUNING.md):
constexpr uint8_t LED_CAP = 25;      // nothing is ever brighter than this: 8 of the LED's 255 counts
constexpr uint8_t LED_FX = 20;       // the level for anything that stays on while you watch (effects, set-mode blink)
constexpr uint8_t LED_DEFAULT = 15;  // the steady glow under a clock that sits on a desk all day
constexpr int FX_STEADY = 255 * LED_FX * LED_FX / (LED_CAP * LED_CAP);  // LED_FX as a share (0..255) of LED_CAP
uint32_t glow[DIGITS];          // saved colour under each tube (0xRRGGBB at full brightness; ledN dims it)
uint8_t ledN = LED_DEFAULT;     // saved brightness of the glow on the L scale, 0..LED_CAP
uint16_t ledHue = 139;          // saved hue of the glow in degrees (a green-cyan close to the VFD phosphor; 15 / 139
                                // are what Hermann settled on with the first finished clock)
uint32_t flashColour = 0;       // notification flash
uint8_t flashMask = 0;          // tubes that are flashing
uint32_t flashUntil = 0;
uint32_t fxLed[DIGITS];         // lights of the running effect while fxLedOn; 0xFF in a channel = LED_CAP
bool fxLedOn = false;
uint8_t ledBoost = 1;           // "U n": every level on the L scale times this (1..4), for trying brighter lights

uint32_t rgb(int r, int g, int b) { return uint32_t(r & 0xFF) << 16 | uint32_t(g & 0xFF) << 8 | uint32_t(b & 0xFF); }
// fully saturated colour at hue h (degrees)
uint32_t hueColour(uint16_t h) {
  h %= 360;
  int x = (h % 60) * 255 / 60;
  switch (h / 60) {
    case 0: return rgb(255, x, 0);
    case 1: return rgb(255 - x, 255, 0);
    case 2: return rgb(0, 255, x);
    case 3: return rgb(0, 255 - x, 255);
    case 4: return rgb(x, 0, 255);
    default: return rgb(255, 0, 255 - x);
  }
}

// SK6812 bit timing sent by the RMT peripheral (25 ns per count): 0 = 300 ns high / 900 ns low,
// 1 = 900 / 300 (the datasheet's typical values). OPSCO SK6812-EC20-001 (LCSC C2909058): T0H 0.20-0.40 us,
// T0L >= 0.70 us, T1H >= 0.70 us, T1L >= 0.20 us, bit 0.9-20 us, reset (line low) >= 200 us.
namespace leds {
constexpr rmt_channel_t CH = RMT_CHANNEL_0;
rmt_item32_t items[DIGITS * 24];
uint32_t sent[DIGITS];
bool primed = false;
uint32_t sentAt = 0;
uint32_t doneAt = 0;  // micros() at the end of the last frame
void begin() {
  rmt_config_t c = RMT_DEFAULT_CONFIG_TX(gpio_num_t(pin::LEDS), CH);
  c.clk_div = 2;  // 80 MHz / 2 = 40 MHz
  c.tx_config.idle_output_en = true;
  c.tx_config.idle_level = RMT_IDLE_LEVEL_LOW;
  c.mem_block_num = 2;  // 96 items (borrows channel 1's block): the refill interrupt then has ~57 us of slack
  rmt_config(&c);
  rmt_driver_install(CH, 0, 0);
}
// px: 0xRRGGBB per light, sent G, R, B, MSB first; when something changed, and once a second anyway so a frame
// garbled by a late interrupt can't stick
void show(const uint32_t *px) {
  uint32_t now = millis();
  if (primed && memcmp(px, sent, sizeof sent) == 0 && now - sentAt < 1000) return;
  memcpy(sent, px, sizeof sent);
  primed = true;
  sentAt = now;
  int n = 0;
  for (int k = 0; k < DIGITS; ++k) {
    int i = DIGITS - 1 - k;  // the chain starts under the right-hand tube
    uint32_t grb = (px[i] >> 8 & 0xFF) << 16 | (px[i] >> 16 & 0xFF) << 8 | (px[i] & 0xFF);
    for (int b = 23; b >= 0; --b) {
      bool one = grb >> b & 1;
      items[n++] = {{{uint32_t(one ? 36 : 12), 1, uint32_t(one ? 12 : 36), 0}}};
    }
  }
  while (micros() - doneAt < 300) {}  // the previous frame must have latched: line low >= 200 us
  rmt_write_items(CH, items, n, true);  // the line then idles low, which latches the colours
  doneAt = micros();
}
}  // namespace leds


// ---------------------------------------------------------------- calendar
struct DateTime { int16_t y; int8_t mo, d, h, mi, s; };
int daysInMonth(int y, int m) {
  static const uint8_t N[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0) ? 29 : N[m - 1];
}
// days since 1970-01-01 and back (Howard Hinnant's civil-date algorithms)
int32_t dayNumber(int y, int m, int d) {
  y -= m <= 2;
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return era * 146097 + int(yoe * 365 + yoe / 4 - yoe / 100 + doy) - 719468;
}
void fromDayNumber(int32_t z, DateTime &t) {
  z += 719468;
  int era = (z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  t.d = doy - (153 * mp + 2) / 5 + 1;
  t.mo = mp < 10 ? mp + 3 : mp - 9;
  t.y = int(yoe) + era * 400 + (t.mo <= 2);
}
int weekday(int y, int m, int d) { return ((dayNumber(y, m, d) + 4) % 7 + 7) % 7; }  // 0 = Sunday
int sundayFrom(int y, int m, int d) { return d + (7 - weekday(y, m, d)) % 7; }  // the first Sunday on or after d
int32_t secondsBetween(const DateTime &a, const DateTime &b) {  // b - a; fine for spans of a few decades
  return (dayNumber(b.y, b.mo, b.d) - dayNumber(a.y, a.mo, a.d)) * 86400 + (b.h - a.h) * 3600 + (b.mi - a.mi) * 60 + (b.s - a.s);
}
DateTime plusSeconds(DateTime t, int32_t ds) {
  int32_t sec = t.h * 3600 + t.mi * 60 + t.s + ds, days = dayNumber(t.y, t.mo, t.d);
  while (sec < 0) { sec += 86400; --days; }
  while (sec >= 86400) { sec -= 86400; ++days; }
  fromDayNumber(days, t);
  t.h = sec / 3600; t.mi = sec / 60 % 60; t.s = sec % 60;
  return t;
}

namespace rtc {
// Epson RX8130CE (app manual ETM50E-10). Built-in crystal; CR2032 on VBAT through 1k (R9). Time at 10h-16h (BCD).
constexpr uint8_t ADDR = 0x32;
constexpr uint8_t SECONDS = 0x10, OFFSET = 0x30, EXTENSION = 0x1C, FLAG = 0x1D, CONTROL0 = 0x1E, CONTROL1 = 0x1F;
constexpr uint8_t EXT1 = 0x31, VBLFE = 0x01, VBLF = 0x80;  // 31h extension register 1; VBLF = low-cell flag in 1Dh
constexpr uint8_t VLF = 0x02, STOP = 0x40, INIEN = 0x10, RSVSEL = 0x04;  // RSVSEL: VDD detector 2.7 V (VDD ~4.9 V: +5V via R10 + D13)
constexpr uint8_t FOUT_OFF = 0xC0;  // FSEL1:0 = 11: FOUT pin off (it would otherwise run 32 kHz on the cell)

uint8_t bcd2bin(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
uint8_t bin2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

// An idle bus has SCL high. If it is held low, core 2.0.17 (IDF 4.4.7) waits about 1 s per transfer whatever
// Wire.setTimeOut says, so look at the pad first and fail at once. A transfer that stalls with SCL high (SDA held
// low, say) costs that 1 s too: after one, the bus counts as busy for 2 s, so a loop pass meets at most one stall.
static uint32_t stallAt = 0;
static bool stalled = false;
bool latched() { return stalled && millis() - stallAt < 2000; }
static bool busFree() {
  if (latched()) return false;
  stalled = false;
  return REG_READ(GPIO_IN_REG) & (1u << pin::SCL);
}
static bool done(bool ok, uint32_t t0) {  // a failed transfer that took the driver's timeout starts the 2 s
  if (!ok && millis() - t0 > 100) { stalled = true; stallAt = millis(); }
  return ok;
}
bool write(uint8_t reg, const uint8_t *data, size_t n) {
  if (!busFree()) return false;
  uint32_t t0 = millis();
  Wire.beginTransmission(ADDR);
  Wire.write(reg);
  Wire.write(data, n);
  return done(Wire.endTransmission() == 0, t0);
}
bool write1(uint8_t reg, uint8_t v) { return write(reg, &v, 1); }
bool read(uint8_t reg, uint8_t *data, size_t n) {
  if (!busFree()) return false;
  uint32_t t0 = millis();
  Wire.beginTransmission(ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return done(false, t0);
  if (Wire.requestFrom(ADDR, (uint8_t)n) != n) return done(false, t0);
  for (size_t i = 0; i < n; ++i) data[i] = Wire.read();
  return true;
}
uint8_t read1(uint8_t reg) { uint8_t v = 0; read(reg, &v, 1); return v; }
const char *err = "";  // why the last setTime() failed
bool resetDone = false;  // one software reset per VLF episode: configure() is retried every 10 s while it fails
int bootFlags = -1;      // 1Dh as found at boot, before anything clears it (printed by "?")
bool timeSuspect = false;  // setTime() died partway: the registers may hold a half-written or stopped time

// read 10h-16h in one burst: the RTC holds its carry while the transfer runs (manual 14.1). The RTC always holds
// UTC (see the time model below); a calendar that was never set comes back as a valid date all the same.
bool getTime(DateTime &t) {
  uint8_t b[7];
  if (!read(SECONDS, b, 7)) return false;
  t.s = bcd2bin(b[0] & 0x7F); t.mi = bcd2bin(b[1] & 0x7F); t.h = bcd2bin(b[2] & 0x3F);
  t.mo = constrain(int(bcd2bin(b[5] & 0x1F)), 1, 12);
  t.y = 2000 + bcd2bin(b[6]);
  t.d = constrain(int(bcd2bin(b[4] & 0x3F)), 1, daysInMonth(t.y, t.mo));
  return true;
}
// write the whole calendar with the clock stopped, then clear VLF: the time is valid from now on
bool setTime(const DateTime &t) {
  uint8_t b[7] = {bin2bcd(t.s), bin2bcd(t.mi), bin2bcd(t.h), uint8_t(1u << weekday(t.y, t.mo, t.d)), bin2bcd(t.d),
                  bin2bcd(t.mo), bin2bcd(t.y % 100)};  // week: one-hot, bit 0 = Sunday
  timeSuspect = true;
  bool stopped = write1(CONTROL0, STOP);
  bool ok = write(SECONDS, b, 7);
  // never leave STOP set: it also stops the VDD detector, so the cell could not take over (18.5). If the bus is
  // latched busy after a stall these retries do nothing; the 10 s check then finds 1Eh != 00 and configures again
  bool run = false;
  for (int i = 0; i < 3 && !run; ++i) run = write1(CONTROL0, 0x00);
  if (!ok || !run) {
    err = stopped && !run ? "clock left stopped (no answer on I2C)" : "no answer on I2C";
    return false;
  }
  timeSuspect = false;  // new time written and running: VLF decides from here
  // VLF only clears once the oscillator runs (up to 1 s after a software reset, manual 18.1); if it stays set the
  // next boot would reset the RTC, so report that as a failure
  bool vlf = true;
  int lost = 0;  // a bus that stops answering: give up after 3 failed rounds
  for (int i = 0; i < 25 && vlf && lost < 3; ++i) {
    uint8_t f;
    // 0 clears VLF (and RSF/UF/TF/AF); the 1 leaves the low-cell flag VBLF as it is (table 41)
    if (write1(FLAG, VBLF) && read(FLAG, &f, 1)) vlf = f & VLF; else ++lost;
    if (vlf) delay(50);
  }
  if (vlf) { err = lost >= 3 ? "no answer on I2C" : "oscillator not running (VLF stays set)"; return false; }
  resetDone = false;  // the time is valid: should VLF ever come back, reset again
  return true;
}
// VLF: oscillator stopped / data may be lost (no cell, first start). 1 = VLF set, 0 = time valid, -1 = no answer
int vlfState() {
  for (int i = 0; i < 3; ++i) {
    uint8_t f;
    if (read(FLAG, &f, 1)) return (f & VLF) ? 1 : 0;
    delay(2);
  }
  return -1;
}

// Software reset (manual 18.2). Its steps switch every internal power switch on, which ties VDD to VBAT; behind R10
// that pulls VDD down towards the cell, so with a worn cell it can drop below the VDD detector (2.75 V once CONTROL1 =
// 0 also clears RSVSEL). INIEN = 0 first keeps I2C working below that, down to 1.25 V (tables 3 and 35); the steps are
// checked, and the reset is proven by 1Ch going back to its default, because a half-done sequence leaves the test
// mode on.
bool softReset() {
  const uint8_t seq[][2] = {{0x1E, 0x00}, {0x1E, 0x80}, {0x50, 0x6C}, {0x53, 0x01}, {0x66, 0x03}, {0x6B, 0x02}, {0x6B, 0x01}};
  for (int a = 0; a < 3; ++a) {
    // 1Ch to a non-default value first (read back): the reset puts it back to 04h (table 13), which proves it ran
    bool ok = write1(CONTROL1, 0x00) && write1(EXTENSION, FOUT_OFF) && read1(EXTENSION) == FOUT_OFF;
    for (int i = 0; i < 6 && ok; ++i) ok = write1(seq[i][0], seq[i][1]);
    if (!ok) continue;
    write1(seq[6][0], seq[6][1]);  // step 10 resets the chip, so its ACK proves nothing either way
    delay(125);
    if (read1(EXTENSION) == 0x04) return true;
  }
  write1(CONTROL0, 0x00);  // steps 4-5 set TEST (1Eh bit 7); don't leave it on
  return false;
}

// Every boot (manual 18.1-18.3): settle >30 ms, dummy read, software reset if VLF is set, then digital offset off,
// timer and FOUT off, interrupts off, INIEN = 1 (battery switchover on), CHGEN = 0 (primary cell: never charge it),
// RSVSEL = 1 (VDD detector at 2.7 V; VDD comes from +5V through R10 and Schottky D13, ~4.9 V), VBLFE = 1 (low-cell
// flag; without it VBLF never sets on a primary cell, table 42). Returns false if the RTC is silent or ignores us.
bool configure() {
  while (millis() < 40) delay(1);
  read1(0x20);  // dummy read (user RAM); its ACK/NACK does not matter
  int v = vlfState();
  if (v < 0) { Serial.println("RTC: not responding on I2C"); return false; }
  // raw flags before anything clears them: RSF (bit 2, 04h) means VDD fell below the 2.7 V detector since they were
  // last cleared (USB unplugged); with VLF (bit 1) clear as well, the coin cell kept the clock going (table 44)
  uint8_t f;
  if (read(FLAG, &f, 1)) {
    if (bootFlags < 0) bootFlags = f;
    Serial.printf("RTC: flags 1Dh = %02X\n", f);
  }
  if (v == 1 && !resetDone) {
    if (!softReset()) { Serial.println("RTC: software reset failed"); return false; }
    resetDone = true;
    // the reset keeps the time registers, but they hold garbage once VLF is set: load 00:00:00 so the blinking
    // display counts from a real time, and leave VLF set so it keeps blinking until the time is set
    const uint8_t zero[7] = {0x00, 0x00, 0x00, 0x10, 0x01, 0x01, 0x26};
    write1(CONTROL0, STOP);
    write(SECONDS, zero, 7);
    write1(CONTROL0, 0x00);
    Serial.println("RTC: oscillator was stopped, time not valid until set");
  }
  for (int i = 0; i < 2; ++i) {
    write1(OFFSET, 0x00);
    write1(EXTENSION, FOUT_OFF);
    write1(CONTROL0, 0x00);
    write1(CONTROL1, INIEN | RSVSEL);
    // needs INIEN = 1 first: cell checked against 2.4 V once a second while on VDD. Write-only (table 42), so only
    // its ACK can be checked
    bool ext = write1(EXT1, VBLFE);
    uint8_t c[2];  // 1Eh, 1Fh
    if (ext && read(CONTROL0, c, 2) && c[0] == 0x00 && c[1] == (INIEN | RSVSEL)) {
      write1(FLAG, VLF);  // clear the sticky VBLF/UF/TF/AF/RSF; a 1 written to VLF leaves it as it is (VBLF is
                          // re-detected within 1 s and reported by the 10 s check)
      return true;
    }
  }
  Serial.println("RTC: settings did not stick (no battery switchover)");
  return false;
}
}  // namespace rtc

// ---------------------------------------------------------------- buttons
struct Button {
  explicit Button(int p) : pin(p) {}
  int pin;
  bool down = false, longFired = false;
  bool lastRaw = false;
  uint32_t since = 0, lastRepeat = 0, rawSince = 0;
  // events
  bool pressed = false, released = false, longPress = false, repeat = false;
  void update(uint32_t now) {
    pressed = released = longPress = repeat = false;
    bool raw = digitalRead(pin) == LOW;
    if (raw != lastRaw) { lastRaw = raw; rawSince = now; }
    if (raw != down && now - rawSince >= 15) {  // accept a level only after it has been stable for 15 ms
      down = raw;
      if (down) { pressed = true; since = now; lastRepeat = now; longFired = false; }
      else released = true;
    }
    if (down && !longFired && now - since > 1000) { longFired = true; longPress = true; }
    if (down && now - since > 500 && now - lastRepeat > 120) { lastRepeat = now; repeat = true; }
  }
};
Button bSet{pin::SET}, bUp{pin::UP}, bDown{pin::DOWN};

// ---------------------------------------------------------------- clock state
enum class Mode { Run, Set };
Mode mode = Mode::Run;
// What the display and UP / DOWN do while the clock runs; a short press on SET goes to the next one. The first three
// are the faces (the last one used is saved and comes back at power-on), then the page that sets the clock, then the
// effects, the shows and the Christmas pages. SET passes over the four tuning pages (TubeBright to LedHue), which
// open only with "P n"; Spare keeps the later pages' numbers.
enum class Page : uint8_t { Time, DateTime, Countdown, TubeBright, Volts, LedBright, LedHue, Set, Spare,
                            LightShow, Sparkle, Fireworks, Wave, Rain, Snake, Slots, Show, Xmas, Carol, Match,
                            Grinch, Nutcracker, Fireside, SnowGlobe, Advent, Pane, Sleigh, Count };
// The pages this build includes (features.h): SET passes over the others and "P n" refuses them.
constexpr bool PAGE_ON[int(Page::Count)] = {
    true, FEAT_FACE_DATE, FEAT_FACE_COUNTDOWN, true, true, true, true, FEAT_SET_PAGE, false,
    FEAT_LIGHT_SHOW, FEAT_SPARKLE, FEAT_FIREWORKS, FEAT_WAVE, FEAT_RAIN, FEAT_SNAKE, FEAT_SLOTS, FEAT_GRAND_SHOW,
    FEAT_XMAS_SHOW, FEAT_CAROL, FEAT_MATCH, FEAT_GRINCH, FEAT_NUTCRACKER, FEAT_HEARTH, FEAT_SNOW_GLOBE, FEAT_CANDLES,
    FEAT_FROST, FEAT_SLEIGH};
Page page = Page::Time;
uint8_t face = 0;        // the face to come back to: Time, DateTime or Countdown; saved
uint32_t pageSince = 0;  // millis() when the page was opened (labels, the countdown's scroll)
uint8_t rawSeg = 0;      // "X hh": these segments on every tube ...
uint32_t rawUntil = 0;   // ... until then
bool forceXmas = false;  // "J 1": behave as if it were Christmas (not saved)
int8_t serialPress = 0;  // "K 1" / "K -1": a press of UP / DOWN, for the page that is showing
uint8_t serialSet = 0;   // "K 0": a press of SET (1); "K 2": SET held (2)
uint8_t xmasPlay = 0;    // on a face at Christmas: 1 the Christmas show is playing, 2 an interlude
uint8_t xmasScene = 0;   // which interlude
bool booting = true;  // the power-on show is running
uint8_t bootShow = 1;  // 0 none, 1 the ceremony, 2 the grand show; saved

// Time model. The RTC runs on UTC; the zone's offset and its summer time are added for the display only, so a change
// of zone or of season never rewrites the clock and a power cut cannot apply one twice. The zone is one of the IANA
// tz database's (tzdata.h); it also decides the order of the date and which Christmas the countdown aims at.
uint16_t zoneIx = 0;     // the zone, as its place in tz::ZONE; saved by its name ("tz"), which outlives a new list
bool hours12 = false;    // 12-hour display, a decimal point on the last tube for PM; saved
DateTime utcNow{2026, 1, 1, 0, 0, 0}, locNow{2026, 1, 1, 0, 0, 0};  // RTC (UTC) time and what the display shows
int nudge = 0;           // seconds to add at the next tick (UP / DOWN on the time)

namespace tz {
// the day of the month a rule names: weekday wd (0 = Sunday) in week w of month m (5 = the last)
int ruleDay(int y, int m, int w, int wd) {
  int d = 1 + (wd - weekday(y, m, 1) + 7) % 7 + 7 * (w - 1);
  while (d > daysInMonth(y, m)) d -= 7;
  return d;
}
// seconds from the start of year y to a rule's day, at minutes after its 00:00 (which may be more than a day's worth)
int32_t ruleSecond(int y, int m, int w, int wd, int at) {
  return (dayNumber(y, m, ruleDay(y, m, w, wd)) - dayNumber(y, 1, 1)) * 86400 + at * 60;
}
// whether a zone with rule r has summer time at its standard time s
bool summer(const Rule &r, const DateTime &s) {
  if (r.dst == r.std) return false;
  int32_t t = (dayNumber(s.y, s.mo, s.d) - dayNumber(s.y, 1, 1)) * 86400 + s.h * 3600 + s.mi * 60 + s.s;
  int32_t from = ruleSecond(s.y, r.fromMonth, r.fromWeek, r.fromDay, r.fromAt);
  int32_t to = ruleSecond(s.y, r.toMonth, r.toWeek, r.toDay, r.toAt) - (r.dst - r.std) * 60;  // toAt is by summer time
  return from < to ? t >= from && t < to : t >= from || t < to;  // the second: south of the equator, summer spans the new year
}
// seconds to add to UTC in zone z at the UTC time u: by the zone's rule, unless the tz database's tables say otherwise
int32_t offset(int z, const DateTime &u) {
  uint32_t minute = uint32_t(dayNumber(u.y, u.mo, u.d) - 10957) * 1440 + u.h * 60 + u.mi;  // since 2000-01-01
  for (const Span &s : SPAN)
    if (s.zone == z && minute >= s.from && minute < s.to) return s.offset * 60;
  const Rule &r = RULE[ZONE[z].rule];
  return (summer(r, plusSeconds(u, r.std * 60)) ? r.dst : r.std) * 60;
}
// a zone's IANA name ("Europe/Stockholm"; n >= 48 holds any of them)
void fullName(int z, char *out, size_t n) {
  if (strcmp(REGION[ZONE[z].region], ZONE[z].name) == 0) snprintf(out, n, "%s", ZONE[z].name);  // UTC
  else snprintf(out, n, "%s/%s", REGION[ZONE[z].region], ZONE[z].name);
}
// text as the tubes show a name: capitals (glyph() picks the small form where that reads better), a space for "_"
void capitals(const char *from, char *out, size_t n) {
  size_t k = 0;
  for (; from[k] && k + 1 < n; ++k) out[k] = from[k] == '_' ? ' ' : toupper(from[k]);
  out[k] = 0;
}
// the name a zone goes by on the tubes: the last part of its IANA name ("BUENOS AIRES"); n >= 24 holds any of them
void shown(int z, char *out, size_t n) {
  const char *last = strrchr(ZONE[z].name, '/');
  capitals(last ? last + 1 : ZONE[z].name, out, n);
}
// the zone with this IANA name, capitals or not; -1 if there is none
int find(const char *name) {
  char full[48];
  for (int z = 0; z < ZONES; ++z) {
    fullName(z, full, sizeof full);
    if (strcasecmp(full, name) == 0) return z;
  }
  return -1;
}
}  // namespace tz
DateTime toLocal(const DateTime &utc, int z) { return plusSeconds(utc, tz::offset(z, utc)); }
DateTime toLocal(const DateTime &utc) { return toLocal(utc, zoneIx); }
// A local time that the clocks show twice (the hour that is repeated as summer time ends) is taken as the first of
// the two; one they skip (as it begins) lands an hour on. The offsets to try are the rule's two, the greater first,
// and whatever a table has there.
DateTime toUtc(const DateTime &local, int z) {
  const tz::Rule &r = tz::RULE[tz::ZONE[z].rule];
  int32_t tries[3] = {max(r.std, r.dst) * 60, min(r.std, r.dst) * 60, 0};
  tries[2] = tz::offset(z, plusSeconds(local, -tries[1]));
  for (int32_t o : tries) {
    DateTime u = plusSeconds(local, -o);
    if (tz::offset(z, u) == o) return u;
  }
  return plusSeconds(local, -tries[1]);
}
DateTime toUtc(const DateTime &local) { return toUtc(local, zoneIx); }
bool monthFirstIn(int z) { return tz::ZONE[z].flags & 1; }
bool monthFirst() { return monthFirstIn(zoneIx); }  // 12-24-26 rather than 24-12-26

// set mode (hold SET): the zone's region, its city, 12 or 24 hours, year, month, day, hours, minutes; SET steps on,
// the last one saves
enum : uint8_t { F_REGION, F_CITY, F_H12, F_YEAR, F_MONTH, F_DAY, F_HOUR, F_MINUTE, F_COUNT };
uint8_t field = F_REGION, editRegion = 0;
uint16_t editZone = 0;
uint32_t editSince = 0;  // millis() when the name on the tubes last changed: a long one starts passing through from here
bool editH12 = false;
bool editTime = false;   // the date or the time was changed: only then is the RTC written, with seconds = 0
DateTime edit{2026, 1, 1, 0, 0, 0};
int8_t setFirst = -1;  // the first of the two tubes being edited (their lights blink), -1 = all of them
constexpr uint8_t CH_B = 0x7C, CH_U = 0x3E, CH_L = 0x38, CH_H = 0x76;  // b, U, L, H on seven segments
uint8_t hh = 0, mm = 0, ss = 0;  // the local time on the display (locNow)
uint32_t lastInput = 0;
bool timeValid = false;
bool rtcOk = false;  // configure() went through (battery switchover set up)
Preferences prefs;

uint32_t saveAt = 0;  // settings changed with the buttons are saved 2 s after the last change (see saveIfDue)
void setGlow(int tube, uint32_t c, bool saveNow = true) {  // tube 0..DIGITS-1, or -1 for all
  for (int i = 0; i < DIGITS; ++i)
    if (tube < 0 || tube == i) glow[i] = c;
  if (saveNow) prefs.putBytes("glow", glow, sizeof glow);
  else saveAt = millis() + 2000;
}

void flash(int tube, uint32_t c, uint32_t ms) {
  flashColour = c;
  flashMask = tube < 0 ? 0xFF : 1u << tube;
  flashUntil = millis() + ms;
}

// The glow is dim (a few counts of the LED's 8 bits), so each channel is worked out in quarter counts and the
// fraction is spread over four frames: four times finer brightness and hue steps. A light that should be a quarter
// of a count is on for one frame in four, so the frames have to come fast or it flickers: at 5 ms a frame (a 50 Hz
// pattern) dim colours visibly did. At 1 ms the pattern repeats 250 times a second. (The LED's own PWM is fixed inside
// it and far faster; this is the only flicker there is to tune.)
uint32_t ledFrames = 0;  // frames worked out so far, for "?"
void updateLeds(uint32_t now) {
  static uint32_t last = 0;
  static uint8_t phase = 0;
  static const uint8_t DITHER[4] = {0, 2, 1, 3};
  uint32_t us = micros();
  if (us - last < 1000) return;
  last = us;
  ++phase;
  ++ledFrames;
  bool blinkOn = ((now / 250) & 1) == 0;
  bool flashing = flashMask && int32_t(flashUntil - now) > 0;
  uint32_t px[DIGITS];
  for (int i = 0; i < DIGITS; ++i) {
    uint32_t c = glow[i];
    uint32_t n = ledN;  // level on the L scale: the saved glow at ledN, everything else at LED_FX or LED_CAP
    if (mode != Mode::Run) {
      bool editing = setFirst < 0 || i == setFirst || i == setFirst + 1;
      c = editing ? (blinkOn ? 0x0040FF : 0) : 0;
      n = LED_FX;
    } else if (flashing && (flashMask >> i & 1)) {
      c = blinkOn ? flashColour : 0;
      n = LED_CAP;
    } else if (fxLedOn) {
      c = fxLed[i];
      n = LED_CAP;
    } else if (page == Page::LightShow) {
      c = hueColour((now / 8 + i * 45) % 360);  // a rainbow across the eight lights, moving 125 degrees a second
      n = LED_FX;
    }
    uint32_t out = 0;
    if (tubesOn) {
      for (int sh = 16; sh >= 0; sh -= 8) {
        uint32_t q = ((c >> sh) & 0xFF) * LED_MAX * 4 * (n * ledBoost) * (n * ledBoost) / (255u * 10000u);  // quarter counts
        out |= min<uint32_t>((q + DITHER[(phase + i) & 3]) >> 2, 255) << sh;
      }
    }
    px[i] = out;
  }
  leds::show(px);
}

void applyBrightness() {
  for (int d = 0; d < DIGITS; ++d) {
    onQ[d] = (LEVEL_TICKS[level] * 2 * fxBright[d] + 127) / 255;
    ghostQ[d] = (LEVEL_TICKS[level] * 2 * fxFaintBright[d] + 127) / 255;
    ghost[d] = fxFaint[d];
  }
}
void setBrightness(int l) {
  level = constrain(l, 1, 9);
  applyBrightness();
  saveAt = millis() + 2000;
}

// Night-off window (hours, local time): filaments off, display blanked, lights dark. The tube supply stays on (~4 mA
// idle): the HV5812 wants VPP >= VDD while it is powered, and BLANK alone keeps every output low.
uint8_t nightFrom = 0, nightTo = 0;  // the hours the tubes rest; equal = never, which is the default
bool isNight(uint8_t h) {
  if (nightFrom == nightTo) return false;
  return nightFrom < nightTo ? (h >= nightFrom && h < nightTo) : (h >= nightFrom || h < nightTo);
}
void applyPower(bool on) {
  if (on == tubesOn) return;
  if (!on) {
    tubesOn = false;
    pinHi(pin::BLANK);
    digitalWrite(pin::FIL_EN, LOW);
  } else {
    digitalWrite(pin::FIL_EN, HIGH);  // let the filaments warm up before the digits light
    delay(200);
    tubesOn = true;
  }
}

// A character's segments. Where one case of a letter reads clearly worse than the other, the better one is used
// whatever the text says: a small g is a 9, a small l is an I, a capital R, N or Q is a box with a piece missing,
// small m and w are the same shape (their capitals at least differ), and E and A beat their small forms. See the table of grades in TUNING.md.
uint8_t glyph(char c) {
  switch (c) {
    case 'g': c = 'G'; break;
    case 'R': c = 'r'; break;
    case 'N': c = 'n'; break;
    case 'Q': c = 'q'; break;
    case 'm': c = 'M'; break;
    case 'w': c = 'W'; break;
    case 'l': c = 'L'; break;
    case 'e': c = 'E'; break;
    case 'a': c = 'A'; break;
  }
  return c >= 32 && uint8_t(c) < 128 ? SEG7_ASCII[c - 32] : 0;
}
void setFrame(const uint8_t *f) { for (int k = 0; k < DIGITS; ++k) frame[k] = f[k]; }
// text centred on the tubes (up to eight characters)
void textFrame(uint8_t *f, const char *t) {
  int n = strlen(t), at = max(0, (DIGITS - n) / 2);
  memset(f, 0, DIGITS);
  for (int k = 0; k < n && at + k < DIGITS; ++k) f[at + k] = glyph(t[k]);
}
// A text longer than the tubes. Its beginning stands still first, long enough for the eyes to find it and start
// reading; then it moves one tube per step until its end is on the tubes, which stands still again. ms = time since
// the text appeared; marqueeMs() is how long the whole thing takes. A text that fits is simply centred.
constexpr int MARQUEE_HOLD_MS = 1000, MARQUEE_END_MS = 800;
void marqueeFrame(uint8_t *f, const char *t, int ms, int stepMs) {
  int n = strlen(t);
  if (n <= DIGITS) { textFrame(f, t); return; }
  int shift = constrain((ms - MARQUEE_HOLD_MS) / stepMs, 0, n - DIGITS);
  for (int k = 0; k < DIGITS; ++k) f[k] = glyph(t[shift + k]);
}
int marqueeMs(const char *t, int stepMs) {
  int over = max(0, int(strlen(t)) - DIGITS);
  return MARQUEE_HOLD_MS + over * stepMs + MARQUEE_END_MS;
}
// a number, right-aligned, no leading zeros
void numberFrame(uint8_t *f, uint32_t v) {
  memset(f, 0, DIGITS);
  int i = DIGITS - 1;
  do { f[i--] = FONT[v % 10]; v /= 10; } while (v && i >= 0);
}
// the time as HH-MM-SS; in 12-hour mode without a leading zero and with the last decimal point lit for PM
void clockFrame(uint8_t *f, int h, int m, int sec, bool h12) {
  bool pm = h >= 12;
  if (h12) h = h % 12 ? h % 12 : 12;
  const uint8_t t[DIGITS] = {uint8_t(h12 && h < 10 ? 0 : FONT[h / 10]), FONT[h % 10], SEG_G, FONT[m / 10], FONT[m % 10], SEG_G,
                             FONT[sec / 10], uint8_t(FONT[sec % 10] | (h12 && pm ? SEG_DP : 0))};
  memcpy(f, t, DIGITS);
}
void timeFrame(uint8_t *f) { clockFrame(f, hh, mm, ss, hours12); }
// the date as DD-MM-YY, or MM-DD-YY where the month comes first
void dateFrame(uint8_t *f, const DateTime &t, bool mdy) {
  int a = mdy ? t.mo : t.d, b = mdy ? t.d : t.mo, yy = t.y % 100;
  const uint8_t d[DIGITS] = {FONT[a / 10], FONT[a % 10], SEG_G, FONT[b / 10], FONT[b % 10], SEG_G, FONT[yy / 10], FONT[yy % 10]};
  memcpy(f, d, DIGITS);
}
// the running clock; it blinks until the time has been set once
void showClock(uint32_t now) {
  uint8_t f[DIGITS];
  timeFrame(f);
  if (!timeValid && (now / 250) & 1) memset(f, 0, DIGITS);
  setFrame(f);
}
// set mode: the zone's region and city, then the date, then the time (24-hour), the field being set blinking. A name
// stands still instead (it may be passing through, and a text that moves and blinks cannot be read): a long one for
// a second, then it moves along to its end, stands there and starts again. The lights under it blink all the same.
void showSet(uint32_t now) {
  uint8_t f[DIGITS];
  bool mdy = monthFirstIn(editZone), off = (now / 250) & 1;
  if (field <= F_CITY) {
    char name[24];
    if (field == F_REGION) tz::capitals(tz::REGION[editRegion], name, sizeof name);
    else tz::shown(editZone, name, sizeof name);
    marqueeFrame(f, name, (now - editSince) % marqueeMs(name, 250), 250);
    setFirst = -1;
  } else if (field == F_H12) {
    textFrame(f, editH12 ? "12 H" : "24 H");
    setFirst = -1;
    if (off) memset(f, 0, DIGITS);
  } else {
    if (field <= F_DAY) {
      dateFrame(f, edit, mdy);
      setFirst = field == F_YEAR ? 6 : (field == F_MONTH) == mdy ? 0 : 3;
    } else {
      clockFrame(f, edit.h, edit.mi, 0, false);
      setFirst = field == F_HOUR ? 0 : 3;
    }
    if (off) f[setFirst] = f[setFirst + 1] = 0;
  }
  setFrame(f);
}

// number v right-aligned with a letter on the left tube; tenths puts the decimal point before the last digit
void showValue(uint8_t letter, int v, bool tenths = false) {
  uint8_t f[DIGITS] = {letter};
  int i = DIGITS - 1;
  do { f[i--] = FONT[v % 10]; v /= 10; } while ((v > 0 || (tenths && i > DIGITS - 3)) && i > 1);
  if (tenths) f[DIGITS - 2] |= SEG_DP;
  for (int k = 0; k < DIGITS; ++k) frame[k] = f[k];
}

// one segment (or decimal point) of one tube changes every 40 ms
void sparkle(uint32_t now) {
  static uint32_t next = 0;
  static uint8_t f[DIGITS];
  if (int32_t(now - next) >= 0) {
    next = now + 40;
    f[random(DIGITS)] ^= 1u << random(8);
  }
  for (int k = 0; k < DIGITS; ++k) frame[k] = f[k];
}

// ---------------------------------------------------------------- effects
// Each one fills frame[] and may set fxBright[] (per-tube share of the brightness) and fxLed[] (the lights).
uint32_t dimmed(uint32_t c, int share) {  // share 0..255
  share = constrain(share, 0, 255);
  return rgb((c >> 16 & 0xFF) * share / 255, (c >> 8 & 0xFF) * share / 255, (c & 0xFF) * share / 255);
}

// A rocket runs along the bottom of the tubes from one end, then bursts: all segments at the centre, spreading
// outwards one tube every 80 ms, breaking up into random segments and fading over about a second.
void fireworks(uint32_t now) {
  static uint8_t phase = 2, tw[DIGITS];
  static uint32_t t0 = 0, until = 0, twinkleAt = 0;
  static int8_t from = 0, centre = 3;
  static uint16_t hue = 0;
  uint8_t f[DIGITS] = {};
  fxLedOn = true;
  for (auto &c : fxLed) c = 0;
  if (int32_t(now - twinkleAt) >= 0) { twinkleAt = now + 60; for (auto &x : tw) x = random(128); }
  if (phase == 2 && int32_t(now - until) >= 0) {
    phase = 0; t0 = now;
    from = random(2) ? 0 : DIGITS - 1; centre = 1 + random(DIGITS - 2); hue = random(360);
  }
  uint32_t age = now - t0;
  if (phase == 0) {
    int dist = abs(centre - from);
    if (age >= 70u * dist + 70) { phase = 1; t0 = now; age = 0; }
    else {
      int pos = constrain(from + (centre > from ? 1 : -1) * int(age / 70), 0, DIGITS - 1);
      f[pos] = 0x08;  // segment d
      fxBright[pos] = 110;
      fxLed[pos] = dimmed(0xFFB060, 90);
    }
  }
  if (phase == 1) {
    bool alive = false;
    for (int i = 0; i < DIGITS; ++i) {
      int dist = abs(i - centre);
      int local = int(age) - dist * 80;
      int inten = 255 - local * 255 / 1100;
      if (local < 0 || inten <= 0) continue;
      alive = true;
      inten = inten * inten / 255;  // quick at first, with a long tail
      f[i] = local < 130 ? 0x7F : local < 500 ? (tw[i] | tw[(i + 3) % DIGITS]) & 0x7F : tw[i] & tw[(i + 1) % DIGITS] & 0x7F;
      fxBright[i] = max(inten, 30);
      fxLed[i] = (dist == 0 && local < 60) ? 0xFFFFFF : dimmed(hueColour(hue + dist * 12), inten);
    }
    if (!alive && age > 200) { phase = 2; until = now + 300 + random(700); }
  }
  setFrame(f);
}

// brightness as a wave travelling from left to right over whatever the display shows
void wave(uint32_t now) {
  for (int i = 0; i < DIGITS; ++i) {
    float sn = 0.5f + 0.5f * sinf(2 * PI * ((now % 1400) / 1400.0f - i / 8.0f));
    fxBright[i] = 20 + int(235 * sn * sn);
  }
}

// drops fall through each tube (a, a side segment, g, the other half of that side, d) and splash blue underneath
void rain(uint32_t now) {
  static uint32_t next = 0;
  static uint8_t stage[DIGITS], side[DIGITS];  // stage 0 = no drop, 1..5 = falling, 6 = splash
  static const uint8_t LEFT[5] = {0x01, 0x20, 0x40, 0x10, 0x08}, RIGHT[5] = {0x01, 0x02, 0x40, 0x04, 0x08};
  if (int32_t(now - next) >= 0) {
    next = now + 85;
    for (int i = 0; i < DIGITS; ++i) {
      if (stage[i]) { if (++stage[i] > 6) stage[i] = 0; }
      else if (random(12) == 0) { stage[i] = 1; side[i] = random(2); }
    }
  }
  uint8_t f[DIGITS] = {};
  fxLedOn = true;
  for (int i = 0; i < DIGITS; ++i) {
    if (stage[i] >= 1 && stage[i] <= 5) f[i] = (side[i] ? RIGHT : LEFT)[stage[i] - 1];
    fxLed[i] = stage[i] == 5 ? dimmed(0x00A0FF, 255) : stage[i] == 6 ? dimmed(0x00A0FF, 90) : 0;
  }
  setFrame(f);
}

// Paths a snake can take over the display, as (tube, segment) cells.
struct Cell { uint8_t tube, sg; };
constexpr uint8_t SA = 0x01, SB = 0x02, SC = 0x04, SD = 0x08, SE = 0x10, SF = 0x20;
constexpr int N_RING = 20, N_EIGHT = 36, N_ZIGZAG = 48;
Cell RING[N_RING], EIGHT[N_EIGHT], ZIGZAG[N_ZIGZAG];
void buildPaths() {
  auto put = [](Cell *path, int &n, int tube, uint8_t sg) { path[n++] = {uint8_t(tube), sg}; };
  int n = 0;  // round the outside: along the top, down the right, back along the bottom, up the left
  for (int i = 0; i < DIGITS; ++i) put(RING, n, i, SA);
  put(RING, n, 7, SB); put(RING, n, 7, SC);
  for (int i = DIGITS - 1; i >= 0; --i) put(RING, n, i, SD);
  put(RING, n, 0, SE); put(RING, n, 0, SF);
  n = 0;  // a figure of eight lying over the whole display: round the top half, then the bottom half, both through the middle
  for (int i = 0; i < DIGITS; ++i) put(EIGHT, n, i, SA);
  put(EIGHT, n, 7, SB);
  for (int i = DIGITS - 1; i >= 0; --i) put(EIGHT, n, i, SEG_G);
  put(EIGHT, n, 0, SE);
  for (int i = 0; i < DIGITS; ++i) put(EIGHT, n, i, SD);
  put(EIGHT, n, 7, SC);
  for (int i = DIGITS - 1; i >= 0; --i) put(EIGHT, n, i, SEG_G);
  put(EIGHT, n, 0, SF);
  n = 0;  // like the game: down the left of a tube, across its bottom, up its right, on to the next; home along the middle
  for (int i = 0; i < DIGITS; ++i) { put(ZIGZAG, n, i, SF); put(ZIGZAG, n, i, SE); put(ZIGZAG, n, i, SD); put(ZIGZAG, n, i, SC); put(ZIGZAG, n, i, SB); }
  for (int i = DIGITS - 1; i >= 0; --i) put(ZIGZAG, n, i, SEG_G);
}

// six segments in a row following one of the paths, a new path every nine seconds
void snake(uint32_t now) {
  static const struct { const Cell *path; int n; } PATHS[3] = {{RING, N_RING}, {ZIGZAG, N_ZIGZAG}, {EIGHT, N_EIGHT}};
  const auto &pa = PATHS[(now / 9000) % 3];
  uint8_t f[DIGITS] = {};
  int head = (now / 55) % pa.n;
  for (int j = 0; j < 6; ++j) {
    const Cell &c = pa.path[(head - j + pa.n) % pa.n];
    f[c.tube] |= c.sg;
  }
  setFrame(f);
}

// the digits in f spin and lock in one by one from the left, 180 ms a tube, starting at t0; false once all have locked
constexpr uint32_t SPIN_MS = 180 * DIGITS;
bool spinIn(uint8_t *f, uint32_t now, uint32_t t0) {
  int locked = (now - t0) / 180;
  if (locked >= DIGITS) return false;
  for (int i = locked; i < DIGITS; ++i) if (i != 2 && i != 5) f[i] = FONT[(now / 45 * (i + 3) + i) % 10];
  return true;
}

// the time; at every tenth second all the digits spin and lock in
void slots(uint32_t now) {
  static uint32_t spin = 0;
  static uint8_t lastS = 255;
  if (ss != lastS && ss % 10 == 0) spin = now | 1;
  lastS = ss;
  uint8_t f[DIGITS];
  timeFrame(f);
  if (spin && !spinIn(f, now, spin)) spin = 0;
  setFrame(f);
}

// Striking the hour (clock page): the new time spins in, then one strike per hour (1..12): a pulse of gold light that
// spreads from the middle, the tubes brightening with it. chimeMode 2 does it every minute, to show it off.
uint8_t chimeMode = 1;  // 0 never, 1 on the hour, 2 every minute; saved

// Countdown face: "Seconds until Christmas 2026" stands, then scrolls through the tubes, then the seconds left count down for 20 s,
// and so on. Where the month comes first (USA) it aims at Christmas Day 00:00, elsewhere at Christmas Eve 18:00.
// While it is Christmas (see christmasNow) it plays the Christmas scenes in a loop; after that it aims at next year.
bool christmasNow();
void christmasLoop(uint32_t now);
// seconds from now to the Christmas the countdown aims at (Christmas Eve 18:00; where the month comes first,
// Christmas Day 00:00), this year's or, once that has passed, next year's; year: which one
int32_t secondsToChristmas(int *year = nullptr) {
  bool us = monthFirst();
  DateTime target{locNow.y, 12, int8_t(us ? 25 : 24), int8_t(us ? 0 : 18), 0, 0};
  int32_t left = secondsBetween(locNow, target);
  if (left <= 0) { ++target.y; left = secondsBetween(locNow, target); }
  if (year) *year = target.y;
  return left;
}
int32_t secondsToNewYear() {  // what is left of the year. Filming before Christmas Day: as if it were that day already
  DateTime target{int16_t(locNow.y + 1), 1, 1, 0, 0, 0}, from = locNow;
  if (filming && from.mo == 12 && from.d < 25) from.d = 25;
  return secondsBetween(from, target);
}
void countdown(uint32_t now) {
  if (FEAT_XMAS_ON_FACES && christmasNow()) { christmasLoop(now); return; }
  int year;
  int32_t left = secondsToChristmas(&year);
  char text[40];
  snprintf(text, sizeof text, "Seconds until Christmas %d", year);
  uint32_t scroll = marqueeMs(text, 250), ph = (now - pageSince) % (scroll + 20000);
  uint8_t f[DIGITS];
  if (ph < scroll) marqueeFrame(f, text, ph, 250);
  else numberFrame(f, left);
  setFrame(f);
}
void hourChime(uint32_t now) {
  static uint32_t t0 = 0;
  static uint8_t lastS = 255, strikes = 0;
  if (ss != lastS && ss == 0 && timeValid && (chimeMode == 2 || (chimeMode == 1 && mm == 0))) {
    t0 = now | 1;
    strikes = hh % 12 ? hh % 12 : 12;
  }
  lastS = ss;
  if (!t0) return;
  uint8_t f[DIGITS];
  timeFrame(f);
  uint32_t t = now - t0;
  if (!spinIn(f, now, t0)) {
    t -= SPIN_MS;
    if (t >= 450u * strikes) { t0 = 0; return; }
    int x = t % 450;
    for (int i = 0; i < DIGITS; ++i) {
      int xi = x - int(fabsf(i - 3.5f) * 25);
      float e = xi < 0 ? 0.0f : expf(-xi / 140.0f);
      fxBright[i] = 80 + int(175 * e);
      fxLed[i] = dimmed(0xFFA020, int(255 * e));
    }
  } else {
    for (auto &c : fxLed) c = 0;
    fxLed[min<int>(t / 180, DIGITS - 1)] = dimmed(0xFFA020, 200);  // a light under the tube that is locking in
  }
  fxLedOn = true;
  setFrame(f);
}

// ---------------------------------------------------------------- the shows
// Two shows built from the same scenes. The story of both: a cold clock struggles into life, and the time is the
// finale. Each scene gets its own time t (ms) and length, builds the frame in f[], per-tube brightness in bright[] and
// the lights with led().
//   the ceremony (30 s):   overture, spin-up, race, black, the time and its coda
//   the grand show (92 s): overture, fireflies, rope, rain and lightning, snake, rave, fireworks, embers, the heartbeat
//                          again, spin-up, race, black, the time and its coda
namespace acts {
constexpr uint32_t EMBER = 0xFF1800, WARM = 0xFF7010;
const uint8_t LOOP[6] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20};  // a b c d e f: round the outside of a digit
uint32_t t0 = 0;         // millis() | 1 when the running show began; 0 = the next call starts one
uint32_t twinkleAt = 0;
uint8_t tw[DIGITS], tw2[DIGITS];  // fresh random numbers every few tens of ms
bool lit[DIGITS];                 // true three times out of four
uint8_t f[DIGITS], bright[DIGITS];
uint8_t faintSeg[DIGITS], faintB[DIGITS];  // a second, fainter set of segments in each tube, with a brightness of its own

float pulse(int x, float tau = 130.0f) { return x < 0 ? 0.0f : expf(-x / tau); }
uint32_t hash(uint32_t a, uint32_t b) {
  uint32_t h = (a + 1) * 2654435761u ^ (b + 7) * 40503u;
  h ^= h >> 13; h *= 0x5bd1e995u;
  return h ^ h >> 15;
}
void led(int i, uint32_t c) {  // add a light: in each channel the brighter one wins
  uint32_t o = fxLed[i];
  fxLed[i] = rgb(max(o >> 16 & 0xFF, c >> 16 & 0xFF), max(o >> 8 & 0xFF, c >> 8 & 0xFF), max(o & 0xFF, c & 0xFF));
}
void seg(int i, uint8_t sg, int b) {  // add segments to a tube: the brighter contribution sets its brightness
  f[i] |= sg;
  bright[i] = max<int>(bright[i], constrain(b, 0, 255));
}
void faint(int i, uint8_t sg, int b) {  // the same in the tube's fainter set
  faintSeg[i] |= sg;
  faintB[i] = max<int>(faintB[i], constrain(b, 0, 255));
}
void flicker(int i, int b, int ledShare) {  // a tube trying to start: a few segments, some of the time
  if (!lit[i] || b <= 0) return;
  seg(i, (tw[i] & 0x7F) ? (tw[i] & 0x7F) : SEG_G, b);
  led(i, dimmed(WARM, ledShare));
}

// Overture, 15.5 s. Dark; an ember: one red light beats slowly under the middle tubes, a segment glimmers with each
// beat. Three attempts to catch, each longer, wider and brighter; two gutter out, the heartbeat quickens, the third
// leaves the two middle tubes holding. The glow spreads outwards pair by pair while the lights turn from ember to the
// clock's own colour, and all eight tubes hold and swell once.
void overture(int t, int, bool) {
  constexpr int T_EMBER = 1200, T_TRY1 = 4500, T_TRY2 = 6300, T_TRY3 = 8400, T_HOLD = 9800, T_SPREAD = 10500,
                T_CALM = 14000, T_END = 15500;
  if (t < T_EMBER) return;
  if (t < T_SPREAD) {
    int period = t < T_TRY1 ? 1500 : t < T_TRY3 ? 1100 : 800;
    int ph = (t - T_EMBER) % period;
    float e = max(pulse(ph), 0.7f * pulse(ph - 260));
    led(3, dimmed(EMBER, int(230 * e)));
    if (t >= T_TRY1) led(4, dimmed(EMBER, int(230 * e)));
    if (t < T_TRY1 && e > 0.55f) seg(3, SEG_G, 45);
    auto attempt = [&](int start, int burn, int fade, int lo, int hi, int peak) {
      int local = t - start;
      if (local < 0 || local >= burn + fade) return;
      int b = local < burn ? 35 + (peak - 35) * local / burn : peak * (burn + fade - local) / fade;
      for (int i = lo; i <= hi; ++i) flicker(i, b, b);
    };
    attempt(T_TRY1, 700, 500, 3, 3, 90);
    attempt(T_TRY2, 1000, 600, 3, 4, 130);
    attempt(T_TRY3, T_HOLD - T_TRY3, 700, 2, 5, 170);
    if (t >= T_HOLD) {
      for (int i = 3; i <= 4; ++i) { f[i] = 0x7F; bright[i] = 115; fxLed[i] = dimmed(WARM, 130); }
    }
    return;
  }
  constexpr int SPREAD = T_CALM - T_SPREAD;
  int p = min(t - T_SPREAD, SPREAD);
  int base = 115 + 35 * p / SPREAD;
  int hue = 22 + (int(ledHue) - 22) * p / SPREAD;
  int share = 130 + (FX_STEADY - 130) * p / SPREAD;
  if (t >= T_CALM) {
    float sw = sinf(PI * (t - T_CALM) / float(T_END - T_CALM));
    base += int(70 * sw);
    share += int((255 - FX_STEADY) * 0.6f * sw);
  }
  static const int CATCH[4] = {-100000, 200, 1300, 2200};  // ms after T_SPREAD at which each pair out from the middle catches
  for (int i = 0; i < DIGITS; ++i) {
    int local = t - T_SPREAD - CATCH[i < 4 ? 3 - i : i - 4];
    if (local < 0) continue;
    if (local < 500) flicker(i, base * (40 + 60 * local / 500) / 100, share);
    else { f[i] = 0x7F; bright[i] = base; fxLed[i] = dimmed(hueColour(hue), share); }
  }
}

// Fireflies: nothing but the decimal points. A few blink here and there, then they gather into one that runs to and
// fro along the tubes, faster each time.
void fireflies(int t, int, bool) {
  constexpr int T_RUN = 2400;
  if (t < T_RUN) {
    for (int i = 0; i < DIGITS; ++i)
      if (hash(t / 180, i) % 5 == 0) { seg(i, SEG_DP, 200); led(i, dimmed(0xC0FF40, 140)); }
    return;
  }
  float sec = (t - T_RUN) / 1000.0f;
  float ph = fmodf(4 * sec + 2.2f * sec * sec, 14.0f);
  int i = int(roundf(ph < 7 ? ph : 14 - ph));
  seg(i, SEG_DP, 255);
  led(i, dimmed(0xC0FF40, 255));
}

// Rope: one horizontal segment per tube, low, middle or high, drawing a wave that travels along the tubes and speeds
// up; the lights follow in blues.
void rope(int t, int dur, bool) {
  float turns = t / 1300.0f + float(t) * t / (dur * 2600.0f);
  int fade = min(min(255, 60 + t * 195 / 600), max(0, (dur - t) * 255 / 400));
  for (int i = 0; i < DIGITS; ++i) {
    int lvl = int(roundf(1.0f + sinf(2 * PI * (turns - i / 8.0f))));
    seg(i, lvl <= 0 ? 0x08 : lvl == 1 ? SEG_G : 0x01, 20 + fade * 190 / 255);
    led(i, dimmed(hueColour(215 - 30 * lvl), FX_STEADY * fade / 255));
  }
}

// Rain: a few drops, then more and faster until it pours, each ending in a splash on the decimal point; three strokes
// of lightning near the end.
void rain(int t, int dur, bool enter) {
  static uint8_t stage[DIGITS], side[DIGITS];
  static int next;
  static const uint8_t LEFT[5] = {0x01, 0x20, 0x40, 0x10, 0x08}, RIGHT[5] = {0x01, 0x02, 0x40, 0x04, 0x08};
  if (enter) { memset(stage, 0, sizeof stage); next = 0; }
  int p = t * 100 / dur;
  if (t >= next) {
    next = t + 95 - 45 * p / 100;
    for (int i = 0; i < DIGITS; ++i) {
      if (stage[i]) { if (++stage[i] > 6) stage[i] = 0; }
      else if (int(random(100)) < 5 + 45 * p / 100) { stage[i] = 1; side[i] = random(2); }
    }
  }
  for (int i = 0; i < DIGITS; ++i) {
    if (stage[i] >= 1 && stage[i] <= 5) seg(i, (side[i] ? RIGHT : LEFT)[stage[i] - 1], 140 + p);
    if (stage[i] == 6) seg(i, SEG_DP, 255);  // the splash
    if (stage[i] >= 5) led(i, dimmed(0x00A0FF, stage[i] == 5 ? 255 : 90));
  }
  int r = dur - t;
  if ((r < 1500 && r >= 1440) || (r < 1300 && r >= 1200) || (r < 500 && r >= 380)) {
    for (int i = 0; i < DIGITS; ++i) { f[i] = 0x7F; bright[i] = 255; fxLed[i] = 0xFFFFFF; }
  }
}

// Snake, in three parts: it zigzags through the tubes like the game (down one side, across, up the other, on to the
// next), sweeps a figure of eight over the whole display, then circles the outside faster and longer every lap until
// it bites its own tail and the closed ring flashes.
void snake(int t, int dur, bool) {
  constexpr int T_EIGHT = 3500, T_RING = 7000;
  if (t < T_RING) {
    bool zig = t < T_EIGHT;
    const Cell *path = zig ? ZIGZAG : EIGHT;
    int n = zig ? N_ZIGZAG : N_EIGHT;
    float sec = (zig ? t : t - T_EIGHT) / 1000.0f;
    int head = int(16 * sec + 3 * sec * sec);
    for (int j = 0; j < 6; ++j) {
      const Cell &c = path[((head - j) % n + n) % n];
      seg(c.tube, c.sg, j == 0 ? 255 : 200);
      led(c.tube, dimmed(zig ? 0x40FF20 : 0xFFB000, j == 0 ? 255 : 110));
    }
    return;
  }
  t -= T_RING;
  dur -= T_RING;
  float sec = t / 1000.0f;
  int head = int(7 * sec + 2.4f * sec * sec);
  int len = min(N_RING, 3 + 17 * t / (dur - 800));
  bool on = len < N_RING || ((t / 60) & 1);
  for (int j = 0; j < len; ++j) {
    const Cell &c = RING[((head - j) % N_RING + N_RING) % N_RING];
    if (on) seg(c.tube, c.sg, j == 0 ? 255 : 200);
    led(c.tube, dimmed(0x40FF20, j == 0 ? 255 : 110));
  }
}

// Rave, 128 beats a minute, four beats each: odd and even tubes take turns; an equaliser with three bars a tube; a
// bright spot sweeping to and fro; a roll that doubles its flashes every beat; black; then the drop.
void rave(int t, int, bool) {
  constexpr int BEAT = 469;
  int b = t / BEAT, x = t % BEAT;
  float e = pulse(x, 160.0f);
  int pb = 110 + int(145 * e);
  if (b < 4) {
    for (int i = 0; i < DIGITS; ++i) {
      bool on = (i + b) & 1;
      if (on) seg(i, 0x7F, pb);
      led(i, dimmed(on ? 0xFF00C0 : 0x00C0FF, on ? 90 + int(165 * e) : 60));
    }
  } else if (b < 8) {
    int hb = t / (BEAT / 2);
    for (int i = 0; i < DIGITS; ++i) {
      int lvl = 1 + hash(hb, i) % 3;
      seg(i, lvl == 1 ? 0x08 : lvl == 2 ? 0x48 : 0x49, pb);
      led(i, dimmed(hueColour(lvl == 1 ? 120 : lvl == 2 ? 55 : 0), 110 + int(145 * e)));
    }
  } else if (b < 12) {
    float ph = (t % (2 * BEAT)) / float(BEAT);
    float pos = (ph < 1 ? ph : 2 - ph) * 7;
    for (int i = 0; i < DIGITS; ++i) {
      int v = 255 - int(fabsf(i - pos) * 120);
      if (v > 0) { seg(i, 0x7F, v); led(i, dimmed(0xFF0010, v)); }
    }
  } else if (b < 16) {
    int sub = BEAT / (2 << (b - 12));
    if (x % sub < sub / 2) for (int i = 0; i < DIGITS; ++i) { seg(i, 0xFF, 255); led(i, 0xFFFFFF); }
  } else {
    if (t - 16 * BEAT < 350) return;  // black before the drop
    int hb = t / (BEAT / 2);
    for (int i = 0; i < DIGITS; ++i) {
      seg(i, FONT[hash(hb, i) % 10], 140 + int(115 * e));
      led(i, x < 50 ? 0xFFFFFF : dimmed(hueColour((b * 67 + i * 45) % 360), 120 + int(135 * e)));
    }
  }
}

// Fireworks: single rockets at first, then shells overlapping, then a barrage that bursts where it stands with
// crackle underneath, and one last shell over the whole display.
struct Shell { int t0; int8_t from, centre; uint16_t hue; bool live; };
void fireworks(int t, int dur, bool enter) {
  static Shell sh[4];
  static int nextAt;
  constexpr int FINAL = 1600;
  if (enter) { for (auto &c : sh) c.live = false; nextAt = 300; }
  int p = t * 100 / dur;
  if (t >= nextAt && t < dur - FINAL - 300) {
    Shell *n = &sh[0];
    for (auto &c : sh) {
      if (!c.live) { n = &c; break; }
      if (c.t0 < n->t0) n = &c;
    }
    n->t0 = t; n->live = true; n->hue = random(360);
    n->centre = p < 60 ? 1 + random(DIGITS - 2) : random(DIGITS);
    n->from = p < 60 ? (random(2) ? 0 : DIGITS - 1) : n->centre;
    nextAt = t + 1700 - 1450 * p / 100 + random(250);
  }
  for (int k = 0; k < 4; ++k) {
    Shell &c = sh[k];
    if (!c.live) continue;
    int age = t - c.t0, dist = abs(c.centre - c.from), climb = dist ? 70 * dist + 70 : 0;
    if (age < climb) {
      int pos = constrain(c.from + (c.centre > c.from ? 1 : -1) * (age / 70), 0, DIGITS - 1);
      seg(pos, 0x08, 110);
      led(pos, dimmed(0xFFB060, 90));
      continue;
    }
    age -= climb;
    bool alive = false;
    for (int i = 0; i < DIGITS; ++i) {
      int d = abs(i - c.centre), local = age - d * 80, inten = 255 - local * 255 / 1100;
      if (local < 0 || inten <= 0) continue;
      alive = true;
      inten = inten * inten / 255;
      uint8_t a = tw[(i + k) % DIGITS], o = tw2[(i + 2 * k + 1) % DIGITS];
      seg(i, local < 130 ? 0x7F : local < 500 ? (a | o) & 0x7F : a & o & 0x7F, max(inten, 30));
      led(i, (d == 0 && local < 60) ? 0xFFFFFF : dimmed(hueColour((c.hue + d * 12) % 360), inten));
    }
    if (!alive && age > 200) c.live = false;
  }
  if (p >= 72 && t < dur - FINAL) {
    for (int i = 0; i < DIGITS; ++i)
      if (lit[i]) { seg(i, tw2[i] & tw[i] & 0x7F, 210); led(i, dimmed(0xFFD080, 120)); }
  }
  if (t >= dur - FINAL) {
    int a = t - (dur - FINAL);
    for (int i = 0; i < DIGITS; ++i) {
      int local = a - int(fabsf(i - 3.5f) * 40), inten = 255 - local * 255 / (FINAL - 150);
      if (local < 0 || inten <= 0) continue;
      seg(i, local < 160 ? 0xFF : local < 700 ? (tw[i] | tw2[i]) & 0x7F : tw[i] & 0x7F, max(inten, 40));
      led(i, local < 160 ? 0xFFFFFF : dimmed(0xFFC040, inten));
    }
  }
}

// Embers: single segments glowing here and there, fewer and dimmer, almost to dark.
void embers(int t, int dur, bool) {
  int p = t * 100 / dur;
  for (int i = 0; i < DIGITS; ++i) {
    if (tw[i] % 100 >= 28 * (100 - p) / 100) continue;
    seg(i, 1u << (tw2[i] % 7), 150 - 110 * p / 100);
    led(i, dimmed(0xFF5010, 120 * (100 - p) / 100));
  }
}

// The heartbeat from the overture again, under the middle tubes, quickening from 1 to 3 beats a second while the
// tubes on either side join in.
void heart(int t, int dur, bool) {
  float sec = t / 1000.0f, d = dur / 1000.0f;
  float turns = 1.1f * sec + 0.95f * sec * sec / d, rate = 1.1f + 1.9f * sec / d;
  int x = int((turns - floorf(turns)) * 1000 / rate);
  float e = max(pulse(x, 110.0f), 0.6f * pulse(x - 180, 110.0f));
  int pairs = 1 + 3 * t / dur;
  for (int i = 0; i < DIGITS; ++i) {
    if ((i < 4 ? 3 - i : i - 4) >= pairs) continue;
    led(i, dimmed(EMBER, int(230 * e)));
    if (e > 0.5f) seg(i, t * 2 < dur ? SEG_G : 0x7F, 50 + 150 * t / dur);
  }
}

// Spin-up: a segment chases round each tube, slowly at first, then faster and brighter with a growing tail until it
// blurs; the lights turn into a racing rainbow.
void spin(int t, int dur, bool) {
  float revs = 2.885f * (powf(8.0f, t / float(dur)) - 1.0f);  // 1.5 turns a second at first, 12 at the end
  int step = int(revs * 6), n = 1 + t * 3 / dur;
  for (int i = 0; i < DIGITS; ++i) {
    for (int j = 0; j < n; ++j) {
      int k = i < 4 ? step + i - j : -step + i + j;  // the two halves turn against each other
      seg(i, LOOP[((k % 6) + 6) % 6], 150 + 105 * t / dur);
    }
    led(i, dimmed(hueColour((int(revs * 120) + i * 45) % 360), FX_STEADY + (255 - FX_STEADY) * t / dur));
  }
}

// The digits race, everything at full brightness.
void race(int, int, bool) {
  for (int i = 0; i < DIGITS; ++i) { seg(i, FONT[tw[i] % 10], 255); led(i, hueColour(tw[i] * 3 % 360)); }
}

// Black: the breath before.
void dark(int, int, bool) {}

// The time, all at once, in a flash of white light. Then the coda: the heartbeat that started the show has become the
// tick of the clock. With each of the next seconds the tubes and the lights pulse, each time more softly, until the
// clock is simply running; a decimal point runs along the tubes as a last bow.
void finale(int t, int dur, bool enter) {
  static uint8_t lastS;
  static int tickAt, ticks;
  constexpr int FLASH = 900, BOW = 900;
  if (enter) { lastS = ss; tickAt = -100000; ticks = 0; }
  timeFrame(f);
  if (ss != lastS) {
    lastS = ss;
    if (t > FLASH) { tickAt = t; ++ticks; }
  }
  float flash = expf(-t / 500.0f);
  float tick = ticks ? max(0.0f, 1.0f - (ticks - 1) * 0.2f) * pulse(t - tickAt, 220.0f) : 0.0f;
  // the tubes settle a little below full so the ticks can lift them, and are back at full for the bow
  int base = t < FLASH ? 255 : max(175, 255 - (t - FLASH) / 5);
  if (t > dur - BOW - 1200) base = min(255, base + (t - (dur - BOW - 1200)) / 5);
  int b = base + int((255 - base) * max(flash, tick));
  memset(bright, constrain(b, 0, 255), sizeof bright);
  int target = 255 * ledN * ledN / (LED_CAP * LED_CAP);  // the saved glow, as a share of LED_CAP
  float e = max(flash, 0.85f * tick);
  uint32_t to = flash > tick ? 0xFFFFFF : 0xFFC060;  // white for the flash, gold for the ticks
  for (int i = 0; i < DIGITS; ++i) {
    uint32_t g = glow[i];
    auto mix = [&](int sh) { int c = g >> sh & 0xFF; return c + int((int(to >> sh & 0xFF) - c) * e); };
    fxLed[i] = dimmed(rgb(mix(16), mix(8), mix(0)), target + int((255 - target) * e));
  }
  int bow = t - (dur - BOW);
  if (bow >= 0 && bow < DIGITS * 90) f[bow / 90] |= SEG_DP;
}

// ---- Christmas scenes
constexpr uint32_t X_RED = 0xFF0000, X_GREEN = 0x00FF00, X_GOLD = 0xFFB020, X_SNOW = 0xA0C8FF;

// Snow: flakes drift down through the segments, slowly; each one that lands stays as a lit decimal point, so the
// snow piles up along the bottom.
void snow(int t, int, bool enter) {
  static uint8_t stage[DIGITS], side[DIGITS], piled;
  static int next;
  static const uint8_t LEFT[5] = {0x01, 0x20, 0x40, 0x10, 0x08}, RIGHT[5] = {0x01, 0x02, 0x40, 0x04, 0x08};
  if (enter) { memset(stage, 0, sizeof stage); next = 0; piled = 0; }
  if (t >= next) {
    next = t + 170;
    for (int i = 0; i < DIGITS; ++i) {
      if (stage[i]) { if (++stage[i] > 5) { stage[i] = 0; piled |= 1u << i; } }
      else if (random(100) < 14) { stage[i] = 1; side[i] = random(2); }
    }
  }
  for (int i = 0; i < DIGITS; ++i) {
    if (stage[i]) seg(i, (side[i] ? RIGHT : LEFT)[stage[i] - 1], 210);
    if (piled >> i & 1) seg(i, SEG_DP, 255);
    led(i, dimmed(X_SNOW, stage[i] ? 220 : 70));
  }
}

// Candles: eight of them lit one after the other from the left, each flame flickering in warm light.
void candles(int t, int dur, bool) {
  int out = max(0, t - (dur - 500));  // all blown out together at the end
  for (int i = 0; i < DIGITS; ++i) {
    int local = t - i * 380;
    if (local < 0) continue;
    int fl = hash(t / 110, i) % 100;
    int b = (local < 150 ? 255 : 150 + fl) * (500 - out) / 500;
    seg(i, 0x30, b);
    led(i, dimmed(0xFF8A18, (local < 150 ? 255 : 120 + fl) * (500 - out) / 500));
  }
}

// "Merry Christmas" stands, then scrolls through the tubes; the lights are red and green, changing places.
void greeting(int t, int, bool) {
  marqueeFrame(f, "Merry Christmas", t, 250);
  memset(bright, 255, sizeof bright);
  for (int i = 0; i < DIGITS; ++i) led(i, dimmed(((i + t / 500) & 1) ? X_RED : X_GREEN, FX_STEADY));
}

// Candy cane: slanting stripes of segments run along the tubes, the lights red and white.
void candy(int t, int, bool) {
  static const uint8_t BAR[3] = {0x01, SEG_G, 0x08};
  int step = t / 160;
  for (int i = 0; i < DIGITS; ++i) {
    int k = ((i - step) % 3 + 3) % 3;
    seg(i, BAR[k], 230);
    led(i, k == 0 ? dimmed(0xFFFFFF, 200) : dimmed(X_RED, FX_STEADY));
  }
}

// The tree: three tiers of segments grow from the bottom, coloured baubles twinkle in the green, and the star lights
// at the top.
void tree(int t, int dur, bool) {
  constexpr int T_STAR = 2000;
  int fade = min(255, max(0, (dur - t) * 255 / 600));
  for (int i = 0; i < DIGITS; ++i) {
    uint8_t sg = 0x08;                                        // the bottom tier, all eight tubes
    if (t >= 600 && i >= 2 && i <= 5) sg |= SEG_G;            // the middle tier
    if (t >= 1200 && (i == 3 || i == 4)) sg |= 0x01;          // the top
    seg(i, sg, 200 * fade / 255);
    static const uint32_t BAUBLE[4] = {X_RED, X_GOLD, 0x2060FF, 0xFF30A0};
    uint32_t h = hash(t / 320, i);
    led(i, dimmed(h % 3 == 0 ? BAUBLE[(h >> 4) % 4] : X_GREEN, (h % 3 == 0 ? 255 : 110) * fade / 255));
  }
  if (t >= T_STAR) {  // the star: the decimal points of the two middle tubes and a gold flash that settles
    float e = 0.45f + 0.55f * pulse((t - T_STAR) % 1400, 300.0f);
    for (int i = 3; i <= 4; ++i) {
      f[i] |= SEG_DP;
      bright[i] = max<int>(bright[i], int(255 * e) * fade / 255);
      fxLed[i] = dimmed(0xFFE090, int(255 * e) * fade / 255);
    }
  }
}

struct Scene { void (*run)(int t, int dur, bool enter); int dur; };
const Scene CEREMONY[] = {{overture, 15500}, {spin, 4000}, {race, 1500}, {dark, 700}, {finale, 8000}};
const Scene GRAND[] = {{overture, 15500}, {fireflies, 5500}, {rope, 5000}, {rain, 6500}, {snake, 12000}, {rave, 10500},
                       {fireworks, 16500}, {embers, 3000}, {heart, 3500}, {spin, 4000}, {race, 1500}, {dark, 700},
                       {finale, 8000}};
// the Christmas show (43 s); its first six scenes also play one at a time as interludes and in a loop on the countdown
const Scene XMAS[] = {{snow, 7000}, {candles, 4500}, {greeting, 5750}, {candy, 4000}, {tree, 7500}, {fireworks, 6000},
                      {finale, 8000}};
constexpr int N_XMAS = sizeof XMAS / sizeof *XMAS, N_INTERLUDE = N_XMAS - 1;

#include "carol.h"  // A Christmas Carol: carol::SCENES, and the storyteller's tools
#include "match.h"  // The Little Match Girl: girl::SCENES
#include "grinch.h" // The Grinch: grinch::SCENES
#include "nut.h"    // The Nutcracker: nut::SCENES, and music played as light
#include "yule.h"   // the fireside, the snow globe, the Advent candles, the frosted pane, the sleigh: yule::PAGES

void wipe() {  // an empty picture to draw on
  memset(f, 0, sizeof f);
  memset(bright, 0, sizeof bright);
  memset(faintSeg, 0, sizeof faintSeg);
  memset(faintB, 0, sizeof faintB);
  fxLedOn = true;
  for (auto &c : fxLed) c = 0;
}
void hang() {  // and on to the tubes with it
  memcpy(fxBright, bright, sizeof bright);
  memcpy(fxFaint, faintSeg, sizeof faintSeg);
  memcpy(fxFaintBright, faintB, sizeof faintB);
  setFrame(f);
}

// plays a list of scenes from its start; false once it is over
int lastScene = -1;
bool playScenes(uint32_t now, const Scene *sc, int n) {
  int &last = lastScene;
  if (!t0) { t0 = now | 1; last = -1; }
  int t = int(now - t0), k = 0;
  while (k < n && t >= sc[k].dur) t -= sc[k++].dur;
  if (k >= n) { t0 = 0; return false; }
  bool enter = k != last;
  last = k;
  if (int32_t(now - twinkleAt) >= 0) {
    twinkleAt = now + (sc[k].run == embers ? 140 : (sc[k].run == race || sc[k].run == fireworks) ? 35 : 55);
    for (int i = 0; i < DIGITS; ++i) { tw[i] = random(128); tw2[i] = random(128); lit[i] = random(4) != 0; }
  }
  wipe();
  sc[k].run(t, sc[k].dur, enter);
  hang();
  return true;
}
// A page that has no end. run draws what it shows t ms after it was opened; poke: UP (1) or DOWN (-1) was pressed.
void ambient(uint32_t now, yule::Run run, int poke) {
  bool enter = !t0;
  if (enter) t0 = now | 1;
  wipe();
  run(now - t0 + 1, enter, poke);  // t0 is now or, to keep it from being 0, the millisecond after
  hang();
}
// moves the running show ms forwards (or back, to its beginning at most); the scene it lands in starts its own
// bookkeeping afresh
void skip(uint32_t now, int ms) {
  if (!t0) return;
  t0 = (now - max<int32_t>(int32_t(now - t0) + ms, 0)) | 1;
  lastScene = -1;
}
// the ceremony or the grand show
bool play(uint32_t now, bool grand) {
  return grand ? playScenes(now, GRAND, sizeof GRAND / sizeof *GRAND) : playScenes(now, CEREMONY, sizeof CEREMONY / sizeof *CEREMONY);
}
}  // namespace acts

// ---------------------------------------------------------------- Christmas
// While it is Christmas the clock celebrates on the time and datetime faces too: the lights under the tubes are red
// and green with a gold twinkle, snow drifts through the decimal points, every five minutes one of the Christmas
// scenes plays for a few seconds, and on the hour (so also at the very moment Christmas begins) the whole Christmas
// show plays in place of the strike. The countdown face plays the scenes in a loop.
bool christmasNow() {
  if (forceXmas) return true;
  if (!timeValid || locNow.mo != 12) return false;
  if (monthFirst()) return locNow.d == 25;                                     // the USA: Christmas Day
  return (locNow.d == 24 && locNow.h >= 18) || locNow.d == 25 || locNow.d == 26;  // Christmas Eve 18:00 to the second day
}
bool christmasShow(uint32_t now) { return acts::playScenes(now, acts::XMAS, acts::N_XMAS); }
bool christmasInterlude(uint32_t now, int k) { return acts::playScenes(now, &acts::XMAS[k % acts::N_INTERLUDE], 1); }
void christmasLoop(uint32_t now) { acts::playScenes(now, acts::XMAS, acts::N_INTERLUDE); }  // starts again by itself
bool carolShow(uint32_t now) { return acts::playScenes(now, acts::carol::SCENES, acts::carol::N); }
bool matchShow(uint32_t now) { return acts::playScenes(now, acts::girl::SCENES, acts::girl::N); }
bool grinchShow(uint32_t now) { return acts::playScenes(now, acts::grinch::SCENES, acts::grinch::N); }
bool nutShow(uint32_t now) { return acts::playScenes(now, acts::nut::SCENES, acts::nut::N); }
// red and green lights and snow in the decimal points, over whatever the face shows
void christmasDress(uint32_t now) {
  fxLedOn = true;
  for (int i = 0; i < DIGITS; ++i) {
    bool gold = acts::hash(now / 300, i) % 11 == 0;
    fxLed[i] = gold ? 0xFFD080 : dimmed(((i + now / 2500) & 1) ? acts::X_RED : acts::X_GREEN, FX_STEADY);
    if (acts::hash(now / 450, i + 40) % 5 == 0 && !(hours12 && i == DIGITS - 1)) frame[i] = frame[i] | SEG_DP;  // not the PM point
  }
}

// Tube supply. The TPS61170 scales its 1.229 V reference by the duty on CTRL (HV_EN), so +HV = 70.3 V x duty
// (R14/R15 = 562k/10k). It comes up at the full 70.3 V (R5 holds CTRL high through reset; BLANK keeps the tubes dark)
// and the firmware takes it to the saved setting. 100 kHz sits well above the loop crossover (~30 kHz), so FB sees
// <1 % ripple. The C3's LEDC runs from the 40 MHz crystal on this core, so 100 kHz leaves 8 bits (0.27 V a step).
// Changes ramp at ~1 % of full scale per ms: a big step up would run the boost into its current limit. 50-70 V is the
// IV-3A's pulsed-drive range.
namespace hv {
constexpr int CH = 0, BITS = 8, TOP = (1 << BITS) - 1;  // ledcWrite(TOP) is held fully on by the core
constexpr float VMAX = 70.3f, VMIN = 50.0f, VDEFAULT = 70.0f;  // 70 V: the brightest, picked on the first finished clock
constexpr float SKEW = 0.004f;  // the IC's ~40 ns CTRL delay, as duty at 100 kHz
int duty = TOP;
float volts = VMAX;
bool ok = false;  // LEDC running; if not, CTRL stays a plain high output (full 70.3 V)

int dutyFor(float v) {
  int d = lroundf((v / VMAX - SKEW) * (TOP + 1));
  return d >= TOP ? TOP : d;
}

void set(float v) {
  if (!ok || !isfinite(v)) return;
  volts = constrain(v, VMIN, VMAX);
  int to = dutyFor(volts);
  while (duty != to) {
    duty += duty < to ? 1 : -1;
    ledcWrite(CH, duty);
    delayMicroseconds(400);
  }
}

void begin() {
  ok = ledcSetup(CH, 100000, BITS) != 0;
  if (!ok) {
    Serial.println("tube supply: LEDC setup failed, staying at 70.3 V");
    return;
  }
  ledcWrite(CH, TOP);  // still fully on when the pin switches over to the LEDC
  ledcAttachPin(pin::HV_EN, CH);
  ledcWrite(CH, TOP);  // the attach reloads the duty from a register that only updates at the next period
  set(prefs.getUShort("hv10", lroundf(VDEFAULT * 10)) / 10.0f);
}
}  // namespace hv

// Settings are saved 2 s after the last change, not on every key repeat (each NVS write stalls flash access), and
// only the ones that differ from what is stored.
void saveIfDue(uint32_t now) {
  if (!saveAt || int32_t(now - saveAt) < 0) return;
  saveAt = 0;
  if (prefs.getUChar("bright", 0) != level) prefs.putUChar("bright", level);
  if (prefs.getUChar("face", 255) != face) prefs.putUChar("face", face);
  if (prefs.getUChar("h12", 255) != uint8_t(hours12)) prefs.putUChar("h12", hours12);
  uint16_t hv10 = lroundf(hv::volts * 10);
  if (hv::ok && prefs.getUShort("hv10", 0) != hv10) prefs.putUShort("hv10", hv10);
  if (prefs.getUChar("ledn", 255) != ledN) prefs.putUChar("ledn", ledN);
  if (prefs.getUShort("hue", 999) != ledHue) prefs.putUShort("hue", ledHue);
  uint32_t g[DIGITS];
  if (prefs.getBytes("glow", g, sizeof g) != sizeof g || memcmp(g, glow, sizeof g)) prefs.putBytes("glow", glow, sizeof glow);
}

const char COMMANDS[] = "commands: T hh:mm:ss | D yyyy-mm-dd | Z Region/City | M 12/24 | B 1..9 | V volts | N from to | "
                        "G 0..25 | H 0..359 | L tube r g b | F tube r g b seconds | C 0..2 | W 0..2 | P 0..26 | "
                        "K 1/-1/0/2 | J 0/1 | U 1..4 | Y 0/1 | X hex | R | ?";

// The zone is saved by its IANA name, so a firmware with a newer list still finds it.
void saveZone() {
  char name[48], had[48] = "";
  tz::fullName(zoneIx, name, sizeof name);
  if (prefs.isKey("tz")) prefs.getString("tz", had, sizeof had);
  if (strcmp(had, name)) prefs.putString("tz", name);
}
void printZone();
// A clock set by the firmware before the zone list has no "tz". It had four zones ("zone": Iceland, Europe, Britain,
// USA), a summer-time setting ("dst": by the zone's rule, always off, always on) and an RTC on its zone's standard
// time. Each of the four becomes a zone of the list and the RTC is moved to UTC, so that the tubes show the time they
// showed. "tz" is saved last: a clock whose RTC could not be written tries again at the next power-on.
namespace legacy {
const char *const ZONE[] = {"Atlantic/Reykjavik", "Europe/Berlin", "Europe/London", "America/New_York"};
bool summer(int zone, int dstMode, const DateTime &t) {  // as that firmware had it, for a standard time t
  if (dstMode) return dstMode == 2;
  if (zone == 0) return false;
  int hr = zone == 2 ? 1 : 2, key = t.mo * 10000 + t.d * 100 + t.h;
  int from = zone == 3 ? 30000 + sundayFrom(t.y, 3, 8) * 100 + 2 : 30000 + sundayFrom(t.y, 3, 25) * 100 + hr;
  int to = zone == 3 ? 110000 + sundayFrom(t.y, 11, 1) * 100 + 1 : 100000 + sundayFrom(t.y, 10, 25) * 100 + hr;
  return key >= from && key < to;
}
}  // namespace legacy
void migrateClock() {
  if (prefs.isKey("tz")) return;
  int z = min<int>(prefs.getUChar("zone", 0), 3), d = min<int>(prefs.getUChar("dst", 0), 2);
  zoneIx = max(tz::find(legacy::ZONE[z]), 0);
  int v = rtc::vlfState();
  if (v < 0) return;  // the RTC does not answer: nothing to move yet
  DateTime was;
  if (v == 0) {  // it holds a time
    if (!rtc::getTime(was)) return;
    utcNow = toUtc(legacy::summer(z, d, was) ? plusSeconds(was, 3600) : was);
    if (secondsBetween(was, utcNow) != 0 && !rtc::setTime(utcNow)) {
      Serial.printf("RTC write failed: %s\n", rtc::err);
      return;
    }
  }
  saveZone();
  Serial.print("settings from before the zone list: ");
  printZone();
}
void printZone() {
  char name[48];
  tz::fullName(zoneIx, name, sizeof name);
  const tz::Rule &r = tz::RULE[tz::ZONE[zoneIx].rule];
  int off = tz::offset(zoneIx, utcNow) / 60;
  Serial.printf("zone %s | UTC%c%02d:%02d | summer time %s | tz database %s\n", name, off < 0 ? '-' : '+', abs(off) / 60,
                abs(off) % 60, r.dst == r.std ? "none" : off == r.dst ? "by the zone's rule, now on" : "by the zone's rule, now off",
                tz::VERSION);
}

void handleSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line.length() < 64) line += c;  // longer lines are junk; drop the excess
      continue;
    }
    line.trim();
    int h, m, s, b;
    if (sscanf(line.c_str(), "T %d:%d:%d", &h, &m, &s) == 3 && h >= 0 && h < 24 && m >= 0 && m < 60 && s >= 0 && s < 60) {
      DateTime n = locNow;  // the local time as displayed; the date stays
      n.h = h; n.mi = m; n.s = s;
      if (DateTime u = toUtc(n); rtc::setTime(u)) {
        timeValid = true;
        utcNow = u; locNow = toLocal(u); hh = locNow.h; mm = locNow.mi; ss = locNow.s;  // the next command starts from this
        Serial.printf("time set to %02d:%02d:%02d\n", hh, mm, ss);
      } else {
        Serial.printf("RTC write failed: %s\n", rtc::err);
      }
    } else if (int yr, mo, dy; sscanf(line.c_str(), "D %d-%d-%d", &yr, &mo, &dy) == 3 && yr >= 2000 && yr <= 2099 && mo >= 1 &&
               mo <= 12 && dy >= 1 && dy <= daysInMonth(yr, mo)) {
      DateTime n = locNow;  // the local date; the time stays
      n.y = yr; n.mo = mo; n.d = dy;
      if (DateTime u = toUtc(n); rtc::setTime(u)) {
        utcNow = u; locNow = toLocal(u); hh = locNow.h; mm = locNow.mi; ss = locNow.s;
        Serial.printf("date set to %04d-%02d-%02d\n", locNow.y, locNow.mo, locNow.d);
      } else {
        Serial.printf("RTC write failed: %s\n", rtc::err);
      }
    } else if (line == "Z") {
      printZone();
    } else if (char zn[48]; sscanf(line.c_str(), "Z %47s", zn) == 1) {  // a zone, or a region to list
      if (int z = tz::find(zn); z >= 0) {
        zoneIx = z;
        saveZone();
        locNow = toLocal(utcNow); hh = locNow.h; mm = locNow.mi; ss = locNow.s;
        printZone();
      } else {
        int rg = 0;
        while (rg < tz::REGIONS && strcasecmp(tz::REGION[rg], zn)) ++rg;
        if (rg == tz::REGIONS) {
          Serial.print("no such zone. Z Region/City sets one; Z Region lists a region:");
          for (const char *r : tz::REGION) Serial.printf(" %s", r);
          Serial.println();
        } else {
          for (int z = tz::REGION_FIRST[rg]; z < tz::REGION_FIRST[rg + 1]; ++z) {
            char full[48];
            tz::fullName(z, full, sizeof full);
            Serial.println(full);
          }
        }
      }
    } else if (int hm; sscanf(line.c_str(), "M %d", &hm) == 1 && (hm == 12 || hm == 24)) {
      hours12 = hm == 12;
      prefs.putUChar("h12", hours12);
      Serial.printf("%d-hour display\n", hm);
    } else if (float v; sscanf(line.c_str(), "V %f", &v) == 1 && isfinite(v) && hv::ok) {
      hv::set(v);
      prefs.putUShort("hv10", lroundf(hv::volts * 10));
      Serial.printf("tube supply %.1f V\n", hv::volts);
    } else if (sscanf(line.c_str(), "B %d", &b) == 1) {
      setBrightness(b);
      Serial.printf("brightness %d\n", level);
    } else if (int a, z; sscanf(line.c_str(), "N %d %d", &a, &z) == 2 && a >= 0 && a < 24 && z >= 0 && z < 24) {
      nightFrom = a; nightTo = z;
      prefs.putUChar("nfrom", a); prefs.putUChar("nto", z);
      if (a == z) Serial.println("night-off disabled");
      else Serial.printf("tubes off from %02d:00 to %02d:00\n", a, z);
    } else if (int t, r, g, bl, sec; sscanf(line.c_str(), "F %d %d %d %d %d", &t, &r, &g, &bl, &sec) == 5 &&
               t >= 0 && t <= DIGITS && sec >= 0 && sec <= 3600) {
      flash(t - 1, rgb(r, g, bl), sec * 1000u);
      Serial.printf("flash tube %d\n", t);
    } else if (int t, r, g, bl; sscanf(line.c_str(), "L %d %d %d %d", &t, &r, &g, &bl) == 4 && t >= 0 &&
               t <= DIGITS) {
      setGlow(t - 1, rgb(r, g, bl));
      Serial.printf("light under tube %d set\n", t);
    } else if (int n; sscanf(line.c_str(), "G %d", &n) == 1 && n >= 0 && n <= LED_CAP) {
      ledN = n;
      prefs.putUChar("ledn", ledN);
      Serial.printf("light brightness %d\n", ledN);
    } else if (int deg; sscanf(line.c_str(), "H %d", &deg) == 1 && deg >= 0 && deg < 360) {
      ledHue = deg;
      prefs.putUShort("hue", ledHue);
      setGlow(-1, hueColour(ledHue));
      Serial.printf("light hue %d\n", ledHue);
    } else if (int cm; sscanf(line.c_str(), "C %d", &cm) == 1 && cm >= 0 && cm <= 2) {
      chimeMode = cm;
      prefs.putUChar("chime", chimeMode);
      Serial.printf("strikes %s\n", cm == 0 ? "never" : cm == 1 ? "on the hour" : "every minute");
    } else if (int jx; sscanf(line.c_str(), "J %d", &jx) == 1 && (jx == 0 || jx == 1)) {
      forceXmas = jx;
      Serial.println(jx ? "behaving as if it were Christmas until the next power-on" : "Christmas by the calendar");
    } else if (int ub; sscanf(line.c_str(), "U %d", &ub) == 1 && ub >= 1 && ub <= 4) {
      ledBoost = ub;
      Serial.printf("lights x%d on the L scale: the cap is %d of 100\n", ub, LED_CAP * ub);
    } else if (int fm; sscanf(line.c_str(), "Y %d", &fm) == 1 && (fm == 0 || fm == 1)) {
      filming = fm;
      Serial.printf("filming %s: the tubes refresh at %s\n", fm ? "on" : "off", fm ? "200 Hz" : "208 Hz");
    } else if (int kp; sscanf(line.c_str(), "K %d", &kp) == 1 && kp >= -1 && kp <= 2) {
      if (kp == 1 || kp == -1) serialPress = kp;
      else serialSet = kp ? 2 : 1;
      Serial.println(kp == 1 ? "UP" : kp == -1 ? "DOWN" : kp ? "SET held" : "SET");
    } else if (line == "R") {  // what the tubes show right now, left to right, one hex byte a tube (bit 0 = a ... bit 7 = point)
      for (int k = 0; k < DIGITS; ++k) Serial.printf("%02X ", frame[k]);
      Serial.print("| lights");
      for (int k = 0; k < DIGITS; ++k) Serial.printf(" %06X", unsigned(fxLedOn ? fxLed[k] : glow[k]));
      Serial.print(" | bright");  // each tube's share of the brightness (FF = full)
      for (int k = 0; k < DIGITS; ++k) Serial.printf(" %02X", fxBright[k]);
      Serial.print(fxLedOn ? " (effect)" : " (glow)");
      Serial.print(" | faint");  // the second, fainter set of segments and its share of the brightness
      for (int k = 0; k < DIGITS; ++k) Serial.printf(" %02X", fxFaint[k]);
      Serial.print(" at");
      for (int k = 0; k < DIGITS; ++k) Serial.printf(" %02X", fxFaintBright[k]);
      Serial.println();
    } else if (unsigned hx; sscanf(line.c_str(), "X %x", &hx) == 1 && hx <= 0xFF) {
      rawSeg = hx;
      rawUntil = (millis() + 5000) | 1;
      Serial.printf("segments %02X on all tubes for 5 s\n", rawSeg);
    } else if (int bs; sscanf(line.c_str(), "W %d", &bs) == 1 && bs >= 0 && bs <= 2) {
      bootShow = bs;
      prefs.putUChar("bootshow", bootShow);
      Serial.printf("power-on show: %s\n", bs == 0 ? "none" : bs == 1 ? "the ceremony" : "the grand show");
      if (!FEAT_POWER_ON_SHOW) Serial.println("(this firmware was built without the power-on show)");
    } else if (int pg; sscanf(line.c_str(), "P %d", &pg) == 1 && pg >= 0 && pg < int(Page::Count) && !PAGE_ON[pg]) {
      Serial.printf("page %d is not in this firmware\n", pg);
    } else if (int pg; sscanf(line.c_str(), "P %d", &pg) == 1 && pg >= 0 && pg < int(Page::Count)) {
      mode = Mode::Run;  // out of set mode, nothing saved
      page = Page(pg);
      booting = false;  // a show at power-on ends here
      pageSince = millis();
      if (pg <= int(Page::Countdown)) face = pg;
      acts::t0 = 0;
      lastInput = millis();
      Serial.printf("page %d\n", pg);
    } else if (line == "?") {
      uint8_t r[3] = {};  // 1Dh flags, 1Eh control 0, 1Fh control 1 (expect xx 00 14), then 31h, write-only per
                          // the manual (01 if it reads back, 00 is no fault), and 1Dh as it was at boot
      bool ack = rtc::read(rtc::FLAG, r, 3);
      uint8_t x = rtc::read1(rtc::EXT1);
      char boot[3] = "--";
      if (rtc::bootFlags >= 0) snprintf(boot, sizeof boot, "%02X", rtc::bootFlags);
      Serial.printf("%04d-%02d-%02d %02d:%02d:%02d%s  RTC %s, regs 1D-1F %02X %02X %02X, 31 %02X, 1D at boot %s%s\n", locNow.y,
                    locNow.mo, locNow.d, hh, mm, ss,
                    timeValid ? "" : " (not set)", ack ? "ok" : "NOT RESPONDING", r[0], r[1], r[2], x, boot,
                    ack && (r[0] & rtc::VBLF) ? ", coin cell low" : "");
      Serial.printf("tubes: brightness %d of 9, supply %.1f V | lights: brightness %d of 25, hue %d | night off %d-%d | strikes %d | power-on show %d | page %d\n",
                    level, hv::volts, ledN, ledHue, nightFrom, nightTo, chimeMode, bootShow, int(page));
      {
        static uint32_t at = 0, frames = 0;  // since the last "?"
        Serial.printf("lights: %lu frames a second\n", (unsigned long)((ledFrames - frames) * 1000 / max<uint32_t>(millis() - at, 1)));
        at = millis(); frames = ledFrames;
      }
      printZone();
      Serial.printf("%d-hour | face %d | %s\n", hours12 ? 12 : 24, face, mode == Mode::Set ? "setting the clock" : "running");
      Serial.print("left out of this firmware (features.h):");
      bool all = FEAT_HOUR_STRIKE && FEAT_POWER_ON_SHOW && FEAT_XMAS_ON_FACES;
      for (int k = 0; k < int(Page::Count); ++k)
        if (!PAGE_ON[k] && k != int(Page::Spare)) { Serial.printf(" page %d,", k); all = false; }
      Serial.printf("%s%s%s%s\n", FEAT_HOUR_STRIKE ? "" : " the strike,", FEAT_POWER_ON_SHOW ? "" : " the power-on show,",
                    FEAT_XMAS_ON_FACES ? "" : " Christmas on the faces,", all ? " nothing" : "");
    } else if (line.length()) {
      Serial.println(COMMANDS);
    }
    line = "";
    return;  // one command per loop pass, so pasted lines can't add up past the watchdog
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  // latch the levels before the pins become outputs (R17 holds BLANK high, R5 HV_EN, until then)
  for (int p : {pin::BLANK, pin::HV_EN, pin::FIL_EN}) digitalWrite(p, HIGH);
  for (int p : {pin::HV_EN, pin::BLANK, pin::CLK, pin::DIN, pin::STROBE, pin::FIL_EN}) pinMode(p, OUTPUT);
  digitalWrite(pin::BLANK, HIGH);
  digitalWrite(pin::STROBE, LOW);
  digitalWrite(pin::CLK, LOW);
  for (int p : {pin::SET, pin::UP, pin::DOWN}) pinMode(p, INPUT_PULLUP);

  prefs.begin("iv3clock", false);
  setBrightness(prefs.getUChar("bright", 9));
  saveAt = 0;
  nightFrom = prefs.getUChar("nfrom", 0); nightTo = prefs.getUChar("nto", 0);
  chimeMode = prefs.getUChar("chime", 1);
  bootShow = prefs.getUChar("bootshow", 1);
  zoneIx = max(tz::find("Atlantic/Reykjavik"), 0);  // a clock that has never been set
  if (char name[48] = ""; prefs.isKey("tz") && prefs.getString("tz", name, sizeof name)) {
    if (int z = tz::find(name); z >= 0) zoneIx = z;
    else Serial.printf("the saved zone %s is not in tz database %s\n", name, tz::VERSION);
  }
  hours12 = prefs.getUChar("h12", 0);
  face = min<uint8_t>(prefs.getUChar("face", 0), uint8_t(Page::Countdown));
  if (!PAGE_ON[face]) face = 0;
  page = Page(face);
  booting = FEAT_POWER_ON_SHOW && bootShow != 0;
  // The lights: a dim green-cyan close to the VFD phosphor unless something else was saved. A colour saved before the
  // lights had their own brightness setting ("ledn" missing) had the brightness baked in: start again from the default.
  bool saved = prefs.isKey("ledn");
  if (saved) { ledN = min<uint8_t>(prefs.getUChar("ledn", ledN), LED_CAP); ledHue = prefs.getUShort("hue", ledHue); }
  for (auto &c : glow) c = hueColour(ledHue);
  if (saved) prefs.getBytes("glow", glow, sizeof glow);
  else { prefs.putUChar("ledn", ledN); prefs.putUShort("hue", ledHue); prefs.putBytes("glow", glow, sizeof glow); }
  randomSeed(esp_random());
  buildPaths();
  leds::begin();
  uint32_t dark[DIGITS] = {};
  leds::show(dark);

  // The boost starts by itself at power-up (R5 pulls HV_EN high, which the IO8 strap needs) and BLANK keeps the
  // outputs off; it stays on from here (the HV5812 wants VPP >= VDD while powered). Bring it to the set voltage and
  // warm the filaments before the display starts.
  digitalWrite(pin::HV_EN, HIGH);
  digitalWrite(pin::FIL_EN, HIGH);
  hv::begin();
  delay(250);

  timer = timerBegin(0, 80, true);  // 80 MHz APB / 80 = 1 MHz
  // IRAM interrupt (it and everything it touches live in IRAM/DRAM), so the display keeps multiplexing while flash is
  // written instead of stalling with one digit lit
  timerAttachInterruptFlag(timer, &onTick, false, ESP_INTR_FLAG_IRAM);
  timerAlarmWrite(timer, TICK_US, true);
  timerAlarmEnable(timer);

  // pins always given: the board defaults are SDA = GPIO8 (HV_EN here) and SPI on GPIO4-7 (the VFD lines)
  Wire.begin(pin::SDA, pin::SCL, 100000);  // (Wire.setTimeOut has no effect on this core: see rtc::busFree)
  rtcOk = rtc::configure();
  if (!rtcOk && rtc::stalled) { delay(2000); rtcOk = rtc::configure(); }  // a stall latched the bus (no watchdog yet)
  timeValid = rtc::vlfState() == 0;
  // after a power-on without a cell the RTC has VLF set; the display blinks until the time is set (VLF stays set
  // until then, also across reboots)

  enableLoopWDT();  // 5 s; the longest legitimate block is setTime (~1.3 s); a stuck bus costs one 1 s stall (busFree)
  migrateClock();
  Serial.print("IV-3A clock ready. ");
  Serial.println(COMMANDS);
}

void loop() {
  uint32_t now = millis();
  static uint32_t lastPoll = 0, lastCheck = 0;
  static int failed = 0;
  if (now - lastPoll >= 20) {
    lastPoll = now;
    DateTime t;
    if (rtc::getTime(t)) {
      bool tick = t.s != utcNow.s;
      utcNow = t;
      if (tick && nudge) {  // UP / DOWN on the time: written right at a tick, so the time moves by whole seconds
        utcNow = plusSeconds(t, nudge);
        nudge = 0;
        if (!rtc::setTime(utcNow)) Serial.printf("RTC write failed: %s\n", rtc::err);
      }
      locNow = toLocal(utcNow);
      hh = locNow.h; mm = locNow.mi; ss = locNow.s; failed = 0;
    } else if (failed < 150) {  // more than the 2 s a stall keeps the bus latched
      ++failed;
    } else {
      timeValid = false;  // RTC silent for 3 s: blink instead of showing a frozen time
    }
  }
  if (now - lastCheck >= 10000 && !rtc::latched()) {  // a stopped oscillator or missing RTC shows up within 10 s
    lastCheck = now;
    // settings lost (RTC reset behind our back), never taken, or STOP/TEST left set: configure again
    uint8_t c[2];  // 1Eh, 1Fh
    if (rtcOk && rtc::read(rtc::CONTROL0, c, 2) && (c[0] != 0x00 || c[1] != (rtc::INIEN | rtc::RSVSEL))) rtcOk = false;
    bool fresh = !rtcOk;
    if (!rtcOk) rtcOk = rtc::configure();
    // no answer: leave it to the poll; a failed setTime() stays invalid until the next good one
    if (int v = rtc::vlfState(); v >= 0) timeValid = v == 0 && !rtc::timeSuspect;
    // VBLF is sticky; configure() clears it and the RTC only finds it again within 1 s, so skip that pass
    static bool cellLow = false;
    uint8_t f;
    if (!fresh && rtc::read(rtc::FLAG, &f, 1) && bool(f & rtc::VBLF) != cellLow) {
      cellLow = f & rtc::VBLF;
      Serial.println(cellLow ? "RTC: coin cell low" : "RTC: coin cell ok");
    }
  }
  bSet.update(now); bUp.update(now); bDown.update(now);
  int keyStep = serialPress, keySet = serialSet;  // presses that came over USB count as presses
  serialPress = serialSet = 0;
  bool any = bSet.pressed || bUp.pressed || bDown.pressed || keyStep || keySet;
  bool setTap = (bSet.released && !bSet.longFired) || keySet == 1, setHeld = bSet.longPress || keySet == 2;
  bool asleep = !tubesOn;  // at night the first press only wakes the tubes
  if (any) lastInput = now;

  fxLedOn = false;  // an effect page sets these again below
  memset(fxBright, 255, sizeof fxBright);
  memset(fxFaint, 0, sizeof fxFaint);
  memset(fxFaintBright, 0, sizeof fxFaintBright);
  switch (mode) {
    case Mode::Run: {
      // label: show the face's name for a moment (when the SET button brought us here, not on the way back by itself)
      auto open = [&](Page pg, bool label = true) {
        page = pg; pageSince = label ? now : now - 1200; acts::t0 = 0; xmasPlay = 0;
        if (pg <= Page::Countdown && face != uint8_t(pg)) { face = uint8_t(pg); saveAt = now + 2000; }
      };
      if (asleep) { booting = false; showClock(now); break; }
      if (booting) {
        if (FEAT_POWER_ON_SHOW && !any && acts::play(now, bootShow == 2)) break;
        booting = false;
        open(Page(face), false);
      }
      int step = (bUp.pressed || bUp.repeat) ? 1 : (bDown.pressed || bDown.repeat) ? -1 : keyStep;
      if (setHeld || (step && (page == Page::Set || page == Page::Spare))) {  // set the clock
        mode = Mode::Set; field = F_REGION; edit = locNow; editZone = zoneIx; editRegion = tz::ZONE[zoneIx].region;
        editH12 = hours12; editSince = now; editTime = false;
        lastInput = now;
        open(Page(face), false);
        showSet(now);
        break;
      }
      if (setTap) {  // the next page this build includes; SET passes over the tuning pages
        Page nx = page;
        do nx = Page((int(nx) + 1) % int(Page::Count));
        while (!PAGE_ON[int(nx)] || (nx >= Page::TubeBright && nx <= Page::LedHue));
        open(nx);
      }
      if (step) lastInput = now;
      bool setting = page >= Page::TubeBright && page <= Page::Spare;
      if (setting && !(lastInput && now - lastInput < 30000)) open(Page(face), false);
      uint8_t f[DIGITS];
      switch (page) {
        case Page::Time:
        case Page::DateTime: {
          bool xmas = FEAT_XMAS_ON_FACES && christmasNow();
          if (FEAT_XMAS_ON_FACES && xmasPlay) {  // any button ends it
            if (!any && (xmasPlay == 1 ? christmasShow(now) : christmasInterlude(now, xmasScene))) break;
            xmasPlay = 0; acts::t0 = 0;
            if (any) break;  // the press that ended it does nothing else
          }
          if (step && timeValid) nudge += step;  // a second forwards or back at the next tick
          static int lastMinute = -1;
          if (xmas && timeValid && ss == 0 && hh * 60 + mm != lastMinute && now - pageSince >= 1200) {
            lastMinute = hh * 60 + mm;
            int every = forceXmas ? 1 : 5;  // "J 1" is for showing it off: an interlude every minute
            if (mm == 0) xmasPlay = 1;
            else if (mm % every == 0) { xmasPlay = 2; xmasScene = mm / every; }
            if (xmasPlay) { acts::t0 = 0; break; }
          }
          if (now - pageSince < 1200) {  // the name of the face, for a moment
            textFrame(f, page == Page::Time ? "HOUrS" : "dAtE");  // words made of letters that read well (TUNING.md)
            setFrame(f);
          } else if (page == Page::DateTime && timeValid && ss % 10 >= 8) {  // the date for two seconds in every ten
            dateFrame(f, locNow, monthFirst());
            setFrame(f);
          } else {
            showClock(now);
            if (FEAT_HOUR_STRIKE && !xmas) hourChime(now);
          }
          if (xmas) christmasDress(now);
          break;
        }
        // A page that features.h leaves out is never opened, and with its feature at 0 the compiler drops the call
        // below, so nothing of it is in the firmware.
        case Page::Countdown:
          if (FEAT_FACE_COUNTDOWN) countdown(now);
          break;
        case Page::TubeBright:
          if (step) setBrightness(level + step);
          showValue(CH_B, level);
          break;
        case Page::Volts:
          if (step && hv::ok) { hv::set(roundf(hv::volts * 2 + step) / 2); saveAt = now + 2000; }
          showValue(CH_U, lroundf(hv::volts * 10), true);
          break;
        case Page::LedBright:
          if (step) { ledN = constrain(int(ledN) + step, 0, int(LED_CAP)); saveAt = now + 2000; }
          showValue(CH_L, ledN);
          break;
        case Page::LedHue:
          if (step) { ledHue = (ledHue + 360 + 2 * step) % 360; setGlow(-1, hueColour(ledHue), false); }
          showValue(CH_H, ledHue);
          break;
        case Page::Set:
        case Page::Spare:  // UP or DOWN begins (above). "Set time", then "and date": two texts that fit the tubes,
                           // turn about, each standing still (M is a weak letter, but the three before it carry it)
          textFrame(f, (now - pageSince) % 3000 < 1700 ? "SEt tIME" : "And dAtE");
          setFrame(f);
          break;
        case Page::Sparkle:
          if (FEAT_SPARKLE) sparkle(now);
          break;
        case Page::Fireworks:
          if (FEAT_FIREWORKS) fireworks(now);
          break;
        case Page::Wave:
          showClock(now);
          if (FEAT_WAVE) wave(now);
          break;
        case Page::Rain:
          if (FEAT_RAIN) rain(now);
          break;
        case Page::Snake:
          if (FEAT_SNAKE) snake(now);
          break;
        case Page::Slots:
          if (FEAT_SLOTS) slots(now);
          break;
        // the shows: UP / DOWN skip ten seconds forwards or back
        case Page::Show:
          if (step) acts::skip(now, step * 10000);
          if (!FEAT_GRAND_SHOW || !acts::play(now, true)) open(Page(face), false);
          break;
        case Page::Xmas:
          if (step) acts::skip(now, step * 10000);
          if (!FEAT_XMAS_SHOW || !christmasShow(now)) open(Page(face), false);
          break;
        case Page::Carol:
        case Page::Match:
        case Page::Grinch:
        case Page::Nutcracker: {  // the stories: their name for a moment ("Chr.Carol", "Match.Grl", "Grinch", "Nut.Crack")
          static const struct { const char *name; int8_t point; bool (*show)(uint32_t); } STORY[] = {
            {"CHrCArOL", 2, FEAT_CAROL ? carolShow : nullptr}, {"MAtCHGrL", 4, FEAT_MATCH ? matchShow : nullptr},
            {"GrInCH", -1, FEAT_GRINCH ? grinchShow : nullptr}, {"nUtCrACK", 2, FEAT_NUTCRACKER ? nutShow : nullptr}};
          const auto &story = STORY[int(page) - int(Page::Carol)];
          if (!story.show) { open(Page(face), false); break; }
          if (now - pageSince < 1200) {
            textFrame(f, story.name);
            if (story.point >= 0) f[story.point] |= SEG_DP;
            setFrame(f);
            break;
          }
          if (step) acts::skip(now, step * 10000);
          if (!story.show(now)) open(Page(face), false);
          break;
        }
        case Page::Fireside:
        case Page::SnowGlobe:
        case Page::Advent:
        case Page::Pane:
        case Page::Sleigh: {  // the Christmas pages: their name, then they run until SET
          static const char *const NAME[] = {"HEArtH", "SnOGLObE", "CAndLES", "FrOSt", "SLEIGH"};
          static const acts::yule::Run RUN[] = {  // acts::yule::PAGES, less what this build leaves out
              FEAT_HEARTH ? acts::yule::fireside : nullptr, FEAT_SNOW_GLOBE ? acts::yule::snowGlobe : nullptr,
              FEAT_CANDLES ? acts::yule::advent : nullptr, FEAT_FROST ? acts::yule::pane : nullptr,
              FEAT_SLEIGH ? acts::yule::sleigh : nullptr};
          int k = int(page) - int(Page::Fireside);
          if (!RUN[k]) { open(Page(face), false); break; }
          if (now - pageSince < 1200) {
            textFrame(f, NAME[k]);
            if (page == Page::SnowGlobe) f[2] |= SEG_DP;  // "Sno.Globe"
            setFrame(f);
            break;
          }
          acts::ambient(now, RUN[k], step);
          break;
        }
        default: showClock(now);  // LightShow
      }
      break;
    }
    case Mode::Set: {
      bool press = bUp.pressed || bDown.pressed || keyStep;
      int step = (bUp.pressed || bUp.repeat) ? 1 : (bDown.pressed || bDown.repeat) ? -1 : keyStep;
      // The names go by more slowly while a button is held (every third repeat, 360 ms): each has to be read.
      static uint8_t repeats = 0;
      repeats = press ? 0 : step ? repeats + 1 : repeats;
      if (step) lastInput = now;
      if (field <= F_CITY && !press && repeats % 3) step = 0;
      if (step) {
        auto wrap = [&](int v, int lo, int hi) { return v + step > hi ? lo : v + step < lo ? hi : v + step; };
        if (field > F_H12) editTime = true;
        switch (field) {
          case F_REGION:  // back in the region the clock is set to, its own zone is the one offered
            editRegion = wrap(editRegion, 0, tz::REGIONS - 1);
            editZone = editRegion == tz::ZONE[zoneIx].region ? zoneIx : tz::REGION_FIRST[editRegion];
            editSince = now;
            break;
          case F_CITY: {
            // A press: the next city of the region, or the one before. Held: from letter to letter, to the first
            // city of the next one, or back to the first of this one and then of the one before.
            int lo = tz::REGION_FIRST[editRegion], hi = tz::REGION_FIRST[editRegion + 1] - 1, z = editZone;
            auto initial = [](int k) { const char *s = strrchr(tz::ZONE[k].name, '/'); return toupper(s ? s[1] : tz::ZONE[k].name[0]); };
            if (press) {
              z = wrap(z, lo, hi);
            } else if (step > 0) {
              do z = z < hi ? z + 1 : lo; while (initial(z) == initial(editZone) && z != editZone);
            } else {
              z = z > lo ? z - 1 : hi;
              while (z > lo && initial(z - 1) == initial(z)) --z;
            }
            editZone = z;
            editSince = now;
            break;
          }
          case F_H12: editH12 = !editH12; break;
          case F_YEAR: edit.y = wrap(edit.y, 2025, 2099); break;
          case F_MONTH: edit.mo = wrap(edit.mo, 1, 12); break;
          case F_DAY: edit.d = wrap(edit.d, 1, daysInMonth(edit.y, edit.mo)); break;
          case F_HOUR: edit.h = wrap(edit.h, 0, 23); break;
          default: edit.mi = wrap(edit.mi, 0, 59);
        }
        edit.d = min<int>(edit.d, daysInMonth(edit.y, edit.mo));
      }
      if (setTap) {
        editSince = now;
        // the city is chosen: the date and time offered next are the clock's own, as that zone has them
        if (field == F_CITY && timeValid) edit = toLocal(utcNow, editZone);
        if (++field >= F_COUNT) {
          zoneIx = editZone;  // the zone first: it decides what this time means
          saveZone();
          hours12 = editH12;
          saveAt = now + 2000;
          if (editTime || !timeValid) {  // otherwise the clock was right and runs on, its seconds undisturbed
            edit.s = 0;
            utcNow = toUtc(edit);
            timeValid = rtc::setTime(utcNow);
            if (!timeValid) Serial.printf("RTC write failed: %s\n", rtc::err);
          }
          locNow = toLocal(utcNow); hh = locNow.h; mm = locNow.mi; ss = locNow.s;
          mode = Mode::Run;
        }
      }
      if (now - lastInput > 30000) mode = Mode::Run;
      if (mode == Mode::Set) showSet(now);
      break;
    }
  }
  bool awake = lastInput && now - lastInput < 30000;  // a button press wakes the tubes for 30 s at night
  if (!awake) lastInput = 0;  // so it can't come back into the window when millis() wraps after 49.7 days
  applyPower(!(timeValid && mode == Mode::Run && isNight(hh)) || awake);
  if (rawUntil) {
    if (int32_t(rawUntil - now) > 0) { for (int k = 0; k < DIGITS; ++k) frame[k] = rawSeg; memset(fxBright, 255, sizeof fxBright); memset(fxFaint, 0, sizeof fxFaint); }
    else rawUntil = 0;
  }
  applyBrightness();
  updateLeds(now);
  saveIfDue(now);
  handleSerial();
  delay(1);  // one pass a millisecond: the lights' dithering wants a frame every pass (see updateLeds)
}
