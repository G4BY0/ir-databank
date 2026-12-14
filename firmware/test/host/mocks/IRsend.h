// IRsend stand-in: records the last thing sent so tests can check it
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "IRremoteESP8266.h"

struct SentFrame {
  std::string kind;   // "generic", "raw", "rc5", "rc6"
  uint16_t headerMark = 0;
  uint32_t headerSpace = 0;
  uint16_t oneMark = 0;
  uint32_t oneSpace = 0;
  uint16_t zeroMark = 0;
  uint32_t zeroSpace = 0;
  uint16_t footerMark = 0;
  uint64_t data = 0;
  uint16_t nbits = 0;
  uint16_t frequency = 0;
  bool msbFirst = true;
  uint16_t repeat = 0;
  std::vector<uint16_t> raw;
};

inline std::vector<SentFrame>& allSent() {
  static std::vector<SentFrame> frames;
  return frames;
}

inline SentFrame& lastSent() {
  static SentFrame frame;
  return frame;
}

inline void record(const SentFrame& frame) {
  lastSent() = frame;
  allSent().push_back(frame);
}

class IRsend {
 public:
  explicit IRsend(uint16_t) {}
  void begin() {}
  void sendGeneric(uint16_t headermark, uint32_t headerspace, uint16_t onemark, uint32_t onespace,
                   uint16_t zeromark, uint32_t zerospace, uint16_t footermark, uint32_t, uint32_t,
                   uint64_t data, uint16_t nbits, uint16_t frequency, bool MSBfirst,
                   uint16_t repeat, uint8_t) {
    SentFrame f;
    f.kind = "generic";
    f.headerMark = headermark;
    f.headerSpace = headerspace;
    f.oneMark = onemark;
    f.oneSpace = onespace;
    f.zeroMark = zeromark;
    f.zeroSpace = zerospace;
    f.footerMark = footermark;
    f.data = data;
    f.nbits = nbits;
    f.frequency = frequency;
    f.msbFirst = MSBfirst;
    f.repeat = repeat;
    record(f);
  }
  void sendRaw(const uint16_t buf[], uint16_t len, uint16_t hz) {
    SentFrame f;
    f.kind = "raw";
    f.raw.assign(buf, buf + len);
    f.frequency = hz;
    record(f);
  }
  // Same bit layouts as IRremoteESP8266
  uint16_t encodeRC5(uint8_t address, uint8_t command, bool key_released = false) {
    return (key_released << 11) | ((address & 0x1f) << 6) | (command & 0x3F);
  }
  uint16_t encodeRC5X(uint8_t address, uint8_t command, bool key_released = false) {
    const bool s2 = (command >> 6) & 1;
    return (static_cast<uint16_t>(s2) << 12) | encodeRC5(address, command, key_released);
  }
  void sendRC5(uint64_t data, uint16_t nbits) {
    SentFrame f;
    f.kind = "rc5";
    f.data = data;
    f.nbits = nbits;
    record(f);
  }
  uint64_t encodeRC6(uint32_t address, uint8_t command, uint16_t) {
    return ((address & 0xFFF) << 8) | (command & 0xFF);
  }
  uint64_t toggleRC6(uint64_t data, uint16_t) { return data ^ (1ULL << 16); }
  void sendRC6(uint64_t data, uint16_t nbits) {
    SentFrame f;
    f.kind = "rc6";
    f.data = data;
    f.nbits = nbits;
    record(f);
  }
};
