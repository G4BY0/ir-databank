// SPDX-License-Identifier: MIT
// Copyright (c) 2023 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * * * * * * * * * * * * * * * * * * * * * * * *
 * \file
 * Source code of members for Interface.h
 * 
 * * * * * * * * * * * * * * * * * * * * * * * *
***********************************************/
#include "Interface.h"
#include "Tools/ListNav.h"
#include "Universal.h"

//Objeto para el manejo de la pantalla a utilizar (tecnologia OLED con driver SH1106G)
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET); 
SemaphoreHandle_t semaphoreDisplay; //Semaforo para el libre uso del display

void buttonsBegin(void){

  //Configuracion PULLUP
  pinMode(PIN::Buttons::UP,     INPUT_PULLUP);  //Boton UP
  //Configuracion PULLUP
  pinMode(PIN::Buttons::DOWN,   INPUT_PULLUP);  //Boton DOWN
  //Configuracion PULLUP
  pinMode(PIN::Buttons::LEFT ,  INPUT_PULLUP);  //Boton LEFT
  //Configuracion PULLUP
  pinMode(PIN::Buttons::RIGHT , INPUT_PULLUP);  //Boton RIGHT
  //Configuracion PULLUP
  pinMode(PIN::Buttons::BACK ,  INPUT_PULLUP);  //Boton BACK
  //Configuracion PULLUP
  pinMode(PIN::Buttons::ENTER,  INPUT_PULLUP);  //Boton ENTER

}

void displayBegin(void){

  // Inicializacion del Semaforo
  semaphoreDisplay = xSemaphoreCreateBinary();
  xSemaphoreGive(semaphoreDisplay);

  display.begin(I2C_ADDRESS, true); //Inicializacion del display con la comunicacion I2C

  display.display(); //Expulso de la RAM hacia el display las instrucciones guardadas en el buffer (Adafruit_Industries->{LOGO})

  //Limpio la pantalla porque al inicio mete una imagen el buffer de entrada
  display.clearDisplay();
  display.display();

  //Establezco los parametros a utilizar para la muestra a la salida del display
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.display();

}

uint8_t Interface::hub(void){
  UI.show = true; //UI activado

  xSemaphoreTake( semaphoreDisplay , portMAX_DELAY ); // Bloquear el semáforo
  display.clearDisplay();
  display.setContrast(255); // Establecer el valor de contraste máximo
  display.display();
  xSemaphoreGive(semaphoreDisplay); // Desbloquear el semáforo

  //Opciones del menu Principal/Hub
  PROGMEM std::vector<std::string> strings  = { 
    "PROFILES", 
    "EDIT",
    "UNIVERSAL OFF",
    "HELP", 
    "SHUTDOWN",
    "DIAGNOSTICS" 
  };

  //Cursor Para Hacer el manejo del Hub
  Cursor cursor( strings , display );
  int selected;

  do{ selected = cursor.getSelectedOption_number(); } 
  while(selected == -1);
  return selected;
}

namespace {

bool anyButton(void){
  return buttonState(PIN::Buttons::BACK)  || buttonState(PIN::Buttons::UP)    ||
         buttonState(PIN::Buttons::DOWN)  || buttonState(PIN::Buttons::LEFT)  ||
         buttonState(PIN::Buttons::RIGHT) || buttonState(PIN::Buttons::ENTER);
}

// The next screen must not see the press that closed this one
void releaseAll(void){
  while(anyButton()) delay(10);
  delay(ListNav::kDebounceMs);
}

int16_t centered(const char* text){
  const int16_t free_px = static_cast<int16_t>(SCREEN_WIDTH) - static_cast<int16_t>(strlen(text) * 6U);
  return free_px > 0 ? free_px / 2 : 0;
}

// Two centered lines; waits for any button
void notice(const char* line1, const char* line2 = ""){
  xSemaphoreTake( semaphoreDisplay , portMAX_DELAY );
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(centered(line1), 16);
  display.print(line1);
  display.setCursor(centered(line2), 28);
  display.print(line2);
  display.setCursor(16, 50);
  display.print(F("Press any button"));
  display.display();
  xSemaphoreGive( semaphoreDisplay );

  while( anyButton()) delay(10);   // let go of the key that brought us here
  while(!anyButton()) delay(10);
  releaseAll();
}

// One centered line that stays while something runs
void status(const char* line){
  xSemaphoreTake( semaphoreDisplay , portMAX_DELAY );
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(centered(line), 28);
  display.print(line);
  display.display();
  xSemaphoreGive( semaphoreDisplay );
}

// Defaults to "Cancel", so a quick double ENTER can't delete anything
bool confirmDelete(void){
  std::vector<std::string> options = { "Cancel" , "Delete" };
  Cursor cursor( options , display );
  return cursor.getSelectedOption_number() == 1;
}

std::string trim(const std::string& text){
  const size_t first = text.find_first_not_of(' ');
  if(first == std::string::npos) return std::string();
  return text.substr(first, text.find_last_not_of(' ') - first + 1);
}

// FAT file names can't have these characters
std::string fileSafe(std::string name){
  for(char& c : name) if(strchr("\\/:*?\"<>|", c) != nullptr) c = '_';
  return trim(name);
}

std::string parentOf(const std::string& folder){
  const size_t slash = folder.find_last_of('/');
  if(slash == std::string::npos || slash == 0 || folder == IrFile::kRoot) return IrFile::kRoot;
  return folder.substr(0, slash);
}

// Walks the folders under /infrared and lets the user pick a profile (.ir file).
// `folder` is where it starts, and it's updated so the caller can come back to the same place.
// Returns the profile's path, or "" if the user backed out of the top folder.
std::string pickProfile(std::string& folder){
  while(true){
    const auto entries = IrFile::list(folder);
    if(entries.empty()){
      if(folder == IrFile::kRoot){
        Interface::EmergencyCalls::nonProfiles();
        return std::string();
      }
      notice("Empty folder");
      folder = parentOf(folder);
      continue;
    }

    std::vector<std::string> labels;
    labels.reserve(entries.size());
    for(const auto& entry : entries) labels.push_back(entry.isFolder ? entry.name + "/" : entry.name);

    Cursor cursor( labels , display );
    const int32_t selected = cursor.getSelectedOption_number();
    if(selected < 0){                       // BACK: one folder up, or out
      if(folder == IrFile::kRoot) return std::string();
      folder = parentOf(folder);
      continue;
    }
    const auto& entry = entries[selected];
    if(entry.isFolder) folder += "/" + entry.name;
    else return IrFile::profilePath(folder, entry.name);
  }
}

// Lets the user choose a folder under /infrared: "[ALL HERE]" takes the one on screen, a
// sub-folder opens it and BACK goes up. Returns false if the user backed out.
bool pickFolder(std::string& folder){
  while(true){
    std::vector<std::string> labels = { "[ALL HERE]" };
    std::vector<std::string> folders;
    const auto entries = IrFile::list(folder);
    for(const auto& entry : entries){
      if(!entry.isFolder) continue;
      labels.push_back(entry.name + "/");
      folders.push_back(entry.name);
    }
    if(entries.empty()){
      if(folder == IrFile::kRoot){
        Interface::EmergencyCalls::nonProfiles();
        return false;
      }
      notice("Empty folder");
      folder = parentOf(folder);
      continue;
    }

    Cursor cursor( labels , display );
    const int32_t selected = cursor.getSelectedOption_number();
    if(selected == 0) return true;
    if(selected > 0){
      folder += "/" + folders[selected - 1];
      continue;
    }
    if(folder == IrFile::kRoot) return false;   // BACK
    folder = parentOf(folder);
  }
}

// Three lines below the status bar, which keeps showing the battery
void drawBelowBar(const char* line1, const char* line2, const char* line3){
  xSemaphoreTake( semaphoreDisplay , portMAX_DELAY );
  display.fillRect(0, 10, SCREEN_WIDTH, SCREEN_HEIGHT - 10, SH110X_BLACK);
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(centered(line1), 14);
  display.print(line1);
  display.setCursor(centered(line2), 30);
  display.print(line2);
  display.setCursor(centered(line3), 50);
  display.print(line3);
  display.display();
  xSemaphoreGive( semaphoreDisplay );
}

// Returns false if the user backs out
bool askToStart(void){
  drawBelowBar("Aim at the device", "ENTER: start", "BACK: cancel");
  releaseAll();
  while(true){
    const bool start  = buttonState(PIN::Buttons::ENTER) || buttonState(PIN::Buttons::RIGHT);
    const bool cancel = buttonState(PIN::Buttons::BACK)  || buttonState(PIN::Buttons::LEFT);
    if(start || cancel){
      releaseAll();
      return start;
    }
    delay(10);
  }
}

// "/infrared/TVs/LG/LG_OLED.ir" -> "LG_OLED", cut to one line
std::string shortName(const std::string& path){
  std::string name = path.substr(path.find_last_of('/') + 1);
  const size_t dot = name.rfind(IrFile::kExtension);
  if(dot != std::string::npos) name.resize(dot);
  if(name.size() > 21U) name = name.substr(0, 19U) + "..";
  return name;
}

}  // namespace

void Interface::profiles(void){
  std::string folder = IrFile::kRoot;
  while(true){
    const std::string path = pickProfile(folder);
    if(path.empty()) return;
    Interface::subProfiles(path);   // BACK from the buttons returns to the same folder
  }
}

void Interface::edit(void){

  PROGMEM std::vector<String> edit_options = {
    "ADD PROFILE",
    "DELETE PROFILE",
    "ADD SUBPROFILE",
    "DELETE SUBPROFILE"
  };

  Cursor cursor( edit_options , display );
  cursor.CutString = false;

  switch ( cursor.getSelectedOption_number() ) {
  case 0: Interface::addProfile();        break; // Crear perfil
  case 1: Interface::deleteProfile();     break; // Eliminar perfil
  case 2: Interface::addSubProfile();     break; // Agregar subperfil
  case 3: Interface::deleteSubProfile();  break; // Eliminar subperfil
  default: return;                               // BACK
  }

}

void Interface::addProfile(void){

  UI.show = false; //UI desactivado

  const std::string name = fileSafe( TextInput::ask() );
  if( name.empty() ) return; // cancelled

  // New profiles go in the top folder; it fails if one with that name already exists
  if( !IrFile::createProfile( IrFile::profilePath(IrFile::kRoot, name) ) )
    Interface::EmergencyCalls::noProfileCreated();

}

void Interface::deleteProfile(void){

  std::string folder = IrFile::kRoot;
  const std::string path = pickProfile(folder);
  if( path.empty() ) return;
  if( !confirmDelete() ) return;

  if( !IrFile::deleteProfile(path) )
    Interface::EmergencyCalls::noProfileDeleted();

}

void Interface::subProfiles(const std::string& path){

  const auto names = IrFile::signalNames(path);
  if( names.empty() ){
    Interface::EmergencyCalls::nonSubProfiles();
    return;
  }

  // The list stays open: ENTER sends again (volume +, +, +...), BACK leaves
  Cursor cursor( names , display );
  for(int32_t selected = cursor.getSelectedOption_number() ; selected >= 0 ; selected = cursor.getSelectedOption_number()){

    IrFile::Signal signal;
    if( !IrFile::loadAt(path, selected, signal) ){
      notice("Can't read", "that signal");
      continue;
    }
    if( !sendSignal(signal) )
      notice("Not supported:", signal.protocol.c_str());

  }

}

void Interface::addSubProfile(std::string path){

  if( path.empty() ){
    std::string folder = IrFile::kRoot;
    path = pickProfile(folder);
    if( path.empty() ) return;
  }

  if( !waitingForIR() ) return; // cancelled

  IrFile::Signal signal;
  std::string info;
  if( !capturedSignal(signal, info) ){
    Interface::EmergencyCalls::noSubProfileCreated();
    return;
  }

  UI.show = false; //UI desactivado
  signal.name = trim( TextInput::ask() );
  if( signal.name.empty() ) return; // cancelled

  status("Storing...");
  if( !IrFile::append(path, signal, "learned: " + info) )
    Interface::EmergencyCalls::noSubProfileCreated();

}

void Interface::deleteSubProfile(std::string path){

  if( path.empty() ){
    std::string folder = IrFile::kRoot;
    path = pickProfile(folder);
    if( path.empty() ) return;
  }

  const auto names = IrFile::signalNames(path);
  if( names.empty() ){
    Interface::EmergencyCalls::nonSubProfiles();
    return;
  }

  Cursor cursor( names , display );
  const int32_t selected = cursor.getSelectedOption_number();
  if( selected < 0 ) return;

  if( !confirmDelete() ) return;
  if( !IrFile::removeAt(path, selected) )
    Interface::EmergencyCalls::noSubProfileDeleted();

}

void Interface::universalOff(void){

  std::string folder = IrFile::kRoot;
  if( !pickFolder(folder) || !askToStart() ) return;

  Universal::Progress progress;
  const bool finished = Universal::turnOff(folder, [](const std::string& path, const Universal::Progress& soFar){
    if( anyButton() ) return false;
    char sent[24];
    snprintf(sent, sizeof(sent), "%lu codes sent", static_cast<unsigned long>(soFar.sent));
    drawBelowBar(sent, shortName(path).c_str(), "Any button: stop");
    return true;
  }, progress);
  releaseAll();

  char summary[24];
  snprintf(summary, sizeof(summary), "%lu codes sent", static_cast<unsigned long>(progress.sent));
  notice(finished ? "Done" : "Stopped", summary);

}

bool Interface::waitingForIR(void){

  UI.show = false;

  // Bloquear el semáforo
  xSemaphoreTake( semaphoreDisplay , portMAX_DELAY );

  //Le hago saber al usuario por pantalla de que se esta esperando respuesta de la informacion
  //Establezco los parametros a utilizar para la muestra a la salida del display
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(0,5);
  display.print(F("Prepared to Receive\nIR SIGNAL.\nWaiting For\nResponse... \nPress Any Botton\nTo Cancel."));
  display.display();

  // Desbloquear el semáforo
  xSemaphoreGive( semaphoreDisplay );

  //Inicializo la entrada para recibir la informacion
  Serial.println(F("Start Receiving for infrared signals."));
  Receive_start();
  //Mientras el codigo recibido sea invalido...
  while( !Receive_check() ){

    //Logica de si se llegara a presionar algun boton
    if( buttonState(PIN::Buttons::BACK)   ||
        buttonState(PIN::Buttons::UP)     ||
        buttonState(PIN::Buttons::DOWN)   ||
        buttonState(PIN::Buttons::LEFT)   ||
        buttonState(PIN::Buttons::RIGHT)  ||
        buttonState(PIN::Buttons::ENTER)    ) {
      Receive_stop();
      Serial.println(F("Canceled Receiving infrared signal."));
      delay(DEBOUNCE_TIME); //Rebote del fenomeno del pulsador
      return false; //Failure, se cancelo
    }
  }
  Receive_stop();
  Serial.println(F("End Receiving for infrared signals."));
  delay(DEBOUNCE_TIME); //Rebote del fenomeno del pulsador
  return true; //Recibido Correctamente

}

void Interface::battery(void){

  // Four tiles for a battery icon of 16x16.
  // The bitmap for the tiles is vertical!
  //    The first byte are the pixels on the left.
  //    The lowest bit is the pixel on top.
  PROGMEM const uint8_t batteryTile[] = 
  { 
    // The upper-left 8x8 pixels:
    0x00, 0x00, 0xF8, 0x0C, 0x04, 0x02, 0x02, 0x02, 
    // The upper-right 8x8 pixels:
    0x02, 0x02, 0x02, 0x04, 0x0C, 0xF8, 0x00, 0x00, 
    // The lower-left 8x8 pixels:
    0x00, 0x00, 0x7F, 0x40, 0x40, 0x40, 0x40, 0x40, 
    // The lower-right 8x8 pixels:
    0x40, 0x40, 0x40, 0x40, 0x40, 0x7F, 0x00, 0x00, 
  };

  const uint8_t battery_percent = batteryPercent();

  uint8_t tiles[sizeof(batteryTile)];

  memcpy(tiles, batteryTile, 32);
  PROGMEM constexpr uint8_t  batX = 12;     // the 'x' (column) of the upper-left of the battery
  PROGMEM constexpr uint8_t batY = 3;     // the 'y' (row) of the upper-left of the battery

  // There are 12 lines to draw inside the battery.
  // Zero lines is also an option, so there are 13 possible levels.
  // There are 6 lines in the lower part and 6 lines in the upper part
  uint8_t lines = battery_percent / 8U; // might need some tuning near 0% and 100%
  lines = constrain( lines, 0, 12);     // for safety
  uint8_t lowerlines = min( (const uint8_t) uint8_t(6U), lines);      // 0...6 lines in the lower part
  uint8_t upperlines = 0U;
  if( lines > 6U)
  upperlines = lines - 6U;

  // The lines are over 4 bytes, and the tiles are vertical.
  // I can not think of any good code, so I just put down what it should do.

  // lower-left
  for( uint8_t i=3U; i<8U; i++)
  {
    for( uint8_t j=0U; j<lowerlines; j++)
      bitSet( tiles[i+16U], 7-(j+2U));
  }

  // lower-right
  for( uint8_t i=0U; i<5U; i++)
  {
    for( uint8_t j=0; j<lowerlines; j++)
      bitSet( tiles[i+24U], 7U-(j+2U));
  }

  // upper-left
  for( uint8_t i=3U; i<8U; i++)
  {
    for( uint8_t j=0; j<upperlines; j++)
      bitSet( tiles[i], 7U-j);
  }

  // upper-right
  for( uint8_t i=0U; i<5U; i++)
  {
    for( uint8_t j=0; j<upperlines; j++)
      bitSet( tiles[i+8U], 7U-j);
  }

  //display.drawTile( batX, batY,   2, tiles);                      // 50%-100%
  display.drawBitmap(batX, batY, tiles, 0, 8, SH110X_WHITE);        // 50%-100%
  //display.drawTile( batX, batY+1, 2, (uint8_t *) tiles + 16U);    // 50%-0%
  display.drawBitmap(batX, batY+1, tiles+16U, 0, 8, SH110X_WHITE);  // 50%-0%
  // Bloquear el semáforo
  xSemaphoreTake( semaphoreDisplay , portMAX_DELAY );

  // Desbloquear el semáforo
  xSemaphoreGive( semaphoreDisplay );

}

void Interface::clock( const struct tm& time , char* buff){

  PROGMEM const char* days[]= {
    "mon",
    "tue",
    "wed",
    "thu",
    "fri",
    "sat",
    "sun"
  };
  sprintf(buff, "%s %02i:%02i:%02i" ,days[time.tm_wday] ,time.tm_hour ,time.tm_min ,time.tm_sec); 
}

void Interface::EmergencyCalls::nonProfiles(void){

  // Bloquear el semáforo
  xSemaphoreTake( semaphoreDisplay, portMAX_DELAY );

  //Establezco los parametros a utilizar para la muestra a la salida del display
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.display();

  //Le muestro al usuario el problema que surgio
  Serial.println(F("No hay perfiles disponibles en la SD O hubo una obstruccion al intentar hacerlo..."));
  display.setCursor(10,15);
  display.println(F("No profiles stored"));

  //Le digo al usuario como terminar la ventana emergente
  display.setCursor( 15 , 40 );
  display.println(F("Press any button"));
  display.setCursor( 25 , 50 );
  display.println(F("to turn back"));

  display.display();
  
  // Desbloquear el semáforo
  xSemaphoreGive(semaphoreDisplay);

  //Logica de si se llegara a pulsar cualquier boton
  while(!(  buttonState(PIN::Buttons::BACK ) == HIGH  ||
            buttonState(PIN::Buttons::UP   ) == HIGH  ||
            buttonState(PIN::Buttons::DOWN ) == HIGH  ||
            buttonState(PIN::Buttons::LEFT ) == HIGH  ||
            buttonState(PIN::Buttons::RIGHT) == HIGH  || 
            buttonState(PIN::Buttons::ENTER) == HIGH     ));
  delay(DEBOUNCE_TIME);  // delay para evitar pulsaciones de mas de las que el usuario no hizo voluntariamente

}

void Interface::EmergencyCalls::nonSubProfiles(void){

  // Bloquear el semáforo
  xSemaphoreTake( semaphoreDisplay, portMAX_DELAY );

  //Establezco los parametros a utilizar para la muestra a la salida del display
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.display();

  //Le muestro al usuario el problema que surgio
  Serial.println(F("No hay sub-perfiles disponibles en la SD O hubo una obstruccion al intentar hacerlo..."));
  display.setCursor(20,10);
  display.println(F("No sub-profiles"));
  display.setCursor(40,20);
  display.println(F("Stored"));
  //Le digo al usuario como terminar la ventana emergente
  display.setCursor(15,40);
  display.println(F("Press any button"));
  display.setCursor(25,50);
  display.println(F("to turn back"));

  display.display();
  
  // Desbloquear el semáforo
  xSemaphoreGive(semaphoreDisplay);

  //Logica de si se llegara a pulsar cualquier boton
  while(!(  buttonState(PIN::Buttons::BACK ) == HIGH  ||
            buttonState(PIN::Buttons::UP   ) == HIGH  ||
            buttonState(PIN::Buttons::DOWN ) == HIGH  ||
            buttonState(PIN::Buttons::LEFT ) == HIGH  ||
            buttonState(PIN::Buttons::RIGHT) == HIGH  || 
            buttonState(PIN::Buttons::ENTER) == HIGH     ));
  delay(DEBOUNCE_TIME);  // DELAY PARA EL REBOTE DEL PULSADOR DE FENOMENO MECANICO

}

void Interface::EmergencyCalls::noProfileCreated(void){

  // Bloquear el semáforo
  xSemaphoreTake( semaphoreDisplay, portMAX_DELAY );

  //Establezco los parametros a utilizar para la muestra a la salida del display
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);

  display.setCursor(30,10);
  display.println(F("Couldn't Succeded "));
  display.setCursor(20,20);
  display.println(F("Creating The Profile"));

  //Le digo al usuario como terminar la ventana emergente
  display.setCursor(15,40);
  display.println(F("Press any button"));
  display.setCursor(25,50);
  display.println(F("to turn back"));

  display.display();
  
  // Desbloquear el semáforo
  xSemaphoreGive(semaphoreDisplay);

  //Logica de si se llegara a pulsar cualquier boton
  while(!(  buttonState(PIN::Buttons::BACK ) == HIGH  ||
            buttonState(PIN::Buttons::UP   ) == HIGH  ||
            buttonState(PIN::Buttons::DOWN ) == HIGH  ||
            buttonState(PIN::Buttons::LEFT ) == HIGH  ||
            buttonState(PIN::Buttons::RIGHT) == HIGH  || 
            buttonState(PIN::Buttons::ENTER) == HIGH     ));
  delay(DEBOUNCE_TIME);  // delay para evitar pulsaciones de mas de las que el usuario no hizo voluntariamente

}

void Interface::EmergencyCalls::noSubProfileCreated(void){

  // Bloquear el semáforo
  xSemaphoreTake( semaphoreDisplay, portMAX_DELAY );

  //Establezco los parametros a utilizar para la muestra a la salida del display
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);

  display.setCursor(30,10);
  display.println(F("Couldn't Succeded "));
  display.setCursor(10,20);
  display.println(F("Creating The Sub-Profile"));

  //Le digo al usuario como terminar la ventana emergente
  display.setCursor(15,40);
  display.println(F("Press any button"));
  display.setCursor(25,50);
  display.println(F("to turn back"));

  display.display();
  
  // Desbloquear el semáforo
  xSemaphoreGive(semaphoreDisplay);

  //Logica de si se llegara a pulsar cualquier boton
  while(!(  buttonState(PIN::Buttons::BACK ) == HIGH  ||
            buttonState(PIN::Buttons::UP   ) == HIGH  ||
            buttonState(PIN::Buttons::DOWN ) == HIGH  ||
            buttonState(PIN::Buttons::LEFT ) == HIGH  ||
            buttonState(PIN::Buttons::RIGHT) == HIGH  || 
            buttonState(PIN::Buttons::ENTER) == HIGH     ));
  delay(DEBOUNCE_TIME);  // delay para evitar pulsaciones de mas de las que el usuario no hizo voluntariamente

}

void Interface::EmergencyCalls::noProfileDeleted(void){

  // Bloquear el semáforo
  xSemaphoreTake( semaphoreDisplay, portMAX_DELAY );

  //Establezco los parametros a utilizar para la muestra a la salida del display
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);

  display.setCursor(30,10);
  display.println(F("Couldn't Succeded "));
  display.setCursor(20,20);
  display.println(F("Deleting The Profile"));

  //Le digo al usuario como terminar la ventana emergente
  display.setCursor(15,40);
  display.println(F("Press any button"));
  display.setCursor(25,50);
  display.println(F("to turn back"));

  display.display();

  // Desbloquear el semáforo
  xSemaphoreGive(semaphoreDisplay);

  //Logica de si se llegara a pulsar cualquier boton
  while(!(  buttonState(PIN::Buttons::BACK ) == HIGH  ||
            buttonState(PIN::Buttons::UP   ) == HIGH  ||
            buttonState(PIN::Buttons::DOWN ) == HIGH  ||
            buttonState(PIN::Buttons::LEFT ) == HIGH  ||
            buttonState(PIN::Buttons::RIGHT) == HIGH  || 
            buttonState(PIN::Buttons::ENTER) == HIGH     ));
  delay(DEBOUNCE_TIME);  // delay para evitar pulsaciones de mas de las que el usuario no hizo voluntariamente

}

void Interface::EmergencyCalls::noSubProfileDeleted(void){

  // Bloquear el semáforo
  xSemaphoreTake( semaphoreDisplay, portMAX_DELAY );

  //Establezco los parametros a utilizar para la muestra a la salida del display
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);

  display.setCursor(30,10);
  display.println(F("Couldn't Succeded "));
  display.setCursor(10,20);
  display.println(F("Deleting The Sub-Profile"));

  //Le digo al usuario como terminar la ventana emergente
  display.setCursor(15,40);
  display.println(F("Press any button"));
  display.setCursor(25,50);
  display.println(F("to turn back"));

  display.display();
  
  // Desbloquear el semáforo
  xSemaphoreGive(semaphoreDisplay);

  //Logica de si se llegara a pulsar cualquier boton
  while(!(  buttonState(PIN::Buttons::BACK ) == HIGH  ||
            buttonState(PIN::Buttons::UP   ) == HIGH  ||
            buttonState(PIN::Buttons::DOWN ) == HIGH  ||
            buttonState(PIN::Buttons::LEFT ) == HIGH  ||
            buttonState(PIN::Buttons::RIGHT) == HIGH  || 
            buttonState(PIN::Buttons::ENTER) == HIGH     ));
  delay(DEBOUNCE_TIME);  // delay para evitar pulsaciones de mas de las que el usuario no hizo voluntariamente

}