
#include <Arduino.h>
#include "ButtonHandler.h"

ButtonHandler::ButtonHandler(uint8_t pin) : pin(pin)
{
    pinMode(pin, INPUT_PULLUP);

    currentStableState = digitalRead(pin);
    lastStableState = currentStableState;
}

void ButtonHandler::update()
{
    bool reading = digitalRead(pin);
    unsigned long currentTime = millis();

    // Detect a change in the raw input.
    if (reading != currentStableState)
    {
        lastDebounceTime = currentTime;
        currentStableState = reading;
    }

    // Accept the new state after the debounce interval.
    if ((currentTime - lastDebounceTime) >= debounceDelay)
    {
        if (currentStableState != lastStableState)
        {
            lastStableState = currentStableState;

            if (lastStableState == LOW)
            {
                // Button pressed.
                pressStartTime = currentTime;
            }
            else
            {
                // Button released. Classify the completed press.
                unsigned long pressDuration = currentTime - pressStartTime;

                if (pressDuration < shortPressMax)
                {
                    shortPressReported = true;
                }
                else if (pressDuration < longPressMax)
                {
                    longPressReported = true;
                }
                else
                {
                    veryLongPressReported = true;
                }
            }
        }
    }
}

bool ButtonHandler::isPressed()
{
    return lastStableState == LOW;
}

bool ButtonHandler::wasShortPressed()
{
    if (shortPressReported)
    {
        shortPressReported = false;
        return true;
    }

    return false;
}

bool ButtonHandler::wasLongPressed()
{
    if (longPressReported)
    {
        longPressReported = false;
        return true;
    }

    return false;
}

bool ButtonHandler::wasVeryLongPressed()
{
    if (veryLongPressReported)
    {
        veryLongPressReported = false;
        return true;
    }

    return false;
}

void ButtonHandler::reset()
{
    shortPressReported = false;
    longPressReported = false;
    veryLongPressReported = false;
}
