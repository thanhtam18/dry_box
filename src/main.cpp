/*
  Dry Box Controller
  Author: Tam Nguyen
  Date: 2024-06-01
  Description: This is the main logic for the dry box controller.It manages the different screens, 
  user interactions, and coordinates between the display, rotary encoder, button, filament settings,
  and heat controller.
*/

#include <Arduino.h>
#include <DHT.h>
#include <Button.h>
#include "display.h"
#include "rotary_handler.h"
#include "setting_filament.h"
#include "heat_controller.h"

// ==================== CONSTANTS ======================
const int DHT_PIN = 5;
const int DHT_TYPE = DHT_TYPE_11;
const int MENU_MIN = 0;
const int MENU_MAX = 2;   // 0=Start, 1=Settings, 2=Manual
const int ROTARY_PIN1 = 3;
const int ROTARY_PIN2 = 2;
const int CLICKS_PER_STEP = 4;  // Adjust based on rotary encoder resolution
const int BUTTON_PIN = 4;
const int HEATER_PIN = 9;
const int FAN_IN_PIN = 10;
const int FAN_OUT_PIN = 11;

// ==================== SCREEN MODES =====================
enum ScreenMode {
  MAIN_SCREEN = 0,
  START_SCREEN,
  SETTINGS_SCREEN,
  MANUAL_SCREEN,
  PAUSE_SCREEN,
  PWM_DISPLAY_SCREEN
};

// ==================== SETTINGS STATES =====================
enum SettingsStep {
  SETTINGS_SELECT_FILAMENT = 0,
  SETTINGS_SET_TEMPERATURE = 1,
  SETTINGS_CONFIRM = 2,
  SETTINGS_SAVE = 3
};

// ==================== START SCREEN STATES =====================
enum StartStep {
  START_SELECT_FILAMENT = 0,
  START_SET_HOURS = 1,
  START_SET_MINUTES = 2,
  START_CONFIRM = 3
};

// ==================== PAUSE SCREEN STATES =====================
enum PauseStep {
  PAUSE_CONFIRM = 0  // 0 = Resume, 1 = Stop
};

// ==================== MANUAL SCREEN STATES =====================
enum ManualStep {
  MANUAL_ADJUST_TEMP = 0,
  MANUAL_RUNNING = 1
};

// ==================== OBJECTS ==========================
DHT_Async dht(DHT_PIN, DHT_TYPE);
Display display;
Button button(BUTTON_PIN);
RotaryHandler rotaryHandler(MENU_MIN, MENU_MAX);
Filament filament;
HeatController heatController(HEATER_PIN, FAN_IN_PIN, FAN_OUT_PIN);  // heaterPin, fanInPin, fanOutPin

// ================= SCREEN STATES ========================
ScreenMode currentScreen = MAIN_SCREEN;
ScreenMode previousScreen = MAIN_SCREEN;

// ==================== ENVIRONMENT SENSOR STATES ===========
float lastTemperature = 0.0;
float lastHumidity = 0.0;
float temperature, humidity;
// ==================== SETTINGS SCREEN STATE ==============
SettingsStep settingsStep = SETTINGS_SELECT_FILAMENT;
FilamentType currentSettingFilament = PLA;
int currentSettingTemperature = 200;
int confirmSelection = 0;  // 0 = Yes, 1 = No

// ==================== START SCREEN STATE ==================
StartStep startStep = START_SELECT_FILAMENT;
FilamentType currentStartFilament = PLA;
int currentStartHours = 0;
int currentStartMinutes = 0;
int startConfirmSelection = 0;  // 0 = Yes, 1 = No
bool isRunning = false;  // Whether the drying process is running

// ==================== PAUSE SCREEN STATE ==================
PauseStep pauseStep = PAUSE_CONFIRM;
int pauseSelection = 0;  // 0 = Resume, 1 = Stop

// ==================== MANUAL SCREEN STATE ==================
ManualStep manualStep = MANUAL_ADJUST_TEMP;
int manualTargetTemp = 40;  // Initial target temperature
bool manualIsRunning = false;  // Whether manual heater is running

// ===================== BUTTON LOGIC =====================
unsigned long lastPress = 0;
const unsigned long DC_TIMEOUT = 300;
const unsigned long LONG_PRESS_TIMEOUT = 1000;  // 1 second for long press
uint8_t pressCount = 0;
bool waitingSingle = false;
bool isLongPressHandled = false;  // Track if long press was already handled

// ===================== DISPLAY UPDATE TIMING =====================
unsigned long lastDisplayUpdate = 0;
const unsigned long DISPLAY_UPDATE_INTERVAL = 100;  // Update display mỗi 100ms để giảm I2C xung đột

// ===================== SETUP ============================ 
void setup() {
  Serial.begin(9600);
  Serial.println("\n========== SETUP START ==========");
  display.Init();
  button.begin();
  rotaryHandler.begin(ROTARY_PIN1, ROTARY_PIN2, CLICKS_PER_STEP);
  heatController.begin();
  
  // Initialize filament EEPROM with defaults (only on first boot)
  if (!filament.isInitialized()) {
    Serial.println("Filament EEPROM initialized");
    filament.initializeDefault();
  }

  display.mainDisplay();
  previousScreen = MAIN_SCREEN;
  Serial.println("========== READY ==========\n");
}

// ===================== LCD UPDATE ON SCREEN CHANGE ======
void updateScreenOnChange() {

  if (currentScreen != previousScreen) {
    Serial.print("[SCR] ");
    Serial.println(currentScreen);

    // Only redraw screen when changed
    switch (currentScreen) {
      case MAIN_SCREEN:     
        display.mainDisplay();    
        rotaryHandler.setMinSelection(MENU_MIN);
        rotaryHandler.setMaxSelection(MENU_MAX);
        break;
      case START_SCREEN:
        display.startDisplay();
        // Initialize start screen
        startStep = START_SELECT_FILAMENT;
        currentStartFilament = PLA;
        currentStartHours = 0;
        currentStartMinutes = 0;
        startConfirmSelection = 0;  // Reset confirmation to Yes
        display.setStartFilament(currentStartFilament);
        display.setStartTime(currentStartHours, currentStartMinutes);
        display.setStartStep(0);
        display.resetStartDisplayState();  // Reset display cache
        rotaryHandler.setMinSelection(0);
        rotaryHandler.setMaxSelection(FILAMENT_COUNT - 1);
        rotaryHandler.setSelection(0);
        break;
      case SETTINGS_SCREEN:
        display.setsDisplay();
        // Initialize settings screen
        settingsStep = SETTINGS_SELECT_FILAMENT;
        currentSettingFilament = PLA;
        currentSettingTemperature = filament.getTemperature(PLA);
        confirmSelection = 0;  // Reset confirmation to Yes
        display.setSettingsFilament(currentSettingFilament);
        display.setSettingsTemperature(currentSettingTemperature);
        display.setCursorOnType(true);
        display.resetSettingsDisplayState();  // Reset display cache
        rotaryHandler.setMinSelection(0);
        rotaryHandler.setMaxSelection(FILAMENT_COUNT - 1);
        rotaryHandler.setSelection(0);
        break;
      case MANUAL_SCREEN:
        // Initialize manual screen
        manualStep = MANUAL_ADJUST_TEMP;
        manualTargetTemp = 40;
        manualIsRunning = false;
        display.setManualTargetTemp(manualTargetTemp);
        display.setManualRunning(manualIsRunning);
        display.resetManualDisplayState();
        rotaryHandler.setMinSelection(40);
        rotaryHandler.setMaxSelection(80);
        rotaryHandler.setSelection(manualTargetTemp);
        break;
      case PAUSE_SCREEN:
        // Initialize pause screen
        pauseStep = PAUSE_CONFIRM;
        pauseSelection = 0;  // Default to Resume
        display.resetPauseState();  // Reset pause state to force screen update
        display.pauseCountdown();  // Pause the countdown
        display.setPauseSelection(pauseSelection);
        rotaryHandler.setMinSelection(0);
        rotaryHandler.setMaxSelection(1);  // 0 = Resume, 1 = Stop
        rotaryHandler.setSelection(0);
        break;
      case PWM_DISPLAY_SCREEN:
        Serial.println("  > Displaying PWM_DISPLAY_SCREEN");
        // Initialize PWM display screen
        break;
    }

    previousScreen = currentScreen;
  }
}
// int temp = 30;
// // Test funcunction for PWM screen adaptive with temperature changes
// void testPWMDisplay() {
//   static unsigned long now = millis();  // Run test for 30 seconds
//   if(millis() - now > 3000) {
//     // Simulate temperature changes from 30°C to 100°C
//     if(temp < 100) {
//       temp += 5;  // Increase temperature by 5°C every 3 seconds
//     }else {
//       temp = 30;  // Reset to 30°C after reaching 100°C
//     }
//     now = millis();  // Reset timer
//   }
// }

// ===================== LOOP ============================
void loop() {
  dht.measure(&temperature, &humidity, false);  // false = non-blocking
  // ======== Update screen if changed ========
  updateScreenOnChange();
  // ======== Update display based on current screen ========
  if (currentScreen == MAIN_SCREEN) {
    if (isRunning) {
      // Check if countdown has finished
      if (display.isCountdownFinished()) {
        Serial.println("DONE");
        isRunning = false;
        display.setRunning(false);
        display.resetPauseState();
        display.mainDisplay();  // Refresh main display to show menu instead of [Running]
        heatController.shutdown();  // Ensure heater and fans are turned off
      } else {
        // Update display mỗi DISPLAY_UPDATE_INTERVAL ms để tránh xung đột I2C
        unsigned long now = millis();
        if (now - lastDisplayUpdate >= DISPLAY_UPDATE_INTERVAL) {
          lastDisplayUpdate = now;
          display.showCountdown();
        }
        display.showTemHum(temperature, humidity);
        heatController.setTarget(filament.getTemperature(currentStartFilament));
        heatController.update(temperature, humidity);
      }
    } else {
      heatController.shutdown();
      display.showTemHum(temperature, humidity);
      display.showSelection(rotaryHandler.getSelection());
    }
    display.resetPWMDisplayState();  // Reset PWM display state in case we return from PWM screen
  }
  else if (currentScreen == PWM_DISPLAY_SCREEN) {
    //dht.measure(&temperature, &humidity, false);  // false = non-blocking
    //testPWMDisplay();  // Simulate temperature changes for testing
    if (isRunning) {
      // Check if countdown has finished
      if (display.isCountdownFinished()) {
        Serial.println("DONE");
        isRunning = false;
        display.setRunning(false);
        display.resetPauseState();
        display.mainDisplay();  // Refresh main display to show menu instead of [Running]
        heatController.shutdown();  // Ensure heater and fans are turned off
      } else {
        unsigned long now = millis();
        if (now - lastDisplayUpdate >= 1000) {
          lastDisplayUpdate = now;
          // Display PWM values
          display.showPWMValues(heatController.getHeaterPwm(), 
                                heatController.getFanInPwm(), 
                                heatController.getFanOutPwm());
                                        Serial.print("Target Temp: ");
          Serial.print(heatController.getTarget());
          Serial.print(" | Current Temp: ");
          Serial.print(temperature);
          Serial.print(" | Humidity: ");
          Serial.print(humidity);
          Serial.print(" | PWM - Heater: ");
          Serial.print(heatController.getHeaterPwm());
          Serial.print(", Fan In: ");
          Serial.print(heatController.getFanInPwm());
          Serial.print(", Fan Out: ");
          Serial.println(heatController.getFanOutPwm());
        }

        heatController.update(temperature, humidity);
      }
    } else {
      // If not running, shouldn't be on this screen
      currentScreen = MAIN_SCREEN;
      previousScreen = PWM_DISPLAY_SCREEN;
    }
  }
  else if (currentScreen == START_SCREEN) {
    if (startStep == START_CONFIRM) {
      display.showStartConfirmDialog(startConfirmSelection);
    } else {
      display.updateStartDisplay();
    }
  }
  else if (currentScreen == SETTINGS_SCREEN) {
    if (settingsStep == SETTINGS_CONFIRM) {
      display.showConfirmDialog(confirmSelection);
    } else {
      display.updateSettingsDisplay();
    }
  }
  else if (currentScreen == PAUSE_SCREEN) {
    display.showPauseDialog(pauseSelection);
  }
  else if (currentScreen == MANUAL_SCREEN) {
    display.setManualCurrentTemp(temperature);
    display.updateManualDisplay();
    
    // Update heater if running
    if (manualIsRunning) {
      heatController.setTarget(manualTargetTemp);
      heatController.update(temperature, humidity);
    } else {
      heatController.shutdown();
    }
  }

  // ===================== BUTTON HANDLING =====================
  if (button.pressed()) {

    unsigned long now = millis();

    // Check for double click (quick presses)
    if (now - lastPress < DC_TIMEOUT) {
      pressCount++;
    } else {
      pressCount = 1;
      waitingSingle = true;
      isLongPressHandled = false;  // Reset long press flag for new press
    }

    lastPress = now;
  }

  // Check for long press (3 seconds) in manual mode
  if (currentScreen == MANUAL_SCREEN && button.read() == Button::PRESSED && !isLongPressHandled) {
    unsigned long now = millis();
    if (now - lastPress >= LONG_PRESS_TIMEOUT) {
      isLongPressHandled = true;
      
      // Toggle manual heater on/off
      if (!manualIsRunning) {
        Serial.println("MANUAL START");
        manualIsRunning = true;
        display.setManualRunning(true);
      } else {
        Serial.println("MANUAL STOP");
        manualIsRunning = false;
        display.setManualRunning(false);
        heatController.shutdown();
      }
      
      pressCount = 0;  // Reset press count to avoid accidental clicks after long press
      waitingSingle = false;
    }
  }

  // Handle after timeout
  if (waitingSingle && (millis() - lastPress > DC_TIMEOUT)) {

    // SINGLE CLICK
    if (pressCount == 1) {
      // Different behavior based on current screen
      if (currentScreen == MAIN_SCREEN) {
        // If running, show PWM display screen; otherwise handle menu selection
        if (isRunning) {
          currentScreen = PWM_DISPLAY_SCREEN;
          previousScreen = MAIN_SCREEN;  // Force screen update
        } else {
          int sel = rotaryHandler.getSelection();
          if (sel == 0) currentScreen = START_SCREEN;
          if (sel == 1) currentScreen = SETTINGS_SCREEN;
          if (sel == 2) currentScreen = MANUAL_SCREEN;
        }
      }
      // PWM display screen button handling
      else if (currentScreen == PWM_DISPLAY_SCREEN) {
        // Single click on PWM display → back to countdown screen
        currentScreen = MAIN_SCREEN;
        previousScreen = PWM_DISPLAY_SCREEN;  // Force screen update
      }
      // Settings screen button handling
      else if (currentScreen == SETTINGS_SCREEN) {
        if (settingsStep == SETTINGS_SELECT_FILAMENT) {
          // Click 1: Save selected filament, move to temperature setting
          settingsStep = SETTINGS_SET_TEMPERATURE;
          currentSettingTemperature = filament.getTemperature(currentSettingFilament);
          display.setSettingsTemperature(currentSettingTemperature);
          display.setCursorOnType(false);
          // Set rotary for temperature adjustment (wider range to support various materials)
          rotaryHandler.setMinSelection(30);
          rotaryHandler.setMaxSelection(300);
          // Clamp temperature to valid range before setting
          int tempToSet = currentSettingTemperature;
          if (tempToSet < 30) tempToSet = 30;
          if (tempToSet > 300) tempToSet = 300;
          rotaryHandler.setSelection(tempToSet);
        }
        else if (settingsStep == SETTINGS_SET_TEMPERATURE) {
          // Click 2: Temperature set, move to confirmation
          settingsStep = SETTINGS_CONFIRM;
          confirmSelection = 0;  // Default to Yes
          display.setConfirmSelection(confirmSelection);
          // Set rotary for Yes/No selection (0 = Yes, 1 = No)
          rotaryHandler.setMinSelection(0);
          rotaryHandler.setMaxSelection(1);
          rotaryHandler.setSelection(confirmSelection);
        }
        else if (settingsStep == SETTINGS_CONFIRM) {
          // Click 3: Handle Yes/No confirmation
          if (confirmSelection == 0) {
            // YES: Save to EEPROM
            filament.setTemperature(currentSettingFilament, currentSettingTemperature);
            
            // Reset confirm dialog state for next time
            display.resetConfirmDialog();
            display.resetSettingsDisplayState();
            
            // Reset for next filament
            settingsStep = SETTINGS_SELECT_FILAMENT;
            display.setCursorOnType(true);
            rotaryHandler.setMinSelection(0);
            rotaryHandler.setMaxSelection(FILAMENT_COUNT - 1);
            
            // Move to next filament for convenience
            if (currentSettingFilament < FILAMENT_COUNT - 1) {
              currentSettingFilament = (FilamentType)(currentSettingFilament + 1);
              rotaryHandler.setSelection(currentSettingFilament);
            } else {
              currentSettingFilament = PLA;
              rotaryHandler.setSelection(0);
            }
            display.setSettingsFilament(currentSettingFilament);
            currentSettingTemperature = filament.getTemperature(currentSettingFilament);
            display.setSettingsTemperature(currentSettingTemperature);
          } else {
            // NO: Go back to filament selection
            display.resetConfirmDialog();
            display.resetSettingsDisplayState();
            
            settingsStep = SETTINGS_SELECT_FILAMENT;
            display.setCursorOnType(true);
            rotaryHandler.setMinSelection(0);
            rotaryHandler.setMaxSelection(FILAMENT_COUNT - 1);
            rotaryHandler.setSelection((int)currentSettingFilament);
            display.setSettingsFilament(currentSettingFilament);
          }
        }
      }
      // Start screen button handling
      else if (currentScreen == START_SCREEN) {
        if (startStep == START_SELECT_FILAMENT) {
          // Click 1: Save selected filament, move to hours setting
          startStep = START_SET_HOURS;
          display.setStartStep(startStep);
          display.setStartTime(currentStartHours, currentStartMinutes);
          // Set rotary for hours adjustment (0-23)
          rotaryHandler.setMinSelection(0);
          rotaryHandler.setMaxSelection(23);
          rotaryHandler.setSelection(currentStartHours);
        }
        else if (startStep == START_SET_HOURS) {
          // Click 2: Hours set, move to minutes setting
          startStep = START_SET_MINUTES;
          display.setStartStep(startStep);
          // Set rotary for minutes adjustment (0-59)
          rotaryHandler.setMinSelection(0);
          rotaryHandler.setMaxSelection(59);
          rotaryHandler.setSelection(currentStartMinutes);
        }
        else if (startStep == START_SET_MINUTES) {
          // Click 3: Minutes set, move to confirmation
          startStep = START_CONFIRM;
          display.setStartStep(startStep);
          startConfirmSelection = 0;  // Default to Yes
          display.setStartConfirmSelection(startConfirmSelection);
          // Set rotary for Yes/No selection
          rotaryHandler.setMinSelection(0);
          rotaryHandler.setMaxSelection(1);
          rotaryHandler.setSelection(startConfirmSelection);
        }
        else if (startStep == START_CONFIRM) {
          // Click 4: Handle Yes/No confirmation
          if (startConfirmSelection == 0) {
            // YES: Start drying process
            Serial.print("START ");
            Serial.print(currentStartHours);
            Serial.print("h");
            Serial.print(currentStartMinutes);
            Serial.println("m");
            display.resetPauseState();  // Reset pause state for new countdown
            isRunning = true;
            display.setRunning(true);
            display.setCountdownDuration(currentStartHours, currentStartMinutes);
            currentScreen = MAIN_SCREEN;
            rotaryHandler.setMinSelection(MENU_MIN);
            rotaryHandler.setMaxSelection(MENU_MAX);
            rotaryHandler.setSelection(MENU_MIN);
            previousScreen = SETTINGS_SCREEN;  // Force screen update
          }
        }
      }
      // Pause screen button handling
      else if (currentScreen == PAUSE_SCREEN) {
        if (pauseSelection == 0) {
          Serial.println("RESUME");
          // Resume: Go back to main screen and continue
          display.resumeCountdown();  // Resume the countdown
          currentScreen = MAIN_SCREEN;
          previousScreen = PAUSE_SCREEN;  // Force screen update
          rotaryHandler.setMinSelection(MENU_MIN);
          rotaryHandler.setMaxSelection(MENU_MAX);
        } else {
          Serial.println("STOP");
          // Stop: Cancel countdown and return to main screen
          isRunning = false;
          display.setRunning(false);
          display.resetPauseState();
          currentScreen = MAIN_SCREEN;
          rotaryHandler.setMinSelection(MENU_MIN);
          rotaryHandler.setMaxSelection(MENU_MAX);
          rotaryHandler.setSelection(MENU_MIN);
          previousScreen = PAUSE_SCREEN;  // Force screen update
        }
      }
      // Manual screen button handling
      else if (currentScreen == MANUAL_SCREEN) {
        if (manualStep == MANUAL_ADJUST_TEMP && !manualIsRunning) {
          // In adjust temp mode and not running: clicking will allow temp adjustment
          // The rotary encoder already handles the adjustment, so just update display
          display.setManualTargetTemp(manualTargetTemp);
          manualStep = MANUAL_ADJUST_TEMP;
        }
      }
    }

    // DOUBLE CLICK
    else if (pressCount >= 2) {
      // If running on main screen, double click → pause screen
      if (currentScreen == MAIN_SCREEN && isRunning) {
        Serial.println("PAUSE");
        currentScreen = PAUSE_SCREEN;
        previousScreen = MAIN_SCREEN;  // Force screen update
      }
      // If on PWM display and running, double click → pause screen
      else if (currentScreen == PWM_DISPLAY_SCREEN && isRunning) {
        Serial.println("PAUSE");
        currentScreen = PAUSE_SCREEN;
        previousScreen = PWM_DISPLAY_SCREEN;  // Force screen update
      }
      // Otherwise, go back to main screen
      else {
        display.resetConfirmDialog();
        display.resetSettingsDisplayState();
        display.resetStartConfirmDialog();
        display.resetStartDisplayState();
        display.resetPauseState();
        display.resetManualDisplayState();
        isRunning = false;
        display.setRunning(false);
        manualIsRunning = false;
        heatController.shutdown();
        currentScreen = MAIN_SCREEN;
        rotaryHandler.setMinSelection(MENU_MIN);
        rotaryHandler.setMaxSelection(MENU_MAX);
        rotaryHandler.setSelection(MENU_MIN);
        settingsStep = SETTINGS_SELECT_FILAMENT;
        pauseSelection = 0;  // Reset pause selection
        display.resetSettingsState();
      }
    }

    pressCount = 0;
    waitingSingle = false;
  }

  // ===================== ROTARY HANDLING ======================
  rotaryHandler.loop();
  
  // Handle rotary changes based on current screen
  if (currentScreen == MAIN_SCREEN) {
    // Main screen uses rotary for menu selection (already handled by RotaryHandler)
  }
  else if (currentScreen == START_SCREEN) {
    // Start screen: rotary changes filament type or time
    int selection = rotaryHandler.getSelection();
    
    if (startStep == START_SELECT_FILAMENT) {
      // Rotary selects filament type
      if ((FilamentType)selection != currentStartFilament) {
        currentStartFilament = (FilamentType)selection;
        display.setStartFilament(currentStartFilament);
      }
    }
    else if (startStep == START_SET_HOURS) {
      // Rotary adjusts hours
      if (selection != currentStartHours) {
        currentStartHours = selection;
        display.setStartTime(currentStartHours, currentStartMinutes);
      }
    }
    else if (startStep == START_SET_MINUTES) {
      // Rotary adjusts minutes
      if (selection != currentStartMinutes) {
        currentStartMinutes = selection;
        display.setStartTime(currentStartHours, currentStartMinutes);
      }
    }
    else if (startStep == START_CONFIRM) {
      // Rotary selects Yes (0) or No (1)
      if (selection != startConfirmSelection) {
        startConfirmSelection = selection;
        display.setStartConfirmSelection(startConfirmSelection);
      }
    }
  }
  else if (currentScreen == SETTINGS_SCREEN) {
    // Settings screen: rotary changes filament type or temperature
    int selection = rotaryHandler.getSelection();
    
    if (settingsStep == SETTINGS_SELECT_FILAMENT) {
      // Rotary selects filament type
      if ((FilamentType)selection != currentSettingFilament) {
        currentSettingFilament = (FilamentType)selection;
        display.setSettingsFilament(currentSettingFilament);
        
        // Automatically load the temperature for this filament
        currentSettingTemperature = filament.getTemperature(currentSettingFilament);
        display.setSettingsTemperature(currentSettingTemperature);
      }
    }
    else if (settingsStep == SETTINGS_SET_TEMPERATURE) {
      // Rotary adjusts temperature
      if (selection != currentSettingTemperature) {
        currentSettingTemperature = selection;
        display.setSettingsTemperature(currentSettingTemperature);
      }
    }
    else if (settingsStep == SETTINGS_CONFIRM) {
      // Rotary selects Yes (0) or No (1)
      if (selection != confirmSelection) {
        confirmSelection = selection;
        display.setConfirmSelection(confirmSelection);
      }
    }
  }
  else if (currentScreen == PAUSE_SCREEN) {
    // Pause screen: rotary selects Resume (0) or Stop (1)
    int newPauseSelection = rotaryHandler.getSelection();
    if (newPauseSelection != pauseSelection) {
      pauseSelection = newPauseSelection;
      display.setPauseSelection(pauseSelection);
    }
  }
  else if (currentScreen == MANUAL_SCREEN) {
    // Manual screen: rotary adjusts target temperature (20-80°C)
    int selection = rotaryHandler.getSelection();
    if (selection != manualTargetTemp) {
      manualTargetTemp = selection;
      display.setManualTargetTemp(manualTargetTemp);
    }
  }
}