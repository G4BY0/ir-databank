// SPDX-License-Identifier: MIT
// Copyright (c) 2023 Grupo 11: Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * * * * * * * * * * * * * * * * * * * * * * * *
 * 
 * Source of Diagnostics.
 * 
 * * * * * * * * * * * * * * * * * * * * * * * *
***********************************************/

#include "Modes/Diagnostics.h"

void MODE::showDiagnostics(void){

  //Si se presiona cualquier boton... FIN DEL MENU: "Diagnostics"
  while(!(buttonState(PIN::Buttons::BACK)  == HIGH  ||
          buttonState(PIN::Buttons::UP)    == HIGH  ||
          buttonState(PIN::Buttons::DOWN)  == HIGH  ||
          buttonState(PIN::Buttons::LEFT)  == HIGH  ||
          buttonState(PIN::Buttons::RIGHT) == HIGH  || 
          buttonState(PIN::Buttons::ENTER) == HIGH    )){

  xSemaphoreTake( semaphoreDisplay , portMAX_DELAY ); // Bloquear el semáforo

    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);
    display.clearDisplay();
    display.setCursor( 0 , 0 );
  
    // Servicios de Clock, Wifi, Bluetooth
    display.println(F("Services:"));
    display.printf( "Clock: %s\n"     ,__clock      ? "ON" : "OFF"  ); 
    display.printf( "Wi-Fi: %s\n"     ,__wifi       ? "ON" : "OFF"  ); 
    display.printf( "Bluetooth: %s\n" ,__bluetooth  ? "ON" : "OFF"  );  
  
    // Memoria disponible aun
    display.printf("Free storage: %lu MB\n" , static_cast<unsigned long>( ( SD.totalBytes() - SD.usedBytes() ) / ( 1024ULL * 1024ULL ) ) );

    //Velocidad de CPU
    display.printf("CPU speed: %lu MHz\n" ,ESP.getCpuFreqMHz() );

    display.print(F("Firmware " FW_VERSION));
  
    display.display();
  
    xSemaphoreGive( semaphoreDisplay ); // Desbloquear el semáforo
  
  } delay(DEBOUNCE_TIME);  // DELAY PARA EL REBOTE DEL PULSADOR DE FENOMENO MECANICO  

}