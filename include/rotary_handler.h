#ifndef RotaryHandler_h
#define RotaryHandler_h

#include <Arduino.h>
#include <Rotary.h>


class RotaryHandler {
private:
    Rotary rotary;
    int currentSelection;
    int maxSelection;
    int minSelection;
    unsigned long lastChangeTime = 0;
    unsigned long debounceDelay = 100;  // milliseconds
    static RotaryHandler* instance;
    
    static void staticLeftRotationHandler(Rotary& r);
    static void staticRightRotationHandler(Rotary& r);
    bool canChangeSelection();
    
public:
    RotaryHandler(int minSel = 1, int maxSel = 3);
    
    void begin(uint8_t pin1, uint8_t pin2, uint8_t clicksPerStep = 4);
    void loop();
    
    int getSelection() const;
    void setSelection(int value);
    void setMaxSelection(int max);
    void setMinSelection(int min);
    void setDebounceDelay(unsigned long delay);
    void incrementSelection();
    void decrementSelection();
    // For getting rotary position and direction
    int getRotaryPosition() const;
};

#endif
