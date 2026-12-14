// The little of the Arduino core that main.cpp touches, for running the shows on a PC (see ../sim.cpp).
#pragma once
#include <ctype.h>
#include <stdarg.h>
#include <strings.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <cmath>
#include <string>
using std::isfinite;
using std::max;
using std::min;
#define PI 3.1415926535897932384626433832795
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define IRAM_ATTR
#define DRAM_ATTR
#define HIGH 1
#define LOW 0
#define OUTPUT 3
#define INPUT_PULLUP 5
#define ESP_INTR_FLAG_IRAM 0
#define GPIO_OUT_W1TS_REG 0
#define GPIO_OUT_W1TC_REG 0
#define GPIO_IN_REG 0
#define REG_WRITE(reg, value) ((void)(value))
#define REG_READ(reg) 0xFFFFFFFFu
extern uint32_t simMs;  // the pretended time
inline uint32_t millis() { return simMs; }
inline uint32_t micros() { return simMs * 1000u; }
inline void delay(uint32_t) {}
inline void delayMicroseconds(uint32_t) {}
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
extern bool simPressed[32];  // the buttons: true = held down (the pins read LOW)
inline int digitalRead(int p) { return simPressed[p & 31] ? LOW : HIGH; }
long random(long n);
void randomSeed(unsigned long seed);
inline uint32_t esp_random() { return 1; }
inline void enableLoopWDT() {}
struct hw_timer_t {};
inline hw_timer_t *timerBegin(int, int, bool) { return nullptr; }
inline void timerAttachInterruptFlag(hw_timer_t *, void (*)(), bool, int) {}
inline void timerAlarmWrite(hw_timer_t *, uint64_t, bool) {}
inline void timerAlarmEnable(hw_timer_t *) {}
inline int ledcSetup(int, int, int) { return 1; }
inline void ledcWrite(int, int) {}
inline void ledcAttachPin(int, int) {}
class String {
  std::string s;
 public:
  String() {}
  String(const char *c) : s(c) {}
  size_t length() const { return s.size(); }
  String &operator+=(char c) { s += c; return *this; }
  void trim() {}
  const char *c_str() const { return s.c_str(); }
  bool operator==(const char *o) const { return s == o; }
};
struct SerialStub {  // in: what was typed, waiting to be read; out: what the clock printed
  std::string in, out;
  void begin(int) {}
  int available() { return int(in.size()); }
  int read() { if (in.empty()) return -1; int c = uint8_t(in[0]); in.erase(0, 1); return c; }
  void printf(const char *fmt, ...) {
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    out += b;
  }
  void println(const char *t = "") { out += t; out += '\n'; }
  void print(const char *t) { out += t; }
};
extern SerialStub Serial;
