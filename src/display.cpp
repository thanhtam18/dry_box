#include "display.h"
#include <LCD_I2C.h>
#include "setting_filament.h"

LCD_I2C lcd(0x27, 16, 2);

String options[] = {"Start", "Sets", "Man"};


void Display::Init(){
    lcd.begin();
    lcd.backlight();
}

void Display::mainDisplay() {
    lcd.clear();
    lcd.setCursor(0, 0);
    if (isRunning) {
        lcd.print("[Running] ");
        lcd.setCursor(0, 1);
        lcd.print(">");
    } else {
        lcd.print("[-Menu-]");
        lcd.print("[T: ");
        lcd.setCursor(14, 0);
        lcd.print("C]");
        
        lcd.setCursor(0, 1);
        lcd.print(">");
        lcd.setCursor(8, 1);
        lcd.print("[H: ");
        lcd.setCursor(15, 1);
        lcd.print("]");
    }
}

void Display::showTemHum(float t, float h) {
    int tempInt = static_cast<int>(t);
    int humInt = static_cast<int>(h);
    if (isRunning) {
        if (tempInt < 100) {
            lcd.setCursor(11, 0);
            lcd.print("[");
            lcd.print(tempInt);
            lcd.print("C]");
        } else {
            lcd.setCursor(10, 0);
            lcd.print("[");
            lcd.print(tempInt);
            lcd.print("C]");
        }

        if (humInt < 100) {
            lcd.setCursor(11, 1);
            lcd.print("[");
            lcd.print(humInt);
            lcd.print("%]");
        } else {
            lcd.setCursor(10, 1);
            lcd.print("[");
            lcd.print(humInt);
            lcd.print("%]");
        }
    } else {
        if (tempInt < 100) {
            lcd.setCursor(8, 0);
            lcd.print("[T: ");
            lcd.print(tempInt);
            lcd.print("C]");
        } else {
            lcd.setCursor(8, 0);
            lcd.print("[T:");
            lcd.print(tempInt);
            lcd.print("C]");
        }
        
         if (humInt < 100) {
            lcd.setCursor(8, 1);
            lcd.print("[H: ");
            lcd.print(humInt);
            lcd.print("%]");
        } else {
            lcd.setCursor(8, 1);
            lcd.print("[H:");
            lcd.print(humInt);
            lcd.print("%]");
        }
    }
}
void Display::startDisplay() {
    if (!lastStartDisplayCalled) {
        lcd.clear();
        lastStartDisplayCalled = true;
    }
    lcd.setCursor(1, 0);
    lcd.print("[Type]");
    lcd.setCursor(8, 0);
    lcd.print("[Hh:Mm]");
}

void Display::setsDisplay() {
    if (!lastSetsDisplayCalled) {
        lcd.clear();
        lastSetsDisplayCalled = true;
    }
    lcd.setCursor(1, 0);
    lcd.print("[Type]");
    lcd.setCursor(8, 0);
    lcd.print("[Temp]");
}

void Display::showSelection(int selection) {
    unsigned long now = millis();
    if (now - lastBlinkMillis >= kBlinkIntervalMs) {
        lastBlinkMillis = now;
        selectionVisible = !selectionVisible;
    }
    lcd.setCursor(2, 1);
    if (selectionVisible) {
        lcd.print(options[selection]);
        for (int i = options[selection].length(); i < kSelectionWidth; i++) {
            lcd.print(' ');
        }
    } else {
        for (int i = 0; i < kSelectionWidth; i++) {
            lcd.print(' ');
        }
    }
}

// ===================== SETTINGS SCREEN METHODS ======================

void Display::resetSettingsState() {
    currentFilament = PLA;
    currentTemperature = 40;
    settingsStep = 0;
    cursorOnType = true;
}

void Display::setSettingsFilament(FilamentType type) {
    currentFilament = type;
}

void Display::setSettingsTemperature(int temp) {
    if (temp >= 40 && temp <= 90) {
        currentTemperature = temp;
    }
}

void Display::setSettingsStep(int step) {
    settingsStep = step;
}

void Display::setCursorOnType(bool onType) {
    cursorOnType = onType;
}

void Display::updateSettingsDisplay() {
    // Only update on display change or when needed
    
    if (lastFilamentDisplay != currentFilament || lastTemperatureDisplay != currentTemperature || lastCursorOnTypeDisplay != cursorOnType) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("[Type]");
        lcd.setCursor(8, 0);
        lcd.print("[Temp]");
        
        // Row 1: Display filament type and temperature with cursor
        lcd.setCursor(0, 1);
        
        // Type field with cursor
        if (cursorOnType) {
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        
        Filament filament;
        String name = filament.getFilamentName(currentFilament);
        lcd.print(name);
        for (int i = name.length(); i < 4; i++) {
            lcd.print(" ");
        }
        
        
        // Temperature field with cursor
        lcd.setCursor(8, 1);
        if (!cursorOnType) {
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        

        if (currentTemperature < 100) {
            lcd.print(" ");
        }
        lcd.print(currentTemperature);
        lcd.print("C");
        
        lastFilamentDisplay = currentFilament;
        lastTemperatureDisplay = currentTemperature;
        lastCursorOnTypeDisplay = cursorOnType;
    }
}

void Display::setConfirmSelection(int selection) {
    if (selection == 0 || selection == 1) {
        confirmSelection = selection;
    }
}

void Display::showConfirmDialog(int selection) {
    confirmSelection = selection;
    
    if (lastConfirmSelection != selection) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Save Setting?");
        
        lcd.setCursor(0, 1);
        
        // Display Yes/No with selection cursor
        if (selection == 0) {  // Yes selected
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        lcd.print("Yes  ");
        
        if (selection == 1) {  // No selected
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        lcd.print("No");
        
        lastConfirmSelection = selection;
    }
}

void Display::resetConfirmDialog() {
    lastConfirmSelection = -1;
}

void Display::resetSettingsDisplayState() {
    lastFilamentDisplay = (FilamentType)-1;
    lastTemperatureDisplay = -1;
    lastCursorOnTypeDisplay = true;
    lastSetsDisplayCalled = false;  // Reset flag to allow setsDisplay() to clear next time
}

// ===================== START SCREEN METHODS ======================

void Display::resetStartState() {
    startFilament = PLA;
    startHours = 0;
    startMinutes = 0;
    startStep = 0;
    cursorOnHours = true;
    startConfirmSelection = 0;
}

void Display::setStartFilament(FilamentType type) {
    startFilament = type;
}

void Display::setStartTime(int hours, int minutes) {
    if (hours >= 0 && hours <= 23) {
        startHours = hours;
    }
    if (minutes >= 0 && minutes <= 59) {
        startMinutes = minutes;
    }
}

void Display::setStartStep(int step) {
    startStep = step;
}

void Display::setCursorOnHours(bool onHours) {
    cursorOnHours = onHours;
}

void Display::updateStartDisplay() {
    if (lastStartFilamentDisplay != startFilament || lastStartHoursDisplay != startHours || 
        lastStartMinutesDisplay != startMinutes || lastStartStepDisplay != startStep) {
        
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("[Type]");
        lcd.setCursor(8, 0);
        lcd.print("[Hh:Mm]");
        
        // Row 1: Display filament type and time with cursor
        lcd.setCursor(0, 1);
        
        // Show cursor on filament if at SELECT_FILAMENT step
        if (startStep == 0) {  // START_SELECT_FILAMENT
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        
        Filament filament;
        String name = filament.getFilamentName(startFilament);
        lcd.print(name);
        for (int i = name.length(); i < 4; i++) {
            lcd.print(" ");
        }
        
        // Time display with cursor
        lcd.setCursor(8, 1);
        if (startStep == 1) {  // START_SET_HOURS - show cursor
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        
        if (startHours < 10) {
            lcd.print("0");
        }
        lcd.print(startHours);
        lcd.print(":");
        
        // Cursor for minutes
        if (startStep == 2) {  // START_SET_MINUTES
            // Reposition for minutes cursor
            lcd.setCursor(12, 1);
            lcd.print(">");
            lcd.setCursor(13, 1);
        }
        
        if (startMinutes < 10) {
            lcd.print("0");
        }
        lcd.print(startMinutes);
        
        lastStartFilamentDisplay = startFilament;
        lastStartHoursDisplay = startHours;
        lastStartMinutesDisplay = startMinutes;
        lastStartStepDisplay = startStep;
    }
}

void Display::setStartConfirmSelection(int selection) {
    if (selection == 0 || selection == 1) {
        startConfirmSelection = selection;
    }
}

void Display::showStartConfirmDialog(int selection) {
    startConfirmSelection = selection;
    
    if (lastStartConfirmSelection != selection) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Run Dry?");
        
        lcd.setCursor(0, 1);
        
        // Display Yes/No with selection cursor
        if (selection == 0) {  // Yes selected
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        lcd.print("Yes  ");
        
        if (selection == 1) {  // No selected
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        lcd.print("No");
        
        lastStartConfirmSelection = selection;
    }
}

void Display::resetStartConfirmDialog() {
    lastStartConfirmSelection = -1;
}

void Display::resetStartDisplayState() {
    lastStartFilamentDisplay = (FilamentType)-1;
    lastStartHoursDisplay = -1;
    lastStartMinutesDisplay = -1;
    lastStartConfirmSelection = -1;
    lastStartStepDisplay = -1;  // Reset step tracking
    lastStartDisplayCalled = false;  // Reset flag to allow startDisplay() to clear next time
}

void Display::showCountdown() {
    // Calculate remaining time
    unsigned long elapsedMs;
    if (isPaused) {
        // If paused, use the paused elapsed time
        elapsedMs = pausedElapsedMs;
    } else {
        // If running, calculate from current time
        elapsedMs = millis() - countdownStartMs;
    }
    
    long remainingMs = (long)countdownTotalMs - (long)elapsedMs;
    
    // If countdown finished, stop
    if (remainingMs <= 0) {
        remainingMs = 0;
    }
    
    // Convert remaining milliseconds to hours, minutes and seconds
    unsigned long remainingSeconds = remainingMs / 1000;
    int hours = remainingSeconds / 3600;
    int minutes = (remainingSeconds % 3600) / 60;
    int seconds = remainingSeconds % 60;
    
    // Only update LCD nếu giây đã thay đổi (tối thiểu hóa I2C operations)
    if (lastDisplayedSeconds != seconds) {
        lastDisplayedSeconds = seconds;
        
        lcd.setCursor(1, 1);
        
        // Format: HH:MM:SS or MM:SS
        if (hours > 0) {
            if (hours < 10) lcd.print("0");
            lcd.print(hours);
            lcd.print(":");
            if (minutes < 10) lcd.print("0");
            lcd.print(minutes);
            lcd.print(":");
            if (seconds < 10) lcd.print("0");
            lcd.print(seconds);
        } else {
            // Only show MM:SS if hours = 0
            if (minutes < 10) lcd.print("0");
            lcd.print(minutes);
            lcd.print(":");
            if (seconds < 10) lcd.print("0");
            lcd.print(seconds);
            lcd.print("   ");  // Padding to clear old content
        }
    }
}

// ===================== PAUSE SCREEN METHODS ======================

void Display::showPauseDialog(int selection) {
    pauseSelection = selection;
    
    if (lastPauseSelection != selection) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Paused");
        
        lcd.setCursor(0, 1);
        
        // Display Resume/Stop with selection cursor
        if (selection == 0) {  // Resume selected
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        lcd.print("Resume ");
        
        if (selection == 1) {  // Stop selected
            lcd.print(">");
        } else {
            lcd.print(" ");
        }
        lcd.print("Stop");
        
        lastPauseSelection = selection;
    }
}

void Display::setPauseSelection(int selection) {
    if (selection == 0 || selection == 1) {
        pauseSelection = selection;
    }
}

// ===================== PWM DISPLAY METHODS ======================

void Display::showPWMValues(uint8_t heaterPwm, uint8_t fanInPwm, uint8_t fanOutPwm) {
    // Only clear and setup display on first call (when transitioning to this screen)
    if (!lastPWMDisplayShown) {
        lcd.clear();
        lastPWMDisplayShown = true;
        
        // Setup display layout once
        lcd.setCursor(0, 0);
        lcd.print("Heater");
        
        lcd.setCursor(8, 0);
        lcd.print("IN");
        
        lcd.setCursor(13, 0);
        lcd.print("OUT");
    }
    
    // Convert PWM values (0-255) to percentage (0-100)
    int heaterPercent = (int)(heaterPwm * 100 / 255);
    int fanInPercent = (int)(fanInPwm * 100 / 255);
    int fanOutPercent = (int)(fanOutPwm * 100 / 255);
    
    // Update PWM values on row 1 (only the values, not the labels)
    // Heater percentage
    lcd.setCursor(0, 1);
    if (heaterPercent < 10) lcd.print("  ");
    else if (heaterPercent < 100) lcd.print(" ");
    lcd.print(heaterPercent);
    lcd.print("%");
    
    // Fan In percentage
    lcd.setCursor(7, 1);
    if (fanInPercent < 10) lcd.print("  ");
    else if (fanInPercent < 100) lcd.print(" ");
    lcd.print(fanInPercent);
    lcd.print("%");
    
    // Fan Out percentage
    lcd.setCursor(12, 1);
    if (fanOutPercent < 10) lcd.print("  ");
    else if (fanOutPercent < 100) lcd.print(" ");
    lcd.print(fanOutPercent);
    lcd.print("%");
}

void Display::resetPWMDisplayState() {
    lastPWMDisplayShown = false;
}

// ===================== MANUAL SCREEN METHODS ======================

void Display::setManualTargetTemp(int temp) {
    if (temp >= 40 && temp <= 80) {
        manualTargetTemp = temp;
    }
}

void Display::setManualCurrentTemp(float temp) {
    manualCurrentTemp = temp;
}

void Display::setManualRunning(bool running) {
    manualIsRunning = running;
}

void Display::updateManualDisplay() {
    int tempInt = static_cast<int>(manualCurrentTemp);
    
    if (lastManualTargetDisplay != manualTargetTemp || 
        lastManualCurrentDisplay != tempInt || 
        lastManualRunningStateDisplay != manualIsRunning) {
        
        lcd.clear();
        
        // Row 0: Headers
        lcd.setCursor(0, 0);
        lcd.print("[T1]  [T2]");
        
        // Row 1: Values and status
        lcd.setCursor(0, 1);
        
        // T1 (target temp)
        if (manualTargetTemp < 10) {
            lcd.print("  ");
        } else if (manualTargetTemp < 100) {
            lcd.print(" ");
        }
        lcd.print(manualTargetTemp);
        lcd.print("C");
        
        // T2 (current temp)
        lcd.setCursor(6, 1);
        if (tempInt < 10) {
            lcd.print("  ");
        } else if (tempInt < 100) {
            lcd.print(" ");
        }
        lcd.print(tempInt);
        lcd.print("C");
        
        // Status
        lcd.setCursor(11, 1);
        if (manualIsRunning) {
            lcd.print(" [ON]");
        } else {
            lcd.print("[OFF]");
        }
        
        lastManualTargetDisplay = manualTargetTemp;
        lastManualCurrentDisplay = tempInt;
        lastManualRunningStateDisplay = manualIsRunning;
    }
}

void Display::resetManualDisplayState() {
    lastManualTargetDisplay = -1;
    lastManualCurrentDisplay = -1.0;
    lastManualRunningStateDisplay = false;
    lastManualDisplayCalled = false;
}
