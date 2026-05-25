#include "rotary_handler.h"

// Static member initialization
RotaryHandler* RotaryHandler::instance = nullptr;

RotaryHandler::RotaryHandler(int minSel, int maxSel)
    : currentSelection(minSel), maxSelection(maxSel), minSelection(minSel) {
    instance = this;
}

void RotaryHandler::begin(uint8_t pin1, uint8_t pin2, uint8_t clicksPerStep) {
    rotary.begin(pin1, pin2, clicksPerStep);
    rotary.setLeftRotationHandler(staticLeftRotationHandler);
    rotary.setRightRotationHandler(staticRightRotationHandler);
}

void RotaryHandler::loop() {
    rotary.loop();
}

int RotaryHandler::getSelection() const {
    return currentSelection;
}

void RotaryHandler::setSelection(int value) {
    if (value >= minSelection && value <= maxSelection) {
        currentSelection = value;
    }
}

bool RotaryHandler::canChangeSelection() {
    unsigned long currentTime = millis();
    if (currentTime - lastChangeTime >= debounceDelay) {
        lastChangeTime = currentTime;
        return true;
    }
    return false;
}

void RotaryHandler::incrementSelection() {
    if (!canChangeSelection()) return;
    
    currentSelection++;
    if (currentSelection > maxSelection) {
        currentSelection = maxSelection;  // Wrap around
    }
    Serial.print("Selection: ");
    Serial.println(currentSelection);
}

void RotaryHandler::decrementSelection() {
    if (!canChangeSelection()) return;
    
    currentSelection--;
    if (currentSelection < minSelection) {
        currentSelection = minSelection;  // Wrap around
    }
    Serial.print("Selection: ");
    Serial.println(currentSelection);
}

void RotaryHandler::setMaxSelection(int max) {
    maxSelection = max;
}

void RotaryHandler::setMinSelection(int min) {
    minSelection = min;
}

void RotaryHandler::setDebounceDelay(unsigned long delay) {
    debounceDelay = delay;
}

int RotaryHandler::getRotaryPosition() const {
    return rotary.getPosition();
}

// Static handlers that delegate to instance methods
void RotaryHandler::staticLeftRotationHandler(Rotary& r) {
    if (instance) {
        instance->decrementSelection();
    }
}

void RotaryHandler::staticRightRotationHandler(Rotary& r) {
    if (instance) {
        instance->incrementSelection();
    }
}


