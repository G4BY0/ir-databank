// SPDX-License-Identifier: MIT
// Copyright (c) 2023-2026 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * Source code of Storage/IrFile.h
 *
 * Files are read as a stream, so a profile can be as big as the card allows: raw lines
 * with thousands of timings are parsed number by number and never held as one string.
 ***********************************************/
#include "Storage/IrFile.h"

#include <SD.h>
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <cstring>
#include <strings.h>

#include "PIN.h"

namespace IrFile {
namespace {

constexpr const char* kHeader = "Filetype: IR signals file\nVersion: 1\n";
constexpr const char* kTempName = "/.tmp.ir";   // inside kRoot; hidden from listings
constexpr size_t kMaxValue = 96;                // longest key or value kept (names, protocol...)
constexpr size_t kMaxTimings = 4096;            // longest raw signal loaded (AC remotes use ~600)

std::string trim(const std::string& text) {
  const size_t first = text.find_first_not_of(" \t");
  if (first == std::string::npos) return std::string();
  const size_t last = text.find_last_not_of(" \t");
  return text.substr(first, last - first + 1);
}

std::string baseName(const char* path) {
  const char* slash = strrchr(path, '/');
  return slash ? std::string(slash + 1) : std::string(path);
}

bool hasIrExtension(const std::string& name) {
  const size_t length = strlen(kExtension);
  return name.size() > length && strcasecmp(name.c_str() + name.size() - length, kExtension) == 0;
}

// Reads the key of the next line ("name", "type", "# a comment"...) up to ':' or the end of
// the line. With hasValue the file is left right after the ':', otherwise at the next line.
// Returns false at the end of the file.
bool nextKey(File& file, std::string& key, bool& hasValue) {
  key.clear();
  hasValue = false;
  if (!file.available()) return false;
  while (file.available()) {
    const int c = file.read();
    if (c == '\n') break;
    if (c == '\r') continue;
    if (c == ':') {
      hasValue = true;
      break;
    }
    if (key.size() < kMaxValue) key += static_cast<char>(c);
  }
  key = trim(key);
  return true;
}

void skipLine(File& file) {
  while (file.available()) {
    if (file.read() == '\n') return;
  }
}

std::string readValue(File& file) {
  std::string value;
  while (file.available()) {
    const int c = file.read();
    if (c == '\n') break;
    if (c == '\r') continue;
    if (value.size() < kMaxValue) value += static_cast<char>(c);
  }
  return trim(value);
}

// "9000 4500 560 1690 ..." -> microseconds. Values above 65535 are clipped.
void readTimings(File& file, std::vector<uint16_t>& out) {
  out.clear();
  uint32_t number = 0;
  bool inNumber = false;
  auto flush = [&]() {
    if (inNumber && out.size() < kMaxTimings) out.push_back(number > 65535U ? 65535U : number);
    number = 0;
    inNumber = false;
  };
  while (file.available()) {
    const int c = file.read();
    if (c >= '0' && c <= '9') {
      if (number < 10000000U) number = number * 10U + static_cast<uint32_t>(c - '0');
      inNumber = true;
      continue;
    }
    flush();
    if (c == '\n') break;
  }
  flush();
}

// "04 00 00 00" -> 0x00000004 (the bytes are little-endian)
uint32_t parseBytes(const std::string& value) {
  uint32_t result = 0;
  unsigned shift = 0;
  const char* p = value.c_str();
  while (*p != '\0' && shift < 32U) {
    char* end = nullptr;
    const unsigned long byte = strtoul(p, &end, 16);
    if (end == p) break;
    result |= static_cast<uint32_t>(byte & 0xFFUL) << shift;
    shift += 8U;
    p = end;
  }
  return result;
}

std::string formatBytes(uint32_t value) {
  char text[12];
  snprintf(text, sizeof(text), "%02X %02X %02X %02X", static_cast<unsigned>(value & 0xFF),
           static_cast<unsigned>((value >> 8) & 0xFF), static_cast<unsigned>((value >> 16) & 0xFF),
           static_cast<unsigned>((value >> 24) & 0xFF));
  return std::string(text);
}

// Reads a whole line of any length, without the line break. Returns false at the end of the file.
bool readLine(File& file, std::string& line) {
  line.clear();
  if (!file.available()) return false;
  while (file.available()) {
    const int c = file.read();
    if (c == '\n') break;
    if (c != '\r') line += static_cast<char>(c);
  }
  return true;
}

// "name: Power" -> true, name = "Power"
bool isNameLine(const std::string& line, std::string& name) {
  if (line.compare(0, 5, "name:") != 0) return false;
  name = trim(line.substr(5));
  return true;
}

// Says whether the signal at `position`, called `name`, is the one to load or remove
using Wanted = std::function<bool(size_t position, const std::string& name)>;

}  // namespace

bool begin(void) {
  pinMode(PIN::SD_t::chipSelect, OUTPUT);
  digitalWrite(PIN::SD_t::chipSelect, HIGH);
  if (!SD.begin(PIN::SD_t::chipSelect)) {
    Serial.println(F("No microSD card (or it isn't FAT32)."));
    return false;
  }
  if (!SD.exists(kRoot)) SD.mkdir(kRoot);
  return true;
}

std::vector<Entry> list(const std::string& folder) {
  std::vector<Entry> entries;
  File dir = SD.open(folder.c_str());
  if (!dir || !dir.isDirectory()) return entries;

  // getNextFileName() only reads the folder. openNextFile() would also open every file in it, and
  // each open searches the folder again: too slow with hundreds of remotes
  bool isFolder = false;
  for (String path = dir.getNextFileName(&isFolder); path.length() > 0; path = dir.getNextFileName(&isFolder)) {
    const std::string name = baseName(path.c_str());
    if (name.empty() || name[0] == '.' || name == "System Volume Information") continue;
    if (isFolder) {
      entries.push_back({name, true});
    } else if (hasIrExtension(name)) {
      entries.push_back({name.substr(0, name.size() - strlen(kExtension)), false});
    }
  }
  dir.close();

  std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
    if (a.isFolder != b.isFolder) return a.isFolder;
    return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
  });
  return entries;
}

std::string profilePath(const std::string& folder, const std::string& name) {
  return folder + "/" + name + kExtension;
}

bool createProfile(const std::string& path) {
  if (SD.exists(path.c_str())) return false;
  File file = SD.open(path.c_str(), FILE_WRITE);
  if (!file) return false;
  file.print(kHeader);
  file.close();
  return true;
}

bool deleteProfile(const std::string& path) {
  return SD.remove(path.c_str());
}

std::vector<std::string> signalNames(const std::string& path) {
  std::vector<std::string> names;
  File file = SD.open(path.c_str(), FILE_READ);
  if (!file) return names;

  std::string key;
  bool hasValue = false;
  while (nextKey(file, key, hasValue)) {
    if (!hasValue) continue;
    if (key == "name") {
      names.push_back(readValue(file));
    } else {
      skipLine(file);
    }
  }
  file.close();
  return names;
}

static bool loadBlock(const std::string& path, const Wanted& wanted, Signal& out) {
  File file = SD.open(path.c_str(), FILE_READ);
  if (!file) return false;

  out = Signal();
  bool inBlock = false;
  size_t index = 0;
  std::string key;
  bool hasValue = false;
  while (nextKey(file, key, hasValue)) {
    if (!hasValue) continue;
    if (key == "name") {
      const std::string value = readValue(file);
      if (inBlock) break;   // the next signal starts: done
      if (wanted(index++, value)) {
        inBlock = true;
        out.name = value;
      }
      continue;
    }
    if (!inBlock || key[0] == '#') {
      skipLine(file);
      continue;
    }
    if (key == "data") {
      readTimings(file, out.timings);
      continue;
    }
    const std::string value = readValue(file);
    if (key == "type") {
      out.raw = (value == "raw");
    } else if (key == "protocol") {
      out.protocol = value;
    } else if (key == "address") {
      out.address = parseBytes(value);
    } else if (key == "command") {
      out.command = parseBytes(value);
    } else if (key == "frequency") {
      out.frequency = strtoul(value.c_str(), nullptr, 10);
    } else if (key == "duty_cycle") {
      out.dutyCycle = strtof(value.c_str(), nullptr);
    }
  }
  file.close();

  if (!inBlock) return false;
  return out.raw ? !out.timings.empty() : !out.protocol.empty();
}

bool load(const std::string& path, const std::string& name, Signal& out) {
  return loadBlock(path, [&](size_t, const std::string& found) { return found == name; }, out);
}

bool loadAt(const std::string& path, size_t index, Signal& out) {
  return loadBlock(path, [&](size_t position, const std::string&) { return position == index; }, out);
}

bool append(const std::string& path, const Signal& signal, const std::string& comment) {
  // Look at the end of the file: new files get the header, and a missing final line break is added
  bool isEmpty = true;
  bool needsLineBreak = false;
  File existing = SD.open(path.c_str(), FILE_READ);
  if (existing) {
    const size_t size = existing.size();
    isEmpty = (size == 0);
    if (!isEmpty && existing.seek(size - 1)) needsLineBreak = (existing.read() != '\n');
    existing.close();
  }

  File file = SD.open(path.c_str(), FILE_APPEND);
  if (!file) return false;
  if (isEmpty) file.print(kHeader);
  if (needsLineBreak) file.print('\n');

  file.print("# \n");
  if (!comment.empty()) {
    file.print("# ");
    file.print(comment.c_str());
    file.print('\n');
  }
  file.print("name: ");
  file.print(signal.name.c_str());
  file.print('\n');
  if (signal.raw) {
    file.print("type: raw\n");
    file.printf("frequency: %lu\n", static_cast<unsigned long>(signal.frequency));
    file.printf("duty_cycle: %.6f\n", static_cast<double>(signal.dutyCycle));
    file.print("data:");
    for (const uint16_t timing : signal.timings) {
      file.print(' ');
      file.print(timing);
    }
    file.print('\n');
  } else {
    file.print("type: parsed\n");
    file.printf("protocol: %s\n", signal.protocol.c_str());
    file.printf("address: %s\n", formatBytes(signal.address).c_str());
    file.printf("command: %s\n", formatBytes(signal.command).c_str());
  }
  const bool ok = (file.getWriteError() == 0);
  file.close();
  return ok;
}

static bool removeBlock(const std::string& path, const Wanted& wanted) {
  const std::string tempPath = std::string(kRoot) + kTempName;
  File in = SD.open(path.c_str(), FILE_READ);
  if (!in) return false;
  File out = SD.open(tempPath.c_str(), FILE_WRITE);
  if (!out) {
    in.close();
    return false;
  }

  // Comment lines ("# ...") go with the signal that follows them, so they wait in `pending`
  // until we know whether that signal is the one being removed.
  bool found = false;
  bool skipping = false;
  size_t index = 0;
  std::string line;
  std::string lineName;
  std::vector<std::string> pending;
  auto writePending = [&]() {
    for (const auto& comment : pending) {
      out.print(comment.c_str());
      out.print('\n');
    }
    pending.clear();
  };

  while (readLine(in, line)) {
    if (!line.empty() && line[0] == '#') {
      pending.push_back(line);
      continue;
    }
    if (isNameLine(line, lineName)) {
      skipping = !found && wanted(index++, lineName);
      if (skipping) {
        found = true;
        pending.clear();
        continue;
      }
    }
    if (skipping) continue;
    writePending();
    out.print(line.c_str());
    out.print('\n');
  }
  writePending();
  in.close();
  out.close();

  if (!found) {
    SD.remove(tempPath.c_str());
    return false;
  }
  return SD.remove(path.c_str()) && SD.rename(tempPath.c_str(), path.c_str());
}

bool remove(const std::string& path, const std::string& name) {
  return removeBlock(path, [&](size_t, const std::string& found) { return found == name; });
}

bool removeAt(const std::string& path, size_t index) {
  return removeBlock(path, [&](size_t position, const std::string&) { return position == index; });
}

};  // namespace IrFile
