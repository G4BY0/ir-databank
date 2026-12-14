// SPDX-License-Identifier: MIT
// Copyright (c) 2023 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * * * * * * * * * * * * * * * * * * * * * * * *
 * \file
 * Source code of members for Modes.h
 * 
 * * * * * * * * * * * * * * * * * * * * * * * *
***********************************************/
#include "Modes/Modes.h"

void MODE::hub(void){
  switch ( Interface::hub() ){
    case 0:     profiles();        break; //Manejo de Perfiles y Subperfiles Almacenados
    case 1:     edit();            break; // Modo para administrar los perfiles y subperfiles
    case 2:     Interface::universalOff(); break; // Apagar cualquier aparato de una carpeta
    case 3:     help();            break; // Modo Entorno de Ayuda al usuario
    case 4:     ShutDown_now();    break; // Modo Apagado
    case 5:     showDiagnostics(); break; // Modo Diagnosticos
  }
}

void MODE::profiles(void)           { Interface::profiles();          }
void MODE::edit(void)               { Interface::edit(); }

// Past 78 characters the QR library draws a code that can't be read, without any error
static_assert(sizeof(URL_USER_HELP) - 1 <= 78, "The HELP link doesn't fit in its QR");
void MODE::help(void)               { helpQR(URL_USER_HELP , QRVERSION ); }
#undef QRVERSION
#undef URL_USER_HELP