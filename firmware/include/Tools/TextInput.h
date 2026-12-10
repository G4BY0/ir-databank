// SPDX-License-Identifier: MIT
// Copyright (c) 2023-2026 Grupo 11: Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * \file
 * Text input with the on-screen keyboard (oled-virtual-keyboard library, which grew out of
 * this project's original keyboard).
 ***********************************************/
#ifndef TEXTINPUT_H
#define TEXTINPUT_H

#include <cstddef>
#include <string>

namespace TextInput {

/*! \brief Shows the keyboard and blocks until the user saves (`snd`) or cancels (BACK).
    \param maxCharacters longest text accepted
    \returns the text, or an empty string if it was cancelled */
std::string ask(size_t maxCharacters = 29);

};  // namespace TextInput

#endif  // TEXTINPUT_H
