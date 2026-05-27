#include "hmi.h"

HMI::HMI(int pinUp, int pinDown, int pinSelect, int pinLed)
    : upPin(pinUp), downPin(pinDown), selectPin(pinSelect), ledPin(pinLed) {
    bUp = {upPin, HIGH, 0, 0, 0, &upPressed, nullptr};
    bDown = {downPin, HIGH, 0, 0, 0, &downPressed, nullptr};
    bSelect = {selectPin, HIGH, 0, 0, 0, &selectPressed, &selectDoubleClicked};
}

void HMI::begin() {
    pinMode(upPin, INPUT_PULLUP);
    pinMode(downPin, INPUT_PULLUP);
    pinMode(selectPin, INPUT_PULLUP);
    pinMode(ledPin, OUTPUT);
    digitalWrite(ledPin, LOW);
}

void HMI::handleButton(Button &b, bool supportDoubleClick) {
    bool reading = digitalRead(b.pin);
    unsigned long now = millis();

    if (reading != b.lastState) {
        b.lastDebounceTime = now;
    }

    if ((now - b.lastDebounceTime) > 50) { // Debounce
        if (reading == LOW && b.lastState == HIGH) { // Press
            if (supportDoubleClick) {
                if (now - b.lastClickTime < 400) { // Double click window
                    *(b.doubleClickedFlag) = true;
                    b.clickCount = 0;
                    b.lastClickTime = 0;
                } else {
                    b.clickCount = 1;
                    b.lastClickTime = now;
                }
            } else {
                *(b.pressedFlag) = true;
            }
        }
    }

    // Handle single click if time passed and no second click
    if (supportDoubleClick && b.clickCount == 1 && (now - b.lastClickTime > 400)) {
        *(b.pressedFlag) = true;
        b.clickCount = 0;
    }

    b.lastState = reading;
}

void HMI::update() {
    handleButton(bUp, false);
    handleButton(bDown, false);
    handleButton(bSelect, true);
    processLED();
}

void HMI::triggerFeedback() {
    digitalWrite(ledPin, HIGH);
    feedbackStartTime = millis();
    feedbackActive = true;
}

void HMI::processLED() {
    if (feedbackActive && (millis() - feedbackStartTime > 200)) {
        digitalWrite(ledPin, LOW);
        feedbackActive = false;
    }
}
