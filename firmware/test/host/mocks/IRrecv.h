// IRrecv stand-in: tests put the next capture in nextCapture()
#pragma once

#include <cstdint>
#include <vector>

#include "IRremoteESP8266.h"

class decode_results {
 public:
  decode_type_t decode_type = UNKNOWN;
  uint64_t value = 0;
  uint16_t bits = 0;
  bool repeat = false;
  std::vector<uint16_t> timings;   // what resultToRawArray() returns, in microseconds
};

inline decode_results& nextCapture() {
  static decode_results capture;
  return capture;
}

class IRrecv {
 public:
  IRrecv(uint16_t, uint16_t, uint8_t, bool) {}
  void enableIRIn() {}
  void disableIRIn() {}
  void resume() {}
  void setUnknownThreshold(uint16_t) {}
  bool decode(decode_results* results) {
    if (nextCapture().timings.empty()) return false;
    *results = nextCapture();
    return true;
  }
};
