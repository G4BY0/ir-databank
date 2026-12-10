#pragma once

#include <cstdio>

#include "Arduino.h"
#include "IRrecv.h"

inline uint16_t* resultToRawArray(const decode_results* results) {
  uint16_t* copy = new uint16_t[results->timings.size()];
  for (size_t i = 0; i < results->timings.size(); i++) copy[i] = results->timings[i];
  return copy;
}

inline uint16_t getCorrectedRawLength(const decode_results* results) {
  return static_cast<uint16_t>(results->timings.size());
}

inline String typeToString(decode_type_t type, bool = false) {
  switch (type) {
    case NEC: return "NEC";
    case SONY: return "SONY";
    case SAMSUNG: return "SAMSUNG";
    default: return "UNKNOWN";
  }
}

inline String resultToHexidecimal(const decode_results* results) {
  char text[24];
  snprintf(text, sizeof(text), "0x%llX", static_cast<unsigned long long>(results->value));
  return String(text);
}
