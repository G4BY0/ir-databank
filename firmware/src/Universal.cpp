// SPDX-License-Identifier: MIT
// Copyright (c) 2023-2026 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * Source code of Universal.h
 ***********************************************/
#include "Universal.h"

#include <Arduino.h>
#include <algorithm>
#include <cctype>

#include "Infrared.h"
#include "Storage/IrFile.h"

namespace Universal {
namespace {

constexpr uint32_t kGapMs = 150;   // lets the device take in one code before the next

// "Power_Off", "power off" and "PowerOff" are the same name
std::string plain(const std::string& name) {
  std::string out;
  for (const char c : name) {
    if (isalnum(static_cast<unsigned char>(c))) out += static_cast<char>(tolower(static_cast<unsigned char>(c)));
  }
  return out;
}

bool isOff(const std::string& name) {
  const std::string n = plain(name);
  if (n.find("timer") != std::string::npos || n.find("sleep") != std::string::npos) return false;
  return n == "off" || n == "acoff" || n == "alloff" || n.find("poweroff") != std::string::npos ||
         n.find("turnoff") != std::string::npos;
}

bool isToggle(const std::string& name) {
  static const char* const kToggles[] = {"power", "pwr", "onoff", "poweronoff", "powertoggle", "togglepower",
                                         "powerbutton", "standby", "tvpower", "powertv"};
  const std::string n = plain(name);
  return std::any_of(std::begin(kToggles), std::end(kToggles), [&](const char* toggle) { return n == toggle; });
}

// The signal's short pulse (~560 us in NEC, ~600 in Sony...): a fifth of the way up, so a
// glitch or the long header can't pass for it
uint32_t shortPulse(std::vector<uint16_t> timings) {
  const size_t fifth = timings.size() / 5U;
  std::nth_element(timings.begin(), timings.begin() + fifth, timings.end());
  return std::max<uint32_t>(timings[fifth], 1U);
}

// A timing as a rough multiple of the short pulse. Two captures of one code can be 10 % off and
// still match, while a 0 bit (1x), a 1 bit (2x or 3x) and the headers (8x, 16x) stay apart
uint32_t level(uint16_t timing, uint32_t unit) {
  const uint32_t tenths = timing * 10U / unit;
  if (tenths < 15U) return 0;
  if (tenths < 25U) return 1;
  if (tenths < 60U) return 2;
  return tenths < 120U ? 3 : 4;
}

// FNV-1a of what goes out
uint32_t fingerprint(const IrFile::Signal& signal) {
  uint32_t hash = 2166136261U;
  auto mix = [&](uint32_t value) {
    for (int shift = 0; shift < 32; shift += 8) hash = (hash ^ ((value >> shift) & 0xFFU)) * 16777619U;
  };
  if (signal.raw) {
    mix(signal.frequency / 1000U);
    const uint32_t unit = shortPulse(signal.timings);
    for (const uint16_t timing : signal.timings) mix(level(timing, unit));
  } else {
    for (const char c : signal.protocol) mix(static_cast<uint32_t>(c));
    mix(signal.address);
    mix(signal.command);
  }
  return hash;
}

}  // namespace

std::vector<size_t> offSignals(const std::vector<std::string>& names) {
  std::vector<size_t> off;
  std::vector<size_t> toggles;
  for (size_t i = 0; i < names.size(); i++) {
    if (isOff(names[i])) {
      off.push_back(i);
    } else if (isToggle(names[i])) {
      toggles.push_back(i);
    }
  }
  return off.empty() ? toggles : off;
}

bool turnOff(const std::string& folder, const OnStep& onStep, Progress& progress) {
  progress = Progress();
  std::vector<uint32_t> seen;                    // fingerprints already sent, in order
  std::vector<std::string> folders = {folder};   // still to visit, the next one last

  while (!folders.empty()) {
    const std::string current = folders.back();
    folders.pop_back();
    const std::vector<IrFile::Entry> entries = IrFile::list(current);
    for (auto entry = entries.rbegin(); entry != entries.rend(); ++entry) {
      if (entry->isFolder) folders.push_back(current + "/" + entry->name);
    }

    for (const IrFile::Entry& entry : entries) {
      if (entry.isFolder) continue;
      const std::string path = IrFile::profilePath(current, entry.name);
      if (!onStep(path, progress)) return false;
      progress.profiles++;

      for (const size_t position : offSignals(IrFile::signalNames(path))) {
        if (!onStep(path, progress)) return false;
        IrFile::Signal signal;
        if (!IrFile::loadAt(path, position, signal)) continue;

        const uint32_t id = fingerprint(signal);
        const auto place = std::lower_bound(seen.begin(), seen.end(), id);
        if (place != seen.end() && *place == id) {
          progress.repeated++;
          continue;
        }
        if (!sendSignal(signal)) {
          progress.unsupported++;
          continue;
        }
        seen.insert(place, id);
        progress.sent++;
        delay(kGapMs);
      }
    }
  }
  return true;
}

};  // namespace Universal
