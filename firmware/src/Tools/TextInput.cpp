// SPDX-License-Identifier: MIT
// Copyright (c) 2023-2026 Grupo 11: Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * Source code of Tools/TextInput.h
 ***********************************************/
#include "Tools/TextInput.h"

#include <Arduino.h>
#include <Adafruit_SH110X.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <VirtualKeyboard.hpp>

#include "PIN.h"

extern Adafruit_SH1106G display;
extern SemaphoreHandle_t semaphoreDisplay;

namespace {

// The buttons go to GND with internal pull-ups: pressed = LOW
bool readUp()    { return digitalRead(PIN::Buttons::UP) == LOW; }
bool readDown()  { return digitalRead(PIN::Buttons::DOWN) == LOW; }
bool readLeft()  { return digitalRead(PIN::Buttons::LEFT) == LOW; }
bool readRight() { return digitalRead(PIN::Buttons::RIGHT) == LOW; }
bool readEnter() { return digitalRead(PIN::Buttons::ENTER) == LOW; }
bool readBack()  { return digitalRead(PIN::Buttons::BACK) == LOW; }

ovk::Key keyUp(ovk::Key::UP, readUp);
ovk::Key keyDown(ovk::Key::DOWN, readDown);
ovk::Key keyLeft(ovk::Key::LEFT, readLeft);
ovk::Key keyRight(ovk::Key::RIGHT, readRight);
ovk::Key keyEnter(ovk::Key::ENTER, readEnter);
ovk::Key keyBack(ovk::Key::BACK, readBack);
ovk::KeyBoard keys(keyUp, keyDown, keyLeft, keyRight, keyEnter, keyBack);

bool anyPressed() {
  return readUp() || readDown() || readLeft() || readRight() || readEnter() || readBack();
}

}  // namespace

std::string TextInput::ask(size_t maxCharacters) {
  // Don't type the key that opened the keyboard
  while (anyPressed()) delay(10);

  ovk::VirtualKeyboard<Adafruit_SH1106G> keyboard(display, keys, SH110X_WHITE, maxCharacters);
  xSemaphoreTake(semaphoreDisplay, portMAX_DELAY);
  const String text = keyboard.run();
  xSemaphoreGive(semaphoreDisplay);

  if (keyboard.isCancelled()) return std::string();
  return std::string(text.c_str());
}
