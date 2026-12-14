// SPDX-License-Identifier: MIT
// Copyright (c) 2023-2026 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * \file
 * Profiles stored as Flipper Zero ".ir" files on the microSD card.
 *
 *  /infrared/                 profiles live here (same folder name the Flipper uses)
 *  /infrared/LG TV.ir         a profile = a device
 *  /infrared/TVs/LG/LG.ir     sub-folders work too (e.g. a copy of Flipper-IRDB)
 *
 * Inside a file, each signal ("sub-profile") is a block:
 *
 *  name: Power
 *  type: parsed          (protocol + address + command)
 *  ...
 *  name: Cool_24
 *  type: raw             (frequency + duty_cycle + data in microseconds)
 ***********************************************/
#ifndef IRFILE_H
#define IRFILE_H

#include <Arduino.h>
#include <cstdint>
#include <string>
#include <vector>

namespace IrFile {

/// Folder that holds the profiles.
constexpr const char* kRoot = "/infrared";
/// Extension of a profile file.
constexpr const char* kExtension = ".ir";

/// One IR signal (a "sub-profile") as stored in a .ir file.
struct Signal {
  std::string name;
  bool raw = false;
  // type: parsed
  std::string protocol;   // NEC, NECext, Samsung32, RC5, RC6, SIRC, Kaseikyo...
  uint32_t address = 0;
  uint32_t command = 0;
  // type: raw
  uint32_t frequency = 38000;
  float dutyCycle = 0.33f;
  std::vector<uint16_t> timings;   // microseconds: mark, space, mark...
};

/// One entry of a folder listing.
struct Entry {
  std::string name;   // folder name, or file name without ".ir"
  bool isFolder;
};

/*! \brief Mounts the microSD card and creates kRoot if it's missing.
    \returns false if there's no card */
bool begin(void);

/*! \brief Folders first, then .ir files, both in alphabetical order. Hidden entries are skipped. */
std::vector<Entry> list(const std::string& folder);

/*! \brief "/infrared/TVs" + "LG" -> "/infrared/TVs/LG.ir" */
std::string profilePath(const std::string& folder, const std::string& name);

/*! \brief Creates an empty profile (just the header). Fails if it already exists. */
bool createProfile(const std::string& path);

/*! \brief Deletes a profile and every signal in it. */
bool deleteProfile(const std::string& path);

/*! \brief Names of the signals in a profile, in file order. */
std::vector<std::string> signalNames(const std::string& path);

/*! \brief Loads the first signal called `name`. */
bool load(const std::string& path, const std::string& name, Signal& out);

/*! \brief Loads the signal at `index`, in the order of signalNames(). Names can repeat: the
           Flipper's universal remotes have one "Power" per brand in the same file. */
bool loadAt(const std::string& path, size_t index, Signal& out);

/*! \brief Adds a signal at the end of a profile.
    \param comment optional "# ..." line written right before the signal */
bool append(const std::string& path, const Signal& signal, const std::string& comment = std::string());

/*! \brief Removes the first signal called `name` (the file is rewritten). */
bool remove(const std::string& path, const std::string& name);

/*! \brief Removes the signal at `index`, in the order of signalNames(). */
bool removeAt(const std::string& path, size_t index);

};  // namespace IrFile

#endif  // IRFILE_H
