#ifndef HEAT_CONTROLLER_H
#define HEAT_CONTROLLER_H

#include <Arduino.h>

class HeatController {
public:
    HeatController(uint8_t heaterPin, uint8_t fanInPin, uint8_t fanOutPin);

    void begin();

    void setTarget(float temp);
    void setMaxPower(uint8_t pwm);
    void setFanBase(uint8_t basePwm);
    void setHumidityThreshold(float threshold);

    void setMaxSafeTemp(float temp);   // NEW: đặt nhiệt độ bảo vệ
    bool isOverheated() const { return overheat; }
    void resetSafety();                // NEW: reset trạng thái bảo vệ

    void update(float currentTemp, float currentHumidity);
    void shutdown();
    float getTarget() const { return targetTemp; }
    uint8_t getHeaterPwm() const { return heaterPwm; }
    uint8_t getFanInPwm() const { return fanInPwm; }
    uint8_t getFanOutPwm() const { return fanOutPwm; }

private:
    uint8_t heaterPin, fanInPin, fanOutPin;

    float targetTemp = 60.0;
    float maxError = 20.0;

    float maxSafeTemp = 90.0;   // NEW: ngưỡng bảo vệ
    bool overheat = false;      // NEW: cờ báo lỗi

    uint8_t maxPower = 255;
    uint8_t fanBase = 50;
    float humidityThreshold = 50.0;
    float filteredTemp = 0;
    uint8_t heaterPwm = 0;
    uint8_t fanInPwm = 0;
    uint8_t fanOutPwm = 0;
};

#endif