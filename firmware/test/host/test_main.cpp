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
#include "Tools/ListNav.h"
#include "Universal.h"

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

static void testListingDoesNotOpenEveryFile() {
  card().clear();
  IrFile::begin();
  for (int i = 0; i < 300; i++) card().files["/infrared/remote" + std::to_string(i) + ".ir"] = "";
  card().opens = 0;
  CHECK(IrFile::list("/infrared").size() == 300);
  CHECK(card().opens == 1);   // just the folder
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

// Like the Flipper's universal TV remote: one "Power" per brand, all in the same file
static void writeUniversalFile(const char* path) {
  card().clear();
  IrFile::begin();
  card().files[path] =
      "Filetype: IR signals file\nVersion: 1\n"
      "# LG\nname: Power\ntype: parsed\nprotocol: NEC\naddress: 04 00 00 00\ncommand: 08 00 00 00\n"
      "# Samsung\nname: Power\ntype: parsed\nprotocol: Samsung32\naddress: 07 00 00 00\ncommand: 02 00 00 00\n"
      "# Old set\nname: Power\ntype: raw\nfrequency: 36000\nduty_cycle: 0.330000\ndata: 889 889 1778\n"
      "# LG\nname: Vol_up\ntype: parsed\nprotocol: NEC\naddress: 04 00 00 00\ncommand: 02 00 00 00\n";
}

static void testRepeatedNamesLoadByPosition() {
  const char* path = "/infrared/universal_tv.ir";
  writeUniversalFile(path);
  CHECK((IrFile::signalNames(path) == std::vector<std::string>{"Power", "Power", "Power", "Vol_up"}));

  IrFile::Signal s;
  CHECK(IrFile::loadAt(path, 1, s) && s.protocol == "Samsung32" && s.address == 0x07 && s.command == 0x02);
  CHECK(IrFile::loadAt(path, 2, s) && s.raw && s.frequency == 36000 && s.timings == (std::vector<uint16_t>{889, 889, 1778}));
  CHECK(IrFile::loadAt(path, 3, s) && s.name == "Vol_up" && s.command == 0x02);
  CHECK(!IrFile::loadAt(path, 4, s));
}

static void testRemoveByPositionKeepsTheOthers() {
  const char* path = "/infrared/universal_tv.ir";
  writeUniversalFile(path);

  CHECK(IrFile::removeAt(path, 1));
  CHECK((IrFile::signalNames(path) == std::vector<std::string>{"Power", "Power", "Vol_up"}));
  IrFile::Signal s;
  CHECK(IrFile::loadAt(path, 0, s) && s.protocol == "NEC" && s.address == 0x04);
  CHECK(IrFile::loadAt(path, 1, s) && s.raw);
  CHECK(card().files[path].find("# Samsung") == std::string::npos);   // its comment goes with it
  CHECK(card().files[path].find("# Old set") != std::string::npos);

  const std::string before = card().files[path];
  CHECK(!IrFile::removeAt(path, 9));
  CHECK(card().files[path] == before);
}

static void testPicksTheCodesThatTurnThingsOff() {
  struct Case {
    std::vector<std::string> names;
    std::vector<size_t> want;
  };
  const std::vector<Case> cases = {
      {{"Power", "Vol_up"}, {0}},
      {{"Vol_up", "POWER"}, {1}},
      {{"Power_on", "Power_off", "Vol_up"}, {1}},
      {{"Power", "Power_off"}, {1}},             // an off code beats the toggle, which could turn it back on
      {{"Cool_24", "Off", "Heat_20"}, {1}},      // air conditioners
      {{"AC_Off"}, {0}},
      {{"power off"}, {0}},
      {{"On_Off"}, {0}},                         // a toggle with another name
      {{"On/Off"}, {0}},
      {{"PWR"}, {0}},
      {{"Standby"}, {0}},
      {{"Power", "Power", "Power", "Vol_up"}, {0, 1, 2}},   // the Flipper's universal files
      {{"Power_on"}, {}},                        // never turns anything on
      {{"Timer_off", "Sleep_off", "Light_off"}, {}},
      {{"Power_off_timer"}, {}},
      {{"Power_save", "Mute"}, {}},
      {{}, {}},
  };
  for (const auto& c : cases) CHECK(Universal::offSignals(c.names) == c.want);
}

static std::string oneSignal(const char* name, const char* protocol, const char* address, const char* command) {
  return std::string("# \nname: ") + name + "\ntype: parsed\nprotocol: " + protocol + "\naddress: " + address +
         "\ncommand: " + command + "\n";
}

static void writeBankOfTvs() {
  const std::string header = "Filetype: IR signals file\nVersion: 1\n";
  card().clear();
  IrFile::begin();
  for (const char* folder : {"/infrared/TVs", "/infrared/TVs/LG", "/infrared/TVs/Old", "/infrared/TVs/Samsung", "/infrared/TVs/Weird"}) SD.mkdir(folder);
  card().files["/infrared/TVs/NoPower.ir"] = header + oneSignal("Vol_up", "NEC", "04 00 00 00", "02 00 00 00");
  card().files["/infrared/TVs/LG/LG.ir"] = header + oneSignal("Power", "NEC", "04 00 00 00", "08 00 00 00") +
                                           oneSignal("Vol_up", "NEC", "04 00 00 00", "02 00 00 00");
  card().files["/infrared/TVs/LG/LG_OLED.ir"] = header + oneSignal("Power", "NEC", "04 00 00 00", "08 00 00 00");
  card().files["/infrared/TVs/Old/Old.ir"] = header + "# \nname: Power\ntype: raw\nfrequency: 36000\nduty_cycle: 0.330000\ndata: 889 889 1778\n";
  card().files["/infrared/TVs/Samsung/Samsung.ir"] = header + oneSignal("Power_on", "Samsung32", "07 00 00 00", "99 00 00 00") +
                                                     oneSignal("Power_off", "Samsung32", "07 00 00 00", "98 00 00 00") +
                                                     oneSignal("Power", "Samsung32", "07 00 00 00", "02 00 00 00");
  card().files["/infrared/TVs/Weird/Weird.ir"] = header + oneSignal("Power", "Marantz", "01 00 00 00", "02 00 00 00");
}

static void testTurnsOffEveryTvOnce() {
  writeBankOfTvs();
  allSent().clear();
  std::vector<std::string> visited;
  Universal::Progress progress;
  const bool finished = Universal::turnOff("/infrared/TVs", [&](const std::string& path, const Universal::Progress&) {
    if (visited.empty() || visited.back() != path) visited.push_back(path);
    return true;
  }, progress);

  CHECK(finished);
  CHECK((visited == std::vector<std::string>{"/infrared/TVs/NoPower.ir", "/infrared/TVs/LG/LG.ir", "/infrared/TVs/LG/LG_OLED.ir",
                                             "/infrared/TVs/Old/Old.ir", "/infrared/TVs/Samsung/Samsung.ir", "/infrared/TVs/Weird/Weird.ir"}));
  CHECK(progress.profiles == 6 && progress.sent == 3 && progress.repeated == 1 && progress.unsupported == 1);

  // What actually went out: LG's power, the old set's raw signal and Samsung's OFF (0x98), not its toggle
  CHECK(allSent().size() == 3);
  if (allSent().size() == 3) {
    CHECK(reverseBits(allSent()[0].data, 32) == 0x20DF10EFULL);
    CHECK(allSent()[1].kind == "raw" && allSent()[1].raw == (std::vector<uint16_t>{889, 889, 1778}));
    CHECK(((allSent()[2].data >> 16) & 0xFF) == 0x98);
  }
}

static void testStopsBetweenProfiles() {
  writeBankOfTvs();
  allSent().clear();
  Universal::Progress progress;
  const bool finished = Universal::turnOff("/infrared/TVs", [&](const std::string& path, const Universal::Progress&) {
    return path != "/infrared/TVs/Old/Old.ir";   // a button is pressed when it gets to Old
  }, progress);
  CHECK(!finished);
  CHECK(progress.sent == 1 && allSent().size() == 1);   // only LG's code went out
}

static void testStopsInTheMiddleOfAUniversalFile() {
  writeUniversalFile("/infrared/universal_tv.ir");   // three "Power" codes in one profile
  allSent().clear();
  Universal::Progress progress;
  const bool finished = Universal::turnOff("/infrared", [&](const std::string&, const Universal::Progress& p) {
    return p.sent < 2;   // pressed after the second code
  }, progress);
  CHECK(!finished);
  CHECK(progress.sent == 2 && allSent().size() == 2);
}

// A whole frame as a receiver captures it: every timing off by up to +-percent (always the same noise)
static std::vector<uint16_t> capture(uint16_t headerMark, uint16_t headerSpace, uint32_t data, int percent) {
  std::vector<uint32_t> exact = {headerMark, headerSpace};
  for (int bit = 0; bit < 32; bit++) {
    exact.push_back(560);
    exact.push_back((data >> bit) & 1U ? 1690 : 560);
  }
  exact.push_back(560);
  std::vector<uint16_t> timings;
  uint32_t noise = 12345;
  for (const uint32_t t : exact) {
    noise = noise * 1103515245U + 12345U;
    const int off = percent == 0 ? 0 : static_cast<int>((noise >> 16) % (2U * percent + 1U)) - percent;
    timings.push_back(static_cast<uint16_t>(t + static_cast<int>(t) * off / 100));
  }
  return timings;
}

static void addRawProfile(const std::string& path, const std::vector<uint16_t>& timings) {
  IrFile::Signal power;
  power.name = "Power";
  power.raw = true;
  power.timings = timings;
  CHECK(IrFile::append(path, power));
}

static Universal::Progress sendAll(const std::string& folder) {
  allSent().clear();
  Universal::Progress progress;
  CHECK(Universal::turnOff(folder, [](const std::string&, const Universal::Progress&) { return true; }, progress));
  return progress;
}

static void testTwoCapturesOfTheSameCodeGoOutOnce() {
  card().clear();
  IrFile::begin();
  addRawProfile("/infrared/a.ir", capture(9000, 4500, 0xF708FB04, 0));
  addRawProfile("/infrared/b.ir", capture(9000, 4500, 0xF708FB04, 8));    // 8 % off, like a real receiver
  addRawProfile("/infrared/c.ir", capture(9000, 4500, 0xF708FB04, 12));
  const Universal::Progress progress = sendAll("/infrared");
  CHECK(progress.sent == 1 && progress.repeated == 2 && allSent().size() == 1);
}

static void testDifferentCodesAreNeverMixedUp() {
  card().clear();
  IrFile::begin();
  addRawProfile("/infrared/a.ir", capture(9000, 4500, 0xF708FB04, 8));   // LG power
  addRawProfile("/infrared/b.ir", capture(9000, 4500, 0xF609FB04, 8));   // LG mute: two bits apart
  addRawProfile("/infrared/c.ir", capture(4500, 4500, 0xF708FB04, 8));   // same bits, Samsung's header
  const Universal::Progress progress = sendAll("/infrared");
  CHECK(progress.sent == 3 && progress.repeated == 0 && allSent().size() == 3);
}

// What a person does with UP/DOWN, as the list sees it: polled every 10 ms
struct Press {
  int direction;
  uint32_t ms;
};

struct Moves {
  std::vector<size_t> steps;       // every non-zero result, in order
  std::vector<uint32_t> times;     // when it happened
};

static Moves play(const std::vector<Press>& presses, size_t jump) {
  ListNav::Repeater repeater;
  Moves moves;
  uint32_t now = 1000;
  for (const auto& press : presses) {
    for (const uint32_t end = now + press.ms; now < end; now += 10) {
      const size_t step = repeater.update(press.direction, now, jump);
      if (step == 0) continue;
      moves.steps.push_back(step);
      moves.times.push_back(now - 1000);
    }
  }
  return moves;
}

static void testSingleStepsWrapAroundTheList() {
  CHECK(ListNav::move(3, 12, +1, 1) == 4);
  CHECK(ListNav::move(3, 12, -1, 1) == 2);
  CHECK(ListNav::move(11, 12, +1, 1) == 0);
  CHECK(ListNav::move(0, 12, -1, 1) == 11);
  CHECK(ListNav::move(0, 1, +1, 1) == 0);
}

static void testPageJumpsStopAtTheEnds() {
  CHECK(ListNav::move(2, 12, +1, 5) == 7);
  CHECK(ListNav::move(9, 12, +1, 5) == 11);   // past the end: the last item, not the first
  CHECK(ListNav::move(11, 12, +1, 5) == 11);
  CHECK(ListNav::move(8, 12, -1, 5) == 3);
  CHECK(ListNav::move(3, 12, -1, 5) == 0);
  CHECK(ListNav::move(0, 12, -1, 5) == 0);
}

static void testShortPressMovesOnce() {
  const Moves moves = play({{+1, 150}, {0, 300}}, 5);
  CHECK((moves.steps == std::vector<size_t>{1}));
  CHECK(!moves.times.empty() && moves.times[0] < 100);   // feels instant
}

static void testHoldingJumpsByPages() {
  // 2 s held: one item right away, then nothing until half a second, then a page every 250 ms
  const Moves moves = play({{+1, 2000}, {0, 100}}, 5);
  CHECK(moves.steps.size() == 7);
  CHECK(!moves.steps.empty() && moves.steps[0] == 1);
  for (size_t i = 1; i < moves.steps.size(); i++) {
    CHECK(moves.steps[i] == 5);
    CHECK(moves.times[i] >= 500);
    if (i > 1) CHECK(moves.times[i] - moves.times[i - 1] == 250);
  }
}

static void testContactBounceIsOnePress() {
  const Moves moves = play({{+1, 10}, {0, 10}, {+1, 10}, {0, 10}, {+1, 150}, {0, 10}, {+1, 10}, {0, 200}}, 5);
  CHECK((moves.steps == std::vector<size_t>{1}));
}

static void testDoubleTapIsTwoMoves() {
  const Moves moves = play({{-1, 80}, {0, 80}, {-1, 80}, {0, 100}}, 5);
  CHECK((moves.steps == std::vector<size_t>{1, 1}));
}

static void testGoingFromDownToUpIsANewPress() {
  const Moves moves = play({{+1, 120}, {-1, 120}, {0, 100}}, 5);
  CHECK((moves.steps == std::vector<size_t>{1, 1}));
}

int main() {
  infraredBegin();
  testCreateAppendLoadRemove();
  testReadsFlipperFiles();
  testListsFolders();
  testListingDoesNotOpenEveryFile();
  testEncodersMatchKnownCodes();
  testCaptureBecomesRawSignal();
  testRepeatedNamesLoadByPosition();
  testRemoveByPositionKeepsTheOthers();
  testPicksTheCodesThatTurnThingsOff();
  testTurnsOffEveryTvOnce();
  testStopsBetweenProfiles();
  testStopsInTheMiddleOfAUniversalFile();
  testTwoCapturesOfTheSameCodeGoOutOnce();
  testDifferentCodesAreNeverMixedUp();
  testSingleStepsWrapAroundTheList();
  testPageJumpsStopAtTheEnds();
  testShortPressMovesOnce();
  testHoldingJumpsByPages();
  testContactBounceIsOnePress();
  testDoubleTapIsTwoMoves();
  testGoingFromDownToUpIsANewPress();
  printf("%d checks, %d failed\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
