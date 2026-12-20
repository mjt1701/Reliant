
#pragma once

#include <Arduino.h>

class ButtonHandler
{
public:
    ButtonHandler(uint8_t pin);

    void update();
    void reset();

    bool isPressed();

    bool wasShortPressed();
    bool wasLongPressed();
    bool wasVeryLongPressed();

private:
    uint8_t pin;

    static constexpr unsigned long debounceDelay = 50;
    static constexpr unsigned long shortPressMax = 1500;
    static constexpr unsigned long longPressMax = 4000;

    unsigned long lastDebounceTime = 0;
    unsigned long pressStartTime = 0;

    bool currentStableState = HIGH;
    bool lastStableState = HIGH;

    bool shortPressReported = false;
    bool longPressReported = false;
    bool veryLongPressReported = false;
};
