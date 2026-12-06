#pragma once
#include <stddef.h>
#include <stdint.h>
class Preferences {  // nothing is stored: every setting reads back as its default
 public:
  bool begin(const char *, bool) { return true; }
  bool isKey(const char *) { return false; }
  uint8_t getUChar(const char *, uint8_t d = 0) { return d; }
  size_t putUChar(const char *, uint8_t) { return 1; }
  uint16_t getUShort(const char *, uint16_t d = 0) { return d; }
  size_t putUShort(const char *, uint16_t) { return 2; }
  size_t getBytes(const char *, void *, size_t) { return 0; }
  size_t putBytes(const char *, const void *, size_t n) { return n; }
};
