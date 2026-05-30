#pragma once
#include <Arduino.h>
#include "setting_filament.h"

class Display {
 private:
    static const unsigned long kBlinkIntervalMs = 500;
    unsigned long lastBlinkMillis = 0;
    bool selectionVisible = true;
    static const int kSelectionWidth = 5;
    
    // Settings screen state
    FilamentType currentFilament = PLA;
    int currentTemperature = 200;
    int settingsStep = 0;  // 0 = select filament, 1 = select temperature, 2 = confirm
    bool cursorOnType = true;  // true = on Type, false = on Temp
    int confirmSelection = 0;  // 0 = Yes, 1 = No
    int lastConfirmSelection = -1;  // Track previous confirm selection to detect changes
    FilamentType lastFilamentDisplay = (FilamentType)-1;  // Track last displayed filament
    int lastTemperatureDisplay = -1;  // Track last displayed temperature
    bool lastCursorOnTypeDisplay = true;  // Track last displayed cursor position
    bool lastSetsDisplayCalled = false;  // Track if setsDisplay() was already called
    bool lastManualDisplayCalled = false;  // Track if manualDisplay() was already called
    FilamentType startFilament = PLA;
    int startHours = 0;
    int startMinutes = 0;
    int startStep = 0;  // 0 = select filament, 1 = set hours, 2 = set minutes, 3 = confirm
    bool cursorOnHours = true;  // true = on Hours, false = on Minutes (during time setting)
    int startConfirmSelection = 0;  // 0 = Yes, 1 = No
    int lastStartFilamentDisplay = -1;
    int lastStartHoursDisplay = -1;
    int lastStartMinutesDisplay = -1;
    int lastStartConfirmSelection = -1;
    int lastStartStepDisplay = -1;  // Track last displayed step to detect changes
    bool lastStartDisplayCalled = false;  // Track if startDisplay() was already called
    
    // Running state
    bool isRunning = false;
    unsigned long countdownTotalMs = 0;  // Total countdown duration in milliseconds
    unsigned long countdownStartMs = 0;  // When countdown started
    int lastDisplayedCountdownHours = -1;  // Track last displayed countdown hours
    int lastDisplayedCountdownMinutes = -1;  // Track last displayed countdown minutes
    
    // Pause state
    bool isPaused = false;  // Whether countdown is paused
    unsigned long pausedElapsedMs = 0;  // Elapsed time when paused
    int pauseSelection = 0;  // 0 = Resume, 1 = Stop
    int lastPauseSelection = -1;  // Track last displayed pause selection
    
    // Countdown optimization
    int lastDisplayedSeconds = -1;  // Track last displayed seconds to minimize LCD updates
    
    // PWM display state
    bool lastPWMDisplayShown = false;  // Track if PWM display was already shown
    
    // Manual screen state
    int manualTargetTemp = 40;  // Target temperature for manual mode
    float manualCurrentTemp = 0.0;  // Current temperature from DHT11
    bool manualIsRunning = false;  // Whether manual heater is running
    int lastManualTargetDisplay = -1;  // Track last displayed target temp
    float lastManualCurrentDisplay = -1.0;  // Track last displayed current temp
    bool lastManualRunningStateDisplay = false;  // Track last displayed running state

 public:
    void Init();
    void mainDisplay();
    void startDisplay();
    void setsDisplay();
    void showTemHum(float t, float h);
    void showSelection(int selection);
    
    // Settings screen methods
    void updateSettingsDisplay();
    void setSettingsFilament(FilamentType type);
    void setSettingsTemperature(int temp);
    void setSettingsStep(int step);
    void setCursorOnType(bool onType);
    void resetSettingsState();
    void showConfirmDialog(int selection);  // 0 = Yes, 1 = No
    void setConfirmSelection(int selection);
    void resetConfirmDialog();  // Reset confirm dialog state
    void resetSettingsDisplayState();  // Reset settings display state
    
    // Start screen methods
    void updateStartDisplay();
    void setStartFilament(FilamentType type);
    void setStartTime(int hours, int minutes);
    void setStartStep(int step);
    void setCursorOnHours(bool onHours);
    void resetStartState();
    void showStartConfirmDialog(int selection);  // 0 = Yes, 1 = No
    void setStartConfirmSelection(int selection);
    void resetStartConfirmDialog();
    void resetStartDisplayState();
    
    // Main screen running state
    void setRunning(bool running) { isRunning = running; }
    bool getRunning() const { return isRunning; }
    void setCountdownDuration(int hours, int minutes) {
        countdownTotalMs = ((unsigned long)hours * 3600 + (unsigned long)minutes * 60) * 1000;
        countdownStartMs = millis();
        lastDisplayedCountdownHours = -1;  // Reset to force first display update
        lastDisplayedCountdownMinutes = -1;
        lastDisplayedSeconds = -1;  // Reset seconds tracking for optimized updates
    }
    void showCountdown();  // Display countdown timer
    void pauseCountdown() {  // Pause the countdown
        if (isRunning && !isPaused) {
            pausedElapsedMs = millis() - countdownStartMs;
            isPaused = true;
        }
    }
    void resumeCountdown() {  // Resume the countdown
        if (isRunning && isPaused) {
            countdownStartMs = millis() - pausedElapsedMs;
            isPaused = false;
        }
    }
    void resetPauseState() {  // Reset pause state
        isPaused = false;
        pausedElapsedMs = 0;
        lastPauseSelection = -1;  // Reset to force screen update on next pause
        lastDisplayedSeconds = -1;  // Reset seconds tracking for next countdown display
    }
    bool isCountdownFinished() {  // Check if countdown has finished
        if (!isRunning || isPaused) return false;
        
        unsigned long elapsedMs = millis() - countdownStartMs;
        long remainingMs = (long)countdownTotalMs - (long)elapsedMs;
        
        return remainingMs <= 0;
    }
    
    // Pause screen methods
    void showPauseDialog(int selection);  // 0 = Resume, 1 = Stop
    void setPauseSelection(int selection);
    
    // PWM display methods
    void showPWMValues(uint8_t heaterPwm, uint8_t fanInPwm, uint8_t fanOutPwm);
    void resetPWMDisplayState();  // Reset PWM display state when exiting screen
    
    // Getters
    FilamentType getSettingsFilament() const { return currentFilament; }
    int getSettingsTemperature() const { return currentTemperature; }
    int getSettingsStep() const { return settingsStep; }
    bool isCursorOnType() const { return cursorOnType; }
    int getConfirmSelection() const { return confirmSelection; }
    
    // Manual screen methods
    void updateManualDisplay();
    void setManualTargetTemp(int temp);
    void setManualCurrentTemp(float temp);
    void setManualRunning(bool running);
    void resetManualDisplayState();
    int getManualTargetTemp() const { return manualTargetTemp; }
    bool isManualRunning() const { return manualIsRunning; }
};