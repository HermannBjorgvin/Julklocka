#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <map>
#include <string>
// Settings kept in memory for as long as the program runs. The shows never save anything, so for them every setting
// reads back as its default; "sim ui" can put settings in before the clock starts (see ../sim.cpp).
extern std::map<std::string, std::string> simPrefs;
class Preferences {
  template <class T> T get(const char *k, T d) {
    auto it = simPrefs.find(k);
    if (it == simPrefs.end() || it->second.size() != sizeof(T)) return d;
    memcpy(&d, it->second.data(), sizeof(T));
    return d;
  }
 public:
  bool begin(const char *, bool) { return true; }
  bool isKey(const char *k) { return simPrefs.count(k) != 0; }
  uint8_t getUChar(const char *k, uint8_t d = 0) { return get(k, d); }
  size_t putUChar(const char *k, uint8_t v) { simPrefs[k] = std::string((const char *)&v, 1); return 1; }
  uint16_t getUShort(const char *k, uint16_t d = 0) { return get(k, d); }
  size_t putUShort(const char *k, uint16_t v) { simPrefs[k] = std::string((const char *)&v, 2); return 2; }
  size_t getBytes(const char *k, void *out, size_t n) {
    auto it = simPrefs.find(k);
    if (it == simPrefs.end() || it->second.size() > n) return 0;
    memcpy(out, it->second.data(), it->second.size());
    return it->second.size();
  }
  size_t putBytes(const char *k, const void *v, size_t n) { simPrefs[k] = std::string((const char *)v, n); return n; }
  size_t getString(const char *k, char *out, size_t n) {
    auto it = simPrefs.find(k);
    if (it == simPrefs.end() || it->second.size() + 1 > n) return 0;
    strcpy(out, it->second.c_str());
    return it->second.size();
  }
  size_t putString(const char *k, const char *v) { simPrefs[k] = v; return strlen(v); }
};
