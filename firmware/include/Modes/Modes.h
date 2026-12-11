// SPDX-License-Identifier: MIT
// Copyright (c) 2023 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * * * * * * * * * * * * * * * * * * * * * * * *
 * \file
 * Manejo de modos para el usuario
 *  - Interfaz De Usuario 
 * * * * * * * * * * * * * * * * * * * * * * * *
***********************************************/
#ifndef MODES_H
#define MODES_H

#include "System.h"
#include "Interface.h"
#include "Diagnostics.h"
#include "Help.h"
#include <esp_sleep.h>
#include "System.h"

/*! \brief Modos del Control Remoto*/
namespace MODE{

    /*! \brief Seleccion de Modos (Hub, Principal) */
    void hub(void);

    /*! \brief Seleccion de Perfiles */
    void profiles(void);

    void edit(void);

    #define QRVERSION 4 // Version del QR
    // The guide of this same version: main can have a different one
    #define URL_USER_HELP "https://github.com/G4BY0/ir-databank/blob/v" FW_VERSION "/docs/user-guide.md"
    /*! \brief Muestra apartado de funcionamiento del dispositivo*/
    void help(void);

};

#endif // Modes_h