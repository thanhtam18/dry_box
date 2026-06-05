#include "heat_controller.h"

HeatController::HeatController(uint8_t hPin, uint8_t fInPin, uint8_t fOutPin)
: heaterPin(hPin), fanInPin(fInPin), fanOutPin(fOutPin) {}

void HeatController::begin() {
    pinMode(heaterPin, OUTPUT);
    pinMode(fanInPin, OUTPUT);
    pinMode(fanOutPin, OUTPUT);
}

void HeatController::setTarget(float temp) {
    targetTemp = temp;
}

void HeatController::setMaxPower(uint8_t pwm) {
    maxPower = constrain(pwm, 0, 255);
}

void HeatController::setFanBase(uint8_t basePwm) {
    fanBase = constrain(basePwm, 0, 255);
}

void HeatController::setHumidityThreshold(float threshold) {
    humidityThreshold = threshold;
}

void HeatController::setMaxSafeTemp(float temp) {
    maxSafeTemp = temp;
}

void HeatController::resetSafety() {
    overheat = false;
}

void HeatController::update(float currentTemp, float currentHumidity) {

    // ==========================
    // OVERHEAT
    // ==========================
    if (currentTemp >= maxSafeTemp) {
        shutdown();
        overheat = true;
        return;
    }

    // ==========================
    // FILTER TEMP (giảm noise)
    // ==========================
    filteredTemp = 0.25 * currentTemp + 0.75 * filteredTemp;

    float error = targetTemp - filteredTemp;

    // ==========================
    // 1. BOOST MODE (không cần tune)
    // ==========================
    if (error > 12) {
        heaterPwm = maxPower;
    }

    // ==========================
    // 2. MID ZONE (auto scaling)
    // ==========================
    else if (error > 0) {

        // nonlinear control (rất quan trọng)
        float e = error / 12.0;   // normalize 0→1

        // curve power (giúp nhanh lúc đầu, mượt lúc gần)
        heaterPwm = maxPower * (e * e);  // quadratic curve
    }

    // ==========================
    // 3. AT TARGET
    // ==========================
    else {
        heaterPwm = 0;
    }

    heaterPwm = constrain(heaterPwm, 0, maxPower);

    // ==========================
    // FAN IN (không phá nhiệt)
    // ==========================
    if (error > 12) {
        fanInPwm = 255;
    } else if (error > 0) {
        fanInPwm = map(error, 0, 12, fanBase, 180);
    } else {
        fanInPwm = fanBase;
    }

    fanInPwm = constrain(fanInPwm, fanBase, 255);

    // ==========================
    // FAN OUT
    // ==========================
    if (filteredTemp >= targetTemp && currentHumidity > humidityThreshold) {
        float humidityExcess = currentHumidity - humidityThreshold;
        float humidityRange = 100.0 - humidityThreshold;
        float scale = constrain(humidityExcess / humidityRange, 0.0, 1.0);
        fanOutPwm = fanBase + (uint8_t)((255 - fanBase) * scale + 0.5);
    } else {
        fanOutPwm = fanBase;
    }

    fanOutPwm = constrain(fanOutPwm, fanBase, 255);

    // ==========================
    // APPLY
    // ==========================
    analogWrite(heaterPin, heaterPwm);
    analogWrite(fanInPin, fanInPwm);
    analogWrite(fanOutPin, fanOutPwm);
}

void HeatController::shutdown() {
    heaterPwm = 0;
    fanInPwm  = 0;
    fanOutPwm = 0;

    analogWrite(heaterPin, 0);
    analogWrite(fanInPin, 0);
    analogWrite(fanOutPin, 0);
}