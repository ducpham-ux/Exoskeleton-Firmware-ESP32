#include <Arduino.h>
#include <Wire.h>
#include "algorithm/knee_angle.h"
#include "hmi/hmi.h"
#include "display/display_manager.h"

// ESP32-C3 Pins (Strictly GPIO 8/9 for I2C)
#define PIN_SDA 8
#define PIN_SCL 9
#define PIN_BTN_UP 1
#define PIN_BTN_DOWN 2
#define PIN_BTN_SELECT 3
#define PIN_LED 10

// Objects
KneeAngleTracker tracker(0x68, 0x69);
HMI hmi(PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_SELECT, PIN_LED);
DisplayManager displayMan(0x3C);

// UI State Machine
enum UIState
{
    UI_MAIN_MENU,
    UI_TIME_SELECT,
    UI_ACTIVE_WORKOUT,
    UI_SUMMARY
};
UIState currentUI = UI_MAIN_MENU;

// Menu options
const char *exerciseOptions[] = {"1. Sit & Stand", "2. Walking"};
const char *timeOptions[] = {"3 Mins", "5 Mins", "Free Time", "<-- BACK"};
int selectedExerciseIdx = 0;
int selectedTimeIdx = 0;

// Workout data
unsigned long workoutStartTime = 0;
unsigned long workoutDurationMs = 0;
bool isFreeTime = false;
int finalReps = 0;
int finalMins = 0, finalSecs = 0;

void setup()
{
    Serial.begin(115200);

    // Initialize I2C with strict GPIO 8/9
    Wire.begin(PIN_SDA, PIN_SCL);

    hmi.begin();
    displayMan.begin();
    displayMan.showSplashScreen();

    if (!tracker.begin())
    {
        displayMan.showMessage("Sensor Init Error!");
        while (1)
        {
            hmi.setLED(true);
            delay(100);
            hmi.setLED(false);
            delay(100);
        }
    }
}

void loop()
{
    hmi.update();

    switch (currentUI)
    {
    case UI_MAIN_MENU:
        displayMan.drawMenu("CHOOSE PRACTICE", exerciseOptions, 2, selectedExerciseIdx);
        if (hmi.isUpPressed())
            selectedExerciseIdx = (selectedExerciseIdx + 1) % 2;
        if (hmi.isDownPressed())
            selectedExerciseIdx = (selectedExerciseIdx + 1) % 2;
        if (hmi.isSelectPressed())
        {
            currentUI = UI_TIME_SELECT;
            selectedTimeIdx = 0; // Reset time index when entering
        }
        break;

    case UI_TIME_SELECT:
        displayMan.drawMenu("SELECT DURATION", timeOptions, 4, selectedTimeIdx);
        if (hmi.isUpPressed())
            selectedTimeIdx = (selectedTimeIdx + 3) % 4;
        if (hmi.isDownPressed())
            selectedTimeIdx = (selectedTimeIdx + 1) % 4;

        if (hmi.isSelectPressed())
        {
            if (selectedTimeIdx == 3)
            { // BACK option
                currentUI = UI_MAIN_MENU;
            }
            else
            {
                // Initialize workout
                tracker.setMode(selectedExerciseIdx == 0 ? MODE_SIT_STAND : MODE_WALKING);
                isFreeTime = (selectedTimeIdx == 2);
                if (selectedTimeIdx == 0)
                    workoutDurationMs = 3UL * 60UL * 1000UL;
                else if (selectedTimeIdx == 1)
                    workoutDurationMs = 5UL * 60UL * 1000UL;
                else
                    workoutDurationMs = 0;

                workoutStartTime = millis();
                currentUI = UI_ACTIVE_WORKOUT;
            }
        }
        break;

    case UI_ACTIVE_WORKOUT:
    {
        tracker.update();
        if (tracker.hasNewRep())
            hmi.triggerFeedback();

        unsigned long elapsed = millis() - workoutStartTime;
        long remaining = workoutDurationMs - elapsed;

        int displayMins, displaySecs;
        if (isFreeTime)
        {
            displayMins = elapsed / 60000;
            displaySecs = (elapsed / 1000) % 60;
        }
        else
        {
            if (remaining <= 0)
            {
                remaining = 0;
                finalReps = tracker.getRepCount();
                finalMins = workoutDurationMs / 60000;
                finalSecs = 0;
                currentUI = UI_SUMMARY;
            }
            displayMins = remaining / 60000;
            displaySecs = (remaining / 1000) % 60;
        }

        displayMan.drawActiveWorkout(
            (selectedExerciseIdx == 0 ? "STS" : "WALK"),
            displayMins, displaySecs,
            tracker.getKneeAngle(),
            tracker.getRepCount());

        // Double click to force stop
        if (hmi.isSelectDoubleClicked())
        {
            finalReps = tracker.getRepCount();
            finalMins = elapsed / 60000;
            finalSecs = (elapsed / 1000) % 60;
            currentUI = UI_SUMMARY;
        }
        break;
    }

    case UI_SUMMARY:
        displayMan.drawSummary(finalReps, finalMins, finalSecs);
        if (hmi.isSelectPressed())
            currentUI = UI_MAIN_MENU;
        break;
    }

    delay(20);
}
