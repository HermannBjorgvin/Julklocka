#pragma once
#include <stddef.h>
#include <stdint.h>
struct TwoWire {  // an RTC that answers with zeros
  bool begin(int, int, uint32_t) { return true; }
  void setTimeOut(uint16_t) {}
  void beginTransmission(uint8_t) {}
  size_t write(uint8_t) { return 1; }
  size_t write(const uint8_t *, size_t n) { return n; }
  uint8_t endTransmission(bool = true) { return 0; }
  size_t requestFrom(uint8_t, size_t n) { return n; }
  int read() { return 0; }
};
extern TwoWire Wire;
