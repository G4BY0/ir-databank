#pragma once
#include <cstdint>

enum decode_type_t { UNKNOWN = -1, UNUSED = 0, NEC = 3, SONY = 4, SAMSUNG = 7 };

const uint16_t kRC5XBits = 13;
const uint16_t kRC6Mode0Bits = 20;
