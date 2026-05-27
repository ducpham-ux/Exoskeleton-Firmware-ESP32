#ifndef HMI_H
#define HMI_H

#include <Arduino.h>

class HMI {
public:
    enum ButtonID { BTN_UP, BTN_DOWN, BTN_SELECT };

    HMI(int pinUp, int pinDown, int pinSelect, int pinLed);
    
    void begin();
    void update();
    
    bool isUpPressed() { bool p = upPressed; upPressed = false; return p; }
    bool isDownPressed() { bool p = downPressed; downPressed = false; return p; }
    bool isSelectPressed() { bool p = selectPressed; selectPressed = false; return p; }
    bool isSelectDoubleClicked() { bool p = selectDoubleClicked; selectDoubleClicked = false; return p; }
    
    void setLED(bool on) { digitalWrite(ledPin, on ? HIGH : LOW); }
    void triggerFeedback();
    void processLED();
    void blinkLED(int ms);

private:
    int upPin, downPin, selectPin, ledPin;
    bool upPressed = false;
    bool downPressed = false;
    bool selectPressed = false;
    bool selectDoubleClicked = false;
    
    struct Button {
        int pin;
        bool lastState;
        unsigned long lastDebounceTime;
        unsigned long lastClickTime;
        int clickCount;
        bool *pressedFlag;
        bool *doubleClickedFlag;
    };
    
    Button bUp, bDown, bSelect;
    void handleButton(Button &b, bool supportDoubleClick = false);

    unsigned long feedbackStartTime = 0;
    bool feedbackActive = false;
};

#endif
