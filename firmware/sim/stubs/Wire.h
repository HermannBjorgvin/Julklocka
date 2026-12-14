#pragma once
#include <stddef.h>
#include <stdint.h>
// The I2C bus with one thing on it: an RX8130 real-time clock, as much of it as the firmware uses. Its calendar
// (registers 10h-16h, BCD) runs on the pretended time; every other register keeps what was written to it. The flag
// register starts at 0, so the time counts as set; simRtcSeconds is what the calendar holds, as seconds since
// 2000-01-01 00:00:00, at the moment simRtcAt (ms).
extern uint32_t simMs;
extern int64_t simRtcSeconds;
extern uint32_t simRtcAt;
struct TwoWire {
  uint8_t reg[256] = {}, at = 0;
  bool first = true;
  static uint8_t bcd(int v) { return uint8_t(v / 10 << 4 | v % 10); }
  static int bin(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
  static int64_t days(int y, int m, int d) {  // days from 2000-01-01 (Howard Hinnant's civil-date algorithm)
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return int64_t(era) * 146097 + int(yoe * 365 + yoe / 4 - yoe / 100 + doy) - 730425;
  }
  void load() {  // the calendar registers as they stand now
    int64_t s = simRtcSeconds + (simMs - simRtcAt) / 1000, z = s / 86400 + 730425;
    int sec = int(s % 86400);
    int64_t era = z / 146097;
    unsigned doe = unsigned(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    int d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9, y = int(yoe) + int(era) * 400 + (m <= 2);
    reg[0x10] = bcd(sec % 60); reg[0x11] = bcd(sec / 60 % 60); reg[0x12] = bcd(sec / 3600);
    reg[0x14] = bcd(d); reg[0x15] = bcd(m); reg[0x16] = bcd(y % 100);
  }
  bool begin(int, int, uint32_t) { return true; }
  void setTimeOut(uint16_t) {}
  void beginTransmission(uint8_t) { first = true; }
  size_t write(uint8_t v) {
    if (first) { at = v; first = false; return 1; }
    reg[at] = v;
    if (at == 0x16) {  // the last of the calendar: the clock runs on from what was written
      simRtcSeconds = days(2000 + bin(reg[0x16]), bin(reg[0x15]), bin(reg[0x14])) * 86400 + bin(reg[0x12]) * 3600 +
                      bin(reg[0x11]) * 60 + bin(reg[0x10]);
      simRtcAt = simMs;
    }
    if (at == 0x1D) reg[at] = 0;  // the flags: nothing is ever wrong with this one
    ++at;
    return 1;
  }
  size_t write(const uint8_t *v, size_t n) { for (size_t i = 0; i < n; ++i) write(v[i]); return n; }
  uint8_t endTransmission(bool = true) { return 0; }
  size_t requestFrom(uint8_t, size_t n) { load(); return n; }
  int read() { return reg[at++]; }
};
extern TwoWire Wire;
