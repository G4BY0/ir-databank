// SPDX-License-Identifier: MIT
// Copyright (c) 2023-2026 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * \file
 * Universal off: sends the power-off code of every profile in a folder, one after another.
 * With Flipper-IRDB on the card, "TVs/" turns off almost any TV.
 ***********************************************/
#ifndef UNIVERSAL_H
#define UNIVERSAL_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace Universal {

/*! \brief Positions of the signals that turn a device off: its "off" codes if it has any
           ("Power_off", "Off"), otherwise its power toggles ("Power"). Never the "on" ones. */
std::vector<size_t> offSignals(const std::vector<std::string>& names);

struct Progress {
  uint32_t profiles = 0;      // profiles read so far
  uint32_t sent = 0;          // different codes sent
  uint32_t repeated = 0;      // skipped: that code was already sent
  uint32_t unsupported = 0;   // protocols this firmware can't send
};

/*! \brief Called before reading each profile and before sending each code (a Flipper universal
           file has over a hundred in one profile). Return false to stop. */
using OnStep = std::function<bool(const std::string& path, const Progress& progress)>;

/*! \brief Sends the off codes of every profile in `folder` and its sub-folders, each
           different code once.
    \returns true if it went through all of them, false if onStep stopped it */
bool turnOff(const std::string& folder, const OnStep& onStep, Progress& progress);

};  // namespace Universal

#endif  // UNIVERSAL_H
