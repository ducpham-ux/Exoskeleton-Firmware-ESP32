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

    // If the switch changed, due to noise or pressing
    if (reading != b.lastState) {
        b.lastDebounceTime = now;
    }

    if ((now - b.lastDebounceTime) > 30) { // 30ms stable window
        // if the button state has changed to a stable value
        static bool stableState[3] = {HIGH, HIGH, HIGH}; // Track stable state for each pin
        int idx = (b.pin == upPin) ? 0 : (b.pin == downPin ? 1 : 2);
        
        if (reading != stableState[idx]) {
            if (reading == LOW) { // Stable Press
                Serial.printf("Button Pin %d Pressed\n", b.pin);
                if (supportDoubleClick) {
                    if (now - b.lastClickTime < 400) {
                        *(b.doubleClickedFlag) = true;
                        Serial.printf("Button Pin %d Double Clicked\n", b.pin);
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
            stableState[idx] = reading;
        }
    }

    // Handle single click for double-click supported buttons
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

void HMI::blinkLED(int ms) {
    static unsigned long lastBlink = 0;
    static bool state = false;
    if (millis() - lastBlink > ms) {
        state = !state;
        digitalWrite(ledPin, state ? HIGH : LOW);
        lastBlink = millis();
    }
}
