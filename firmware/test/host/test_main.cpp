// Host tests for the .ir storage (Storage/IrFile) and the IR encoders (Infrared).
// They run on a PC with in-memory mocks of the SD card and IRremoteESP8266:
//   bash firmware/test/host/run.sh
#include <cstdio>
#include <string>
#include <vector>

#include "IRrecv.h"
#include "IRsend.h"
#include "Infrared.h"
#include "SD.h"
#include "Storage/IrFile.h"

static int checks = 0;
static int failures = 0;

#define CHECK(condition)                                                          \
  do {                                                                            \
    checks++;                                                                     \
    if (!(condition)) {                                                           \
      failures++;                                                                 \
      printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #condition);                 \
    }                                                                             \
  } while (0)

// Transmission order is LSB first; code lists (and IRremoteESP8266) write it MSB first
static uint64_t reverseBits(uint64_t value, int nbits) {
  uint64_t result = 0;
  for (int i = 0; i < nbits; i++) {
    result = (result << 1) | (value & 1);
    value >>= 1;
  }
  return result;
}

static IrFile::Signal parsed(const char* protocol, uint32_t address, uint32_t command) {
  IrFile::Signal s;
  s.protocol = protocol;
  s.address = address;
  s.command = command;
  return s;
}

static std::string rawLine(size_t count, uint32_t big = 0) {
  std::string line = "data:";
  for (size_t i = 0; i < count; i++) line += " " + std::to_string(i == 1 && big ? big : 400 + i % 900);
  return line;
}

static void testCreateAppendLoadRemove() {
  card().clear();
  CHECK(IrFile::begin());
  CHECK(SD.exists("/infrared"));

  const std::string path = IrFile::profilePath(IrFile::kRoot, "LG TV");
  CHECK(path == "/infrared/LG TV.ir");
  CHECK(IrFile::createProfile(path));
  CHECK(!IrFile::createProfile(path));   // already exists: never wiped
  CHECK(card().files[path] == "Filetype: IR signals file\nVersion: 1\n");

  IrFile::Signal power;
  power.name = "Power";
  power.raw = true;
  power.timings = {9000, 4500, 560, 1690, 560};
  IrFile::Signal volume = power;
  volume.name = "Vol +";
  volume.timings = {9000, 4500, 560, 560, 560};
  IrFile::Signal mute = power;
  mute.name = "Mute";
  mute.timings = {1, 2, 3};

  CHECK(IrFile::append(path, power, "learned: NEC 0x20DF10EF, 32 bits"));
  CHECK(IrFile::append(path, volume));
  CHECK(IrFile::append(path, mute));

  // v1 kept only the last one: all three must be there
  std::vector<std::string> names = IrFile::signalNames(path);
  CHECK((names == std::vector<std::string>{"Power", "Vol +", "Mute"}));

  IrFile::Signal loaded;
  CHECK(IrFile::load(path, "Vol +", loaded));
  CHECK(loaded.raw);
  CHECK(loaded.frequency == 38000);
  CHECK(loaded.timings == volume.timings);
  CHECK(!IrFile::load(path, "Nope", loaded));

  // Remove the middle one: the others and their comments stay
  CHECK(IrFile::remove(path, "Vol +"));
  CHECK(!IrFile::remove(path, "Vol +"));
  names = IrFile::signalNames(path);
  CHECK((names == std::vector<std::string>{"Power", "Mute"}));
  CHECK(card().files[path].find("# learned: NEC 0x20DF10EF") != std::string::npos);
  CHECK(card().files[path].rfind("Filetype: IR signals file\nVersion: 1\n", 0) == 0);
  CHECK(IrFile::load(path, "Mute", loaded) && loaded.timings == mute.timings);
  CHECK(!SD.exists("/infrared/.tmp.ir"));

  // Remove the first one too
  CHECK(IrFile::remove(path, "Power"));
  CHECK((IrFile::signalNames(path) == std::vector<std::string>{"Mute"}));

  CHECK(IrFile::deleteProfile(path));
  CHECK(!SD.exists(path.c_str()));
}

static void testReadsFlipperFiles() {
  card().clear();
  IrFile::begin();
  // As found in Flipper-IRDB, with Windows line endings and comments (one with a colon)
  std::string content =
      "Filetype: IR signals file\r\nVersion: 1\r\n#\r\n# For LG TV Unknown Model\r\n"
      "# Model: 42LB650V\r\n# \r\n"
      "name: Power\r\ntype: parsed\r\nprotocol: NEC\r\naddress: 04 00 00 00\r\ncommand: 08 00 00 00\r\n"
      "# \r\n"
      "name: Vol_up\r\ntype: parsed\r\nprotocol: NECext\r\naddress: 00 7F 00 00\r\ncommand: 15 EA 00 00\r\n"
      "# \r\n"
      "name: Cool_24\r\ntype: raw\r\nfrequency: 38000\r\nduty_cycle: 0.330000\r\n" +
      rawLine(600, 70000) + "\r\n";
  card().files["/infrared/LG.ir"] = content;

  CHECK((IrFile::signalNames("/infrared/LG.ir") == std::vector<std::string>{"Power", "Vol_up", "Cool_24"}));

  IrFile::Signal s;
  CHECK(IrFile::load("/infrared/LG.ir", "Power", s));
  CHECK(!s.raw && s.protocol == "NEC" && s.address == 0x04 && s.command == 0x08);
  CHECK(IrFile::load("/infrared/LG.ir", "Vol_up", s));
  CHECK(s.protocol == "NECext" && s.address == 0x7F00 && s.command == 0xEA15);
  CHECK(IrFile::load("/infrared/LG.ir", "Cool_24", s));
  CHECK(s.raw && s.timings.size() == 600);
  CHECK(s.timings[0] == 400 && s.timings[1] == 65535);   // 70000 doesn't fit: clipped
  CHECK(s.dutyCycle > 0.32f && s.dutyCycle < 0.34f);

  // Appending to a file whose last line has no line break must not glue two lines together
  card().files["/infrared/NoEOL.ir"] = "Filetype: IR signals file\nVersion: 1\n# \nname: A\ntype: raw\nfrequency: 38000\nduty_cycle: 0.330000\ndata: 1 2 3";
  IrFile::Signal b;
  b.name = "B";
  b.raw = true;
  b.timings = {4, 5, 6};
  CHECK(IrFile::append("/infrared/NoEOL.ir", b));
  CHECK(IrFile::load("/infrared/NoEOL.ir", "A", s) && s.timings == (std::vector<uint16_t>{1, 2, 3}));
  CHECK(IrFile::load("/infrared/NoEOL.ir", "B", s) && s.timings == b.timings);
}

static void testListsFolders() {
  card().clear();
  IrFile::begin();
  SD.mkdir("/infrared/TVs");
  SD.mkdir("/infrared/ACs");
  SD.mkdir("/infrared/.hidden");
  card().files["/infrared/zeta.ir"] = "";
  card().files["/infrared/Alpha.IR"] = "";
  card().files["/infrared/notes.txt"] = "";
  card().files["/infrared/.tmp.ir"] = "";
  card().files["/infrared/TVs/LG.ir"] = "";

  const auto entries = IrFile::list("/infrared");
  CHECK(entries.size() == 4);
  if (entries.size() == 4) {
    CHECK(entries[0].isFolder && entries[0].name == "ACs");
    CHECK(entries[1].isFolder && entries[1].name == "TVs");
    CHECK(!entries[2].isFolder && entries[2].name == "Alpha");
    CHECK(!entries[3].isFolder && entries[3].name == "zeta");
  }
  const auto tvs = IrFile::list("/infrared/TVs");
  CHECK(tvs.size() == 1 && tvs[0].name == "LG");
}

static void testEncodersMatchKnownCodes() {
  // LG TV power: NEC address 0x04, command 0x08 = 0x20DF10EF
  CHECK(sendSignal(parsed("NEC", 0x04, 0x08)));
  CHECK(lastSent().kind == "generic" && !lastSent().msbFirst);
  CHECK(lastSent().nbits == 32 && lastSent().frequency == 38000);
  CHECK(lastSent().headerMark == 9000 && lastSent().headerSpace == 4500);
  CHECK(lastSent().oneSpace == 1690 && lastSent().zeroSpace == 560 && lastSent().footerMark == 560);
  CHECK(reverseBits(lastSent().data, 32) == 0x20DF10EFULL);

  // NECext keeps the 16-bit address and command as they are
  CHECK(sendSignal(parsed("NECext", 0x7F00, 0xEA15)));
  CHECK(lastSent().data == 0xEA157F00ULL && lastSent().nbits == 32);

  // NEC42: 13-bit address and its inverse, command and its inverse
  CHECK(sendSignal(parsed("NEC42", 0x1C3, 0x5A)));
  CHECK(lastSent().nbits == 42);
  CHECK((lastSent().data & 0x1FFF) == 0x1C3 && ((lastSent().data >> 13) & 0x1FFF) == (~0x1C3u & 0x1FFF));
  CHECK(((lastSent().data >> 26) & 0xFF) == 0x5A && ((lastSent().data >> 34) & 0xFF) == 0xA5);

  // Samsung TV power: Samsung32 address 0x07, command 0x02 = 0xE0E040BF
  CHECK(sendSignal(parsed("Samsung32", 0x07, 0x02)));
  CHECK(lastSent().headerMark == 4500 && lastSent().nbits == 32);
  CHECK(reverseBits(lastSent().data, 32) == 0xE0E040BFULL);

  // Sony TV power: SIRC address 1, command 0x15 = 0xA90 (12 bits), sent 3 times at 40 kHz
  CHECK(sendSignal(parsed("SIRC", 0x01, 0x15)));
  CHECK(lastSent().nbits == 12 && lastSent().frequency == 40000 && lastSent().repeat == 2);
  CHECK(lastSent().oneMark == 1200 && lastSent().zeroMark == 600 && lastSent().footerMark == 0);
  CHECK(reverseBits(lastSent().data, 12) == 0xA90ULL);
  CHECK(sendSignal(parsed("SIRC20", 0x1ABC, 0x15)));
  CHECK(lastSent().nbits == 20 && lastSent().data == ((0x1ABCULL << 7) | 0x15));

  // Panasonic TV power: Kaseikyo address 80 02 20 00, command D0 03 = 0x40040100BCBD
  CHECK(sendSignal(parsed("Kaseikyo", 0x00200280, 0x03D0)));
  CHECK(lastSent().nbits == 48 && lastSent().headerMark == 3456);
  CHECK(reverseBits(lastSent().data, 48) == 0x40040100BCBDULL);

  // RCA: 4-bit address, 8-bit command, then both inverted
  CHECK(sendSignal(parsed("RCA", 0xF, 0x54)));
  CHECK(lastSent().nbits == 24 && lastSent().data == (0xFULL | (0x54ULL << 4) | (0x0ULL << 12) | (0xABULL << 16)));

  // Pioneer: NEC-like at 40 kHz with a trailing 0 bit, sent twice
  CHECK(sendSignal(parsed("Pioneer", 0xA5, 0x1C)));
  CHECK(lastSent().nbits == 33 && lastSent().frequency == 40000 && lastSent().repeat == 1);
  CHECK(lastSent().data == (0xA5ULL | (0x5AULL << 8) | (0x1CULL << 16) | (0xE3ULL << 24)));

  // RC5 / RC6: the toggle bit flips on every press
  CHECK(sendSignal(parsed("RC5", 0x00, 0x0C)));
  CHECK(lastSent().kind == "rc5" && lastSent().nbits == 13);
  const uint64_t first = lastSent().data;
  CHECK(sendSignal(parsed("RC5", 0x00, 0x0C)));
  CHECK((first ^ lastSent().data) == (1u << 11));
  CHECK(sendSignal(parsed("RC5X", 0x05, 0x4C)));
  CHECK(((lastSent().data >> 12) & 1) == 1);   // 7th command bit goes in the field bit
  CHECK(sendSignal(parsed("RC6", 0x00, 0x0C)));
  CHECK(lastSent().kind == "rc6" && lastSent().nbits == 20 && (lastSent().data & 0xFFFF) == 0x000C);

  // Unknown protocols are refused, not sent wrong
  CHECK(!sendSignal(parsed("Marantz", 1, 2)));

  // Raw signals go out as they are
  IrFile::Signal raw;
  raw.raw = true;
  raw.frequency = 36000;
  raw.timings = {889, 889, 1778};
  CHECK(sendSignal(raw));
  CHECK(lastSent().kind == "raw" && lastSent().frequency == 36000 && lastSent().raw == raw.timings);
}

static void testCaptureBecomesRawSignal() {
  nextCapture() = decode_results();
  nextCapture().decode_type = NEC;
  nextCapture().value = 0x20DF10EF;
  nextCapture().bits = 32;
  nextCapture().timings = {9000, 4500, 560, 1690, 560};

  Receive_start();
  CHECK(Receive_check());
  IrFile::Signal signal;
  std::string info;
  CHECK(capturedSignal(signal, info));
  CHECK(signal.raw && signal.frequency == 38000);
  CHECK(signal.timings == nextCapture().timings);
  CHECK(info == "NEC 0x20DF10EF, 32 bits");

  nextCapture().decode_type = UNKNOWN;
  CHECK(Receive_check());
  CHECK(capturedSignal(signal, info) && info == "UNKNOWN");
}

int main() {
  infraredBegin();
  testCreateAppendLoadRemove();
  testReadsFlipperFiles();
  testListsFolders();
  testEncodersMatchKnownCodes();
  testCaptureBecomesRawSignal();
  printf("%d checks, %d failed\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
