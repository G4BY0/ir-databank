// SPDX-License-Identifier: MIT
// Copyright (c) 2023 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * * * * * * * * * * * * * * * * * * * * * * * *
 * \file
 * Definicion de metodos de: Cursor
 * 
 * * * * * * * * * * * * * * * * * * * * * * * *
***********************************************/
#include "Tools/Cursor.h"
#include "Tools/ListNav.h"

Cursor::Cursor(const std::vector<std::string>& menuOptions, Adafruit_SH1106G& display ,const uint8_t inicialOption ,
const uint8_t MAX_LINE_OPTIONS_OUTPUT,const uint16_t _x ,const uint16_t _y) 
: options(menuOptions), __display(display) ,currentIndex(inicialOption) ,MAX_LINE_OPTIONS_OUTPUT(MAX_LINE_OPTIONS_OUTPUT) ,_x(_x) ,_y(_y){

  totalPages = options.empty() ? 1U : (options.size() - 1U) / MAX_LINE_OPTIONS_OUTPUT + 1U; // calcular el número total de páginas
  
}

Cursor::Cursor(const std::vector<String>& menuOptions, Adafruit_SH1106G& display ,const uint8_t MAX_LINE_OPTIONS_OUTPUT ,const uint16_t _x ,const uint16_t _y)
: __display(display) ,MAX_LINE_OPTIONS_OUTPUT(MAX_LINE_OPTIONS_OUTPUT) ,_x(_x) ,_y(_y) {

  for(auto it = menuOptions.begin() ; it < menuOptions.end() ; it++)
  options.push_back(std::string(it->c_str()));

  totalPages = options.empty() ? 1U : (options.size() - 1U) / MAX_LINE_OPTIONS_OUTPUT + 1U;
  
}

size_t Cursor::getNumberOfOptions() const {
  return options.size();
}

void Cursor::showCurrentPage() {
  xSemaphoreTake( semaphoreDisplay , portMAX_DELAY ); // Bloquear el semáforo

  // Clear the list area (below the status bar) instead of redrawing the old text in black:
  // that left garbage behind when the old and new text didn't match exactly
  __display.fillRect(0, _y, SCREEN_WIDTH, SCREEN_HEIGHT - _y, SH110X_BLACK);
  __display.setTextColor(SH110X_WHITE);

  uint16_t it_algebra = 0U;
  for(auto it_str = options.begin() + currentPage * MAX_LINE_OPTIONS_OUTPUT ; it_str < options.end() &&  it_algebra < MAX_LINE_OPTIONS_OUTPUT; it_str++,it_algebra++ ){
    __display.setCursor(_x, _y + it_algebra * 10 );
    if(currentIndex == std::distance(options.begin() , it_str))
      __display.print(CURSOR_SYMBOL);
    if(CutString && it_str->size() > 13U){
      std::string string_result = it_str->substr(0U,12U);
      string_result.append("...");
      __display.print(string_result.c_str());
    } else __display.print(it_str->c_str());
  }

  char page[12];
  snprintf(page, sizeof(page), "%u/%u", currentPage + 1U, totalPages);
  __display.setCursor( SCREEN_WIDTH - strlen(page) * 6U , 56 );
  __display.print(page);

  __display.display();
  xSemaphoreGive( semaphoreDisplay ); // Desbloquear el semáforo

}

void Cursor::clearPage(void){
  xSemaphoreTake( semaphoreDisplay , portMAX_DELAY ); // Bloquear el semáforo
  __display.fillRect(0, _y, SCREEN_WIDTH, SCREEN_HEIGHT - _y, SH110X_BLACK);
  __display.display();
  xSemaphoreGive( semaphoreDisplay ); // Desbloquear el semáforo
}

namespace {

bool selectKeyPressed(void){
  return buttonState(PIN::Buttons::ENTER) || buttonState(PIN::Buttons::RIGHT) ||
         buttonState(PIN::Buttons::BACK)  || buttonState(PIN::Buttons::LEFT);
}

// The next screen must not see this press again. Gives up after 2 s so a stuck button can't freeze the menu
void waitForRelease(void){
  const uint32_t start = millis();
  while(selectKeyPressed() && millis() - start < 2000U) delay(10);
  delay(ListNav::kDebounceMs);
}

}  // namespace

const char* Cursor::getSelectedOption() {
  const int32_t selected = getSelectedOption_number();
  return selected < 0 ? nullptr : options[selected].c_str();
}

int32_t Cursor::getSelectedOption_number(void){
  if(options.empty()) return -1;

  currentPage = currentIndex / MAX_LINE_OPTIONS_OUTPUT; // the starting option may be on another page
  __display.clearDisplay();
  showCurrentPage(); //Mostrar lineas de opciones

  // With a single page there's nowhere to jump, so holding UP/DOWN repeats one by one
  const size_t jump = totalPages > 1U ? MAX_LINE_OPTIONS_OUTPUT : 1U;
  ListNav::Repeater repeater;
  bool armed = false; // ignore a select key that was already down when the list opened

  while(true){
    if(!armed) armed = !selectKeyPressed();

    // Boton ENTER y boton DERECHA
    if(armed && (buttonState(PIN::Buttons::ENTER) || buttonState(PIN::Buttons::RIGHT))){
      waitForRelease();
      clearPage();
      return static_cast<int32_t>(currentIndex);
    }

    // Boton BACK y boton IZQUIERDA
    if(armed && (buttonState(PIN::Buttons::BACK) || buttonState(PIN::Buttons::LEFT))){
      waitForRelease();
      clearPage();
      return -1;
    }

    // Botones UP y DOWN: un paso por pulsacion, una pagina si se mantiene
    const int direction = buttonState(PIN::Buttons::UP) ? -1 : (buttonState(PIN::Buttons::DOWN) ? 1 : 0);
    const size_t step = repeater.update(direction, millis(), jump);
    if(step > 0U){
      currentIndex = ListNav::move(currentIndex, options.size(), direction, step);
      currentPage = currentIndex / MAX_LINE_OPTIONS_OUTPUT;
      showCurrentPage();
    }

    delay(10);
  }
}
