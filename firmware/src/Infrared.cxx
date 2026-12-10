// SPDX-License-Identifier: MIT
// Copyright (c) 2023-2026 Grupo 11: Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * Source code of Infrared.h
 *
 * Parsed protocols are rebuilt bit by bit with the same layouts and timings the Flipper Zero
 * uses, so a .ir file from Flipper-IRDB sends the same frames here as on a Flipper.
 ***********************************************/
#include "Infrared.h"

#include <IRrecv.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRutils.h>

#include "PIN.h"

namespace {

constexpr uint16_t kCaptureBufferSize = 1024;  // ~500 marks/spaces: long AC frames fit
constexpr uint8_t kCaptureTimeoutMs = 50;      // this much silence ends a capture
constexpr uint16_t kMinUnknownSize = 12;       // shorter unknown captures are just noise
constexpr uint8_t kDutyPercent = 33;
constexpr uint16_t kDefaultFrequency = 38000;

// save_buffer = true: the capture survives resume(), so it can be stored after naming it
IRrecv irrecv(PIN::InfraredReceiver::DATA, kCaptureBufferSize, kCaptureTimeoutMs, true);
IRsend irsend(PIN::InfraredTransmitter::DATA);
decode_results results;
bool toggleBit = false;   // RC5/RC6 toggle bit: flips on every press, like a real remote

// Pulse distance / pulse width protocols (Flipper Zero timings, microseconds)
struct Timing {
  uint16_t headerMark;
  uint32_t headerSpace;
  uint16_t oneMark;
  uint32_t oneSpace;
  uint16_t zeroMark;
  uint32_t zeroSpace;
  uint16_t footerMark;
  uint32_t gap;        // minimum silence after a frame
  uint32_t period;     // minimum time from the start of one frame to the next (0 = none)
  uint16_t frequency;
  uint16_t repeats;    // extra frames after the first one
};

constexpr Timing kNec      {9000, 4500, 560, 1690, 560, 560, 560, 4000, 110000, 38000, 0};
constexpr Timing kSamsung  {4500, 4500, 550, 1650, 550, 550, 550, 4000, 108000, 38000, 0};
constexpr Timing kSirc     {2400, 600, 1200, 600, 600, 600, 0, 600, 45000, 40000, 2};
constexpr Timing kKaseikyo {3456, 1728, 432, 1296, 432, 432, 432, 4000, 130000, 38000, 0};
constexpr Timing kRca      {4000, 4000, 500, 2000, 500, 1000, 500, 8000, 0, 38000, 0};
constexpr Timing kPioneer  {8500, 4225, 500, 1500, 500, 500, 500, 26000, 0, 40000, 1};

// Every protocol here sends its bits least significant first
void sendFrame(const Timing& t, uint64_t data, uint16_t nbits) {
  irsend.sendGeneric(t.headerMark, t.headerSpace, t.oneMark, t.oneSpace, t.zeroMark, t.zeroSpace,
                     t.footerMark, t.gap, t.period, data, nbits, t.frequency, false, t.repeats,
                     kDutyPercent);
}

uint64_t byteAt(uint32_t value, unsigned shift) {
  return static_cast<uint64_t>(value & 0xFFU) << shift;
}

bool sendParsed(const IrFile::Signal& signal) {
  const std::string& protocol = signal.protocol;
  const uint32_t a = signal.address;
  const uint32_t c = signal.command;

  if (protocol == "NEC") {
    sendFrame(kNec, byteAt(a, 0) | byteAt(~a, 8) | byteAt(c, 16) | byteAt(~c, 24), 32);
  } else if (protocol == "NECext") {
    sendFrame(kNec, (a & 0xFFFFULL) | (static_cast<uint64_t>(c & 0xFFFFU) << 16), 32);
  } else if (protocol == "NEC42") {
    const uint64_t data = (a & 0x1FFFULL) | (static_cast<uint64_t>(~a & 0x1FFFU) << 13) |
                          byteAt(c, 26) | byteAt(~c, 34);
    sendFrame(kNec, data, 42);
  } else if (protocol == "NEC42ext") {
    sendFrame(kNec, (a & 0x3FFFFFFULL) | (static_cast<uint64_t>(c & 0xFFFFU) << 26), 42);
  } else if (protocol == "Samsung32") {
    sendFrame(kSamsung, byteAt(a, 0) | byteAt(a, 8) | byteAt(c, 16) | byteAt(~c, 24), 32);
  } else if (protocol == "SIRC" || protocol == "SIRC15" || protocol == "SIRC20") {
    const uint16_t nbits = (protocol == "SIRC") ? 12 : (protocol == "SIRC15") ? 15 : 20;
    const uint32_t addressMask = (nbits == 12) ? 0x1FU : (nbits == 15) ? 0xFFU : 0x1FFFU;
    sendFrame(kSirc, (c & 0x7FULL) | (static_cast<uint64_t>(a & addressMask) << 7), nbits);
  } else if (protocol == "Kaseikyo") {
    const uint8_t id = (a >> 24) & 0x3;
    const uint16_t vendor = (a >> 8) & 0xFFFF;
    const uint8_t genre1 = (a >> 4) & 0xF;
    const uint8_t genre2 = a & 0xF;
    uint8_t bytes[6];
    bytes[0] = vendor & 0xFF;
    bytes[1] = vendor >> 8;
    uint8_t parity = bytes[0] ^ bytes[1];
    parity = (parity & 0xF) ^ (parity >> 4);
    bytes[2] = (parity & 0xF) | (genre1 << 4);
    bytes[3] = (genre2 & 0xF) | ((c & 0xF) << 4);
    bytes[4] = (id << 6) | ((c >> 4) & 0x3F);
    bytes[5] = bytes[2] ^ bytes[3] ^ bytes[4];
    uint64_t data = 0;
    for (int i = 5; i >= 0; i--) data = (data << 8) | bytes[i];
    sendFrame(kKaseikyo, data, 48);
  } else if (protocol == "RCA") {
    const uint64_t data = (a & 0xFULL) | byteAt(c, 4) | (static_cast<uint64_t>(~a & 0xFU) << 12) |
                          byteAt(~c, 16);
    sendFrame(kRca, data, 24);
  } else if (protocol == "Pioneer") {
    // 32 bits plus a trailing 0 bit, as the Flipper sends it
    sendFrame(kPioneer, byteAt(a, 0) | byteAt(~a, 8) | byteAt(c, 16) | byteAt(~c, 24), 33);
  } else if (protocol == "RC5" || protocol == "RC5X") {
    irsend.sendRC5(irsend.encodeRC5X(a & 0x1F, c & 0x7F, toggleBit), kRC5XBits);
  } else if (protocol == "RC6") {
    uint64_t data = irsend.encodeRC6(a & 0xFF, c & 0xFF, kRC6Mode0Bits);
    if (toggleBit) data = irsend.toggleRC6(data, kRC6Mode0Bits);
    irsend.sendRC6(data, kRC6Mode0Bits);
  } else {
    return false;
  }
  toggleBit = !toggleBit;
  return true;
}

}  // namespace

void infraredBegin(void) {
  irsend.begin();
  irrecv.setUnknownThreshold(kMinUnknownSize);
}

void Receive_start(void) {
  Serial.flush();
  irrecv.enableIRIn();
  irrecv.resume();
}

bool Receive_check(void) {
  return irrecv.decode(&results);
}

void Receive_stop(void) {
  irrecv.disableIRIn();
}

bool capturedSignal(IrFile::Signal& out, std::string& info) {
  uint16_t* raw = resultToRawArray(&results);
  const uint16_t length = getCorrectedRawLength(&results);
  if (raw == nullptr || length == 0) {
    delete[] raw;
    return false;
  }
  out = IrFile::Signal();
  out.raw = true;
  out.frequency = kDefaultFrequency;   // the VS1838B can't measure it; 38 kHz is the usual one
  out.dutyCycle = kDutyPercent / 100.0f;
  out.timings.assign(raw, raw + length);
  delete[] raw;

  info = typeToString(results.decode_type, results.repeat).c_str();
  if (results.decode_type != decode_type_t::UNKNOWN) {
    info += " 0x";
    info += resultToHexidecimal(&results).substring(2).c_str();
    info += ", ";
    info += String(results.bits).c_str();
    info += " bits";
  }
  return true;
}

bool sendSignal(const IrFile::Signal& signal) {
  if (signal.raw) {
    if (signal.timings.empty()) return false;
    const uint32_t frequency = signal.frequency ? signal.frequency : kDefaultFrequency;
    irsend.sendRaw(signal.timings.data(), static_cast<uint16_t>(signal.timings.size()),
                   static_cast<uint16_t>(frequency > 65535U ? 65535U : frequency));
    return true;
  }
  return sendParsed(signal);
}
