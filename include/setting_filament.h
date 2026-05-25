#ifndef SETTING_FILAMENT_H
#define SETTING_FILAMENT_H

#include "Arduino.h"
#include <EEPROM.h>

// Filament types
enum FilamentType {
  PLA,
  PETG,
  TPU,
  FILAMENT_COUNT
};

class Filament {
private:
  // EEPROM addresses for storing temperature (2 bytes each)
  static const int EEPROM_PLA_ADDR;
  static const int EEPROM_PETG_ADDR;
  static const int EEPROM_TPU_ADDR;
  static const int EEPROM_INIT_ADDR;  // Address for init flag
  static const byte EEPROM_INIT_FLAG;  // Magic number to mark as initialized

  // Default temperatures (declared only, defined in .cpp)
  static const int DEFAULT_PLA_TEMP;
  static const int DEFAULT_PETG_TEMP;
  static const int DEFAULT_TPU_TEMP;

  // Filament names
  String filamentNames[FILAMENT_COUNT] = {"PLA", "PETG", "TPU"};

  // Get EEPROM address
  int getEEPROMAddress(FilamentType type);

public:
  Filament();

  // Check if EEPROM has been initialized
  bool isInitialized();

  // Initialize EEPROM with default values
  void initializeDefault();

  // Get temperature for a specific filament type
  int getTemperature(FilamentType type);

  // Set temperature
  void setTemperature(FilamentType type, int temperature);

  // Name getter
  String getFilamentName(FilamentType type);

  // Get all temps
  int* getAllTemperatures();
};

#endif