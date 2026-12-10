// SPDX-License-Identifier: MIT
// Copyright (c) 2023-2026 Grupo 11: Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * \file
 * Infrared: capture with the VS1838B receiver and send with the IR LED (IRremoteESP8266).
 ***********************************************/
#ifndef INFRARED_H
#define INFRARED_H

#include <Arduino.h>
#include <string>

#include "Storage/IrFile.h"

/*! \brief Starts the IR LED output. Call once at boot. */
void infraredBegin(void);

/*! \brief Starts listening for a signal. */
void Receive_start(void);

/*! \brief Checks whether a signal has been captured since Receive_start().
    \returns true when there's a complete capture */
bool Receive_check(void);

/*! \brief Stops listening. */
void Receive_stop(void);

/*! \brief Turns the last capture into a raw signal (timings in microseconds), which replays any
           remote, known protocol or not.
    \param info gets what IRremoteESP8266 recognized, e.g. "NEC 0x20DF10EF, 32 bits"
    \returns false if there's no usable capture */
bool capturedSignal(IrFile::Signal& out, std::string& info);

/*! \brief Sends a signal read from a .ir file.
    \returns false if it uses a protocol this firmware can't send */
bool sendSignal(const IrFile::Signal& signal);

#endif  // INFRARED_H
