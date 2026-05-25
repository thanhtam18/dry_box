#include "setting_filament.h"

// ==== DEFINE STATIC CONSTANTS ====
const int Filament::EEPROM_PLA_ADDR  = 0;
const int Filament::EEPROM_PETG_ADDR = 2;
const int Filament::EEPROM_TPU_ADDR  = 4;
const int Filament::EEPROM_INIT_ADDR = 6;
const byte Filament::EEPROM_INIT_FLAG = 0xAB;  // Magic number

// Default temps (fix undefined reference)
const int Filament::DEFAULT_PLA_TEMP  = 40;
const int Filament::DEFAULT_PETG_TEMP = 50;
const int Filament::DEFAULT_TPU_TEMP  = 60;

// Constructor
Filament::Filament() {}

// Check if EEPROM has been initialized
bool Filament::isInitialized() {
  byte flag = 0;
  EEPROM.get(EEPROM_INIT_ADDR, flag);
  return flag == EEPROM_INIT_FLAG;
}

// Get EEPROM address
int Filament::getEEPROMAddress(FilamentType type) {
  switch (type) {
    case PLA:  return EEPROM_PLA_ADDR;
    case PETG: return EEPROM_PETG_ADDR;
    case TPU:  return EEPROM_TPU_ADDR;
    default:   return EEPROM_PLA_ADDR;
  }
}

// Initialize EEPROM with default values
void Filament::initializeDefault() {
  EEPROM.put(EEPROM_PLA_ADDR,  DEFAULT_PLA_TEMP);
  EEPROM.put(EEPROM_PETG_ADDR, DEFAULT_PETG_TEMP);
  EEPROM.put(EEPROM_TPU_ADDR,  DEFAULT_TPU_TEMP);
  EEPROM.put(EEPROM_INIT_ADDR, EEPROM_INIT_FLAG);  // Mark as initialized
}

// Get temperature
int Filament::getTemperature(FilamentType type) {
  int addr = getEEPROMAddress(type);
  int temperature = 0;
  EEPROM.get(addr, temperature);

  // Validate
  if (temperature < 40 || temperature > 90) {
    switch (type) {
      case PLA:  return DEFAULT_PLA_TEMP;
      case PETG: return DEFAULT_PETG_TEMP;
      case TPU:  return DEFAULT_TPU_TEMP;
    }
  }
  return temperature;
}

// Set temperature
void Filament::setTemperature(FilamentType type, int temperature) {
  if (temperature < 40 || temperature > 90) return;
  EEPROM.put(getEEPROMAddress(type), temperature);
}

// Get filament name
String Filament::getFilamentName(FilamentType type) {
  if (type < FILAMENT_COUNT) return filamentNames[type];
  return "Unknown";
}

// Get all temperatures
int* Filament::getAllTemperatures() {
  static int temps[FILAMENT_COUNT];
  for (int i = 0; i < FILAMENT_COUNT; i++) {
    temps[i] = getTemperature((FilamentType)i);
  }
  return temps;
}