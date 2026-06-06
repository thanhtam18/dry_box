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

void HeatController::update(float currentTemp,
                            float currentHumidity)
{
    // ==========================
    // OVERHEAT
    // ==========================
    if (currentTemp >= maxSafeTemp)
    {
        shutdown();
        overheat = true;
        return;
    }

    // ==========================
    // HEATER CONTROL
    // Bang-Bang + Hysteresis
    // ==========================

    const float HEAT_HYST = 2.0f;

    static bool heaterEnabled = true;

    if (currentTemp >= targetTemp)
    {
        heaterEnabled = false;
    }
    else if (currentTemp <= targetTemp - HEAT_HYST)
    {
        heaterEnabled = true;
    }

    heaterPwm =
        heaterEnabled ? maxPower : 0;

    // ==========================
    // FAN IN
    // Luôn tuần hoàn khí nóng
    // ==========================

    fanInPwm = 255;

    // ==========================
    // FAN OUT
    // Chỉ xả ẩm khi đã gần đạt nhiệt độ
    // ==========================

    if (currentTemp >= targetTemp - 2.0f)
    {
        if (currentHumidity > humidityThreshold)
        {
            float humidityExcess =
                currentHumidity -
                humidityThreshold;

            float scale =
                constrain(
                    humidityExcess /
                    (100.0f - humidityThreshold),
                    0.0f,
                    1.0f);

            fanOutPwm =
                fanBase +
                (uint8_t)(
                    (255 - fanBase) *
                    scale);
        }
        else
        {
            fanOutPwm = fanBase;
        }
    }
    else
    {
        // Giai đoạn làm nóng:
        // hạn chế thất thoát nhiệt
        fanOutPwm = 0;
    }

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