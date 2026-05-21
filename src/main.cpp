#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_SSD1306.h>
#include <LittleFS.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1 // Reset pin # (or -1 if sharing Arduino reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

Adafruit_MPU6050 mpu_thigh;
Adafruit_MPU6050 mpu_calf;

// Pin Definitions
const int PIN_SDA = 6;
const int PIN_SCL = 7;
const int PIN_BUZZER = 18;
const int PIN_LED = 19;
const int PIN_BTN_UP = 1;
const int PIN_BTN_DOWN = 2;
const int PIN_BTN_SELECT = 3;

// I2C Addresses
const uint8_t ADDR_MPU_THIGH = 0x68;
const uint8_t ADDR_MPU_CALF = 0x69;
const uint8_t ADDR_OLED = 0x3C;

// UI States
enum AppState {
    STATE_SELECT_EXERCISE,
    STATE_SELECT_TARGET_TYPE,
    STATE_SELECT_TARGET_VALUE,
    STATE_ACTIVE_EXERCISE,
    STATE_ERROR
};
AppState currentState = STATE_SELECT_EXERCISE;

enum ExerciseType {
    EXERCISE_SIT_STAND,
    EXERCISE_WALKING
};
ExerciseType selectedExercise = EXERCISE_SIT_STAND;

enum TargetType {
    TARGET_REPS,
    TARGET_TIME
};
TargetType selectedTargetType = TARGET_REPS;

int targetValue = 0; // Reps or minutes
int targetOptionsIndex = 0;

// Exercise Tracking
int currentReps = 0;
unsigned long sessionStartTime = 0;
bool isExercising = false;
unsigned long sessionID = 0;

float maxFlexionAngle = 0.0;
float minExtensionAngle = 180.0;

// Rep Counting state machine
bool repInFlexion = false;

// Button state
struct ButtonState {
    int pin;
    bool state;
    bool lastState;
    unsigned long lastDebounceTime;
    bool pressed;
};
ButtonState btnUp = {PIN_BTN_UP, true, true, 0, false};
ButtonState btnDown = {PIN_BTN_DOWN, true, true, 0, false};
ButtonState btnSelect = {PIN_BTN_SELECT, true, true, 0, false};

const unsigned long DEBOUNCE_DELAY = 50;

// Complementary filter variables
float thighAngle = 0, calfAngle = 0;
unsigned long lastSensorTime = 0;
const float ALPHA = 0.98;

void readButton(ButtonState &btn) {
    bool reading = digitalRead(btn.pin);
    if (reading != btn.lastState) {
        btn.lastDebounceTime = millis();
    }
    if ((millis() - btn.lastDebounceTime) > DEBOUNCE_DELAY) {
        if (reading != btn.state) {
            btn.state = reading;
            if (btn.state == LOW) { // Pull-up active low
                btn.pressed = true;
            }
        }
    }
    btn.lastState = reading;
}

void setupHardware() {
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);
    
    pinMode(PIN_BTN_UP, INPUT_PULLUP);
    pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
    pinMode(PIN_BTN_SELECT, INPUT_PULLUP);

    Wire.begin(PIN_SDA, PIN_SCL);
}

bool setupI2C() {
    bool success = true;
    if(!display.begin(SSD1306_SWITCHCAPVCC, ADDR_OLED)) {
        Serial.println("SSD1306 allocation failed");
        success = false;
    }
    
    if (!mpu_thigh.begin(ADDR_MPU_THIGH)) {
        Serial.println("Failed to find MPU6050 (Thigh)");
        success = false;
    }
    
    if (!mpu_calf.begin(ADDR_MPU_CALF)) {
        Serial.println("Failed to find MPU6050 (Calf)");
        success = false;
    }

    if (success) {
        mpu_thigh.setAccelerometerRange(MPU6050_RANGE_4_G);
        mpu_thigh.setGyroRange(MPU6050_RANGE_500_DEG);
        mpu_thigh.setFilterBandwidth(MPU6050_BAND_21_HZ);

        mpu_calf.setAccelerometerRange(MPU6050_RANGE_4_G);
        mpu_calf.setGyroRange(MPU6050_RANGE_500_DEG);
        mpu_calf.setFilterBandwidth(MPU6050_BAND_21_HZ);
    }
    return success;
}

void saveSessionData() {
    File file = LittleFS.open("/session_log.txt", FILE_APPEND);
    if (!file) {
        Serial.println("Failed to open file for appending");
        return;
    }
    unsigned long timestamp = millis() / 1000;
    file.printf("[%lu][%lu][%d][%.2f][%.2f]\n", sessionID, timestamp, currentReps, maxFlexionAngle, minExtensionAngle);
    file.close();
}

unsigned long beepStartTime = 0;
bool isBeeping = false;

void triggerRepFeedback() {
    digitalWrite(PIN_BUZZER, HIGH);
    digitalWrite(PIN_LED, HIGH);
    beepStartTime = millis();
    isBeeping = true;
}

void processFeedback() {
    if (isBeeping && (millis() - beepStartTime > 150)) {
        digitalWrite(PIN_BUZZER, LOW);
        digitalWrite(PIN_LED, LOW);
        isBeeping = false;
    }
}

void calculateAngles() {
    sensors_event_t a_t, g_t, temp_t;
    mpu_thigh.getEvent(&a_t, &g_t, &temp_t);
    
    sensors_event_t a_c, g_c, temp_c;
    mpu_calf.getEvent(&a_c, &g_c, &temp_c);

    unsigned long currentTime = millis();
    float dt = (currentTime - lastSensorTime) / 1000.0;
    if (lastSensorTime == 0) dt = 0;
    lastSensorTime = currentTime;

    // Pitch calculation from accelerometer (assuming rotation around Y axis)
    float accPitchThigh = atan2(-a_t.acceleration.x, sqrt(a_t.acceleration.y * a_t.acceleration.y + a_t.acceleration.z * a_t.acceleration.z)) * 180.0 / PI;
    float accPitchCalf = atan2(-a_c.acceleration.x, sqrt(a_c.acceleration.y * a_c.acceleration.y + a_c.acceleration.z * a_c.acceleration.z)) * 180.0 / PI;

    // Complementary filter
    thighAngle = ALPHA * (thighAngle + g_t.gyro.y * dt) + (1.0 - ALPHA) * accPitchThigh;
    calfAngle = ALPHA * (calfAngle + g_c.gyro.y * dt) + (1.0 - ALPHA) * accPitchCalf;
}

void processRepCounting() {
    float kneeAngle = abs(thighAngle - calfAngle);

    if (kneeAngle > maxFlexionAngle) maxFlexionAngle = kneeAngle;
    if (kneeAngle < minExtensionAngle) minExtensionAngle = kneeAngle;

    float thresholdFlexion = (selectedExercise == EXERCISE_SIT_STAND) ? 70.0 : 40.0;
    float thresholdExtension = 15.0;

    if (!repInFlexion && kneeAngle > thresholdFlexion) {
        repInFlexion = true;
    } else if (repInFlexion && kneeAngle < thresholdExtension) {
        repInFlexion = false;
        currentReps++;
        triggerRepFeedback();
        saveSessionData();
        
        // Reset max/min for next rep
        maxFlexionAngle = 0.0;
        minExtensionAngle = 180.0;
    }
}

void endSession() {
    isExercising = false;
    saveSessionData(); // Log the final state even if no rep occurred just before cancel
    currentState = STATE_SELECT_EXERCISE;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.print("Session Saved!");
    display.display();
    unsigned long endMsgTime = millis();
    while (millis() - endMsgTime < 2000) { yield(); }
}

void setup() {
    Serial.begin(115200);
    delay(1000); // Wait for serial monitor
    Serial.println("\n--- Exoskeleton Booting ---");

    setupHardware();
    
    // 1. Initialize I2C and Display FIRST
    Serial.println("Initializing I2C...");
    // Wire.begin(PIN_SDA, PIN_SCL) was called in setupHardware()
    
    // I2C Scanner for debugging
    Serial.println("Scanning I2C bus...");
    for (uint8_t address = 1; address < 127; address++) {
        Wire.beginTransmission(address);
        if (Wire.endTransmission() == 0) {
            Serial.printf("Found device at 0x%02X\n", address);
        }
    }

    if(!display.begin(SSD1306_SWITCHCAPVCC, ADDR_OLED)) {
        Serial.println("SSD1306 allocation failed");
        currentState = STATE_ERROR;
    } else {
        Serial.println("Display initialized.");
        display.clearDisplay();
        display.setTextColor(SSD1306_WHITE);
        display.setTextSize(1);
        display.setCursor(0,0);
        display.println("Exoskeleton C6");
        display.println("Initializing...");
        display.display();
    }

    // 2. Initialize MPU sensors
    String errorMsg = "";
    if (currentState != STATE_ERROR) {
        if (!mpu_thigh.begin(ADDR_MPU_THIGH)) {
            Serial.println("Failed to find MPU6050 (Thigh)");
            errorMsg += "MPU Thigh Fail\n";
            currentState = STATE_ERROR;
        }
        if (!mpu_calf.begin(ADDR_MPU_CALF)) {
            Serial.println("Failed to find MPU6050 (Calf)");
            errorMsg += "MPU Calf Fail\n";
            currentState = STATE_ERROR;
        }

        if (currentState != STATE_ERROR) {
            Serial.println("MPU sensors initialized.");
            mpu_thigh.setAccelerometerRange(MPU6050_RANGE_4_G);
            mpu_thigh.setGyroRange(MPU6050_RANGE_500_DEG);
            mpu_thigh.setFilterBandwidth(MPU6050_BAND_21_HZ);
            mpu_calf.setAccelerometerRange(MPU6050_RANGE_4_G);
            mpu_calf.setGyroRange(MPU6050_RANGE_500_DEG);
            mpu_calf.setFilterBandwidth(MPU6050_BAND_21_HZ);
        }
    } else {
        errorMsg = "OLED Fail";
    }

    // 3. Initialize LittleFS
    Serial.println("Initializing LittleFS...");
    if(!LittleFS.begin(true)){
        Serial.println("LittleFS Mount Failed");
        if (currentState != STATE_ERROR) {
            display.println("FS Error!");
            display.display();
        }
    } else {
        Serial.println("LittleFS initialized.");
    }
    
    if (currentState == STATE_ERROR) {
        Serial.println("Initialization failed! Entering Error State.");
        // Blink LED to indicate error physically
        while(true) {
            digitalWrite(PIN_LED, HIGH);
            delay(100);
            digitalWrite(PIN_LED, LOW);
            delay(100);
            
            // Show specific error on display if possible
            display.clearDisplay();
            display.setCursor(0,0);
            display.println("HW INIT ERROR:");
            display.println(errorMsg);
            display.println("\nCheck I2C Wiring");
            display.display();
        }
    } else {
        Serial.println("Boot complete.");
        // Blink LED once to indicate success
        digitalWrite(PIN_LED, HIGH);
        delay(500);
        digitalWrite(PIN_LED, LOW);
    }
}

const int repsOptions[] = {5, 10, 15, 20, 25, 30};
const int timeOptions[] = {5, 10, 15, 20, 25, 30, 35, 40, 45};

void loop() {
    readButton(btnUp);
    readButton(btnDown);
    readButton(btnSelect);
    
    processFeedback();

    if (currentState == STATE_ERROR) {
        display.clearDisplay();
        display.setCursor(0,0);
        display.print("HW Init Error!\nCheck I2C.");
        display.display();
        return; // Halt if hardware is not available
    }

    // Cancel Session
    if (currentState == STATE_ACTIVE_EXERCISE) {
        if (!btnUp.state && !btnDown.state) { // Pull-ups are active low, so !state means pressed
            // Both pressed
            endSession();
            // Clear button press states to prevent immediate jump in menu
            btnUp.pressed = false;
            btnDown.pressed = false;
            return;
        }
    }

    display.clearDisplay();
    display.setCursor(0,0);

    switch(currentState) {
        case STATE_SELECT_EXERCISE:
            display.println("Select Exercise:");
            if (selectedExercise == EXERCISE_SIT_STAND) display.println("> Sit and Stand");
            else display.println("  Sit and Stand");
            if (selectedExercise == EXERCISE_WALKING) display.println("> Walking");
            else display.println("  Walking");

            if (btnUp.pressed || btnDown.pressed) {
                selectedExercise = (selectedExercise == EXERCISE_SIT_STAND) ? EXERCISE_WALKING : EXERCISE_SIT_STAND;
            }
            if (btnSelect.pressed) {
                currentState = STATE_SELECT_TARGET_TYPE;
                targetOptionsIndex = 0;
            }
            break;

        case STATE_SELECT_TARGET_TYPE:
            display.println("Select Target:");
            if (selectedTargetType == TARGET_REPS) display.println("> By Reps");
            else display.println("  By Reps");
            if (selectedTargetType == TARGET_TIME) display.println("> By Time (min)");
            else display.println("  By Time (min)");

            if (btnUp.pressed || btnDown.pressed) {
                selectedTargetType = (selectedTargetType == TARGET_REPS) ? TARGET_TIME : TARGET_REPS;
            }
            if (btnSelect.pressed) {
                currentState = STATE_SELECT_TARGET_VALUE;
                targetOptionsIndex = 0;
            }
            break;
            
        case STATE_SELECT_TARGET_VALUE:
            display.println("Select Value:");
            if (selectedTargetType == TARGET_REPS) {
                targetValue = repsOptions[targetOptionsIndex];
                display.printf("> %d Reps\n", targetValue);
                if (btnUp.pressed) targetOptionsIndex = (targetOptionsIndex + 1) % 6;
                if (btnDown.pressed) targetOptionsIndex = (targetOptionsIndex + 5) % 6;
            } else {
                targetValue = timeOptions[targetOptionsIndex];
                display.printf("> %d Mins\n", targetValue);
                if (btnUp.pressed) targetOptionsIndex = (targetOptionsIndex + 1) % 9;
                if (btnDown.pressed) targetOptionsIndex = (targetOptionsIndex + 8) % 9;
            }

            if (btnSelect.pressed) {
                currentState = STATE_ACTIVE_EXERCISE;
                currentReps = 0;
                sessionID = millis();
                sessionStartTime = millis();
                isExercising = true;
                repInFlexion = false;
                maxFlexionAngle = 0.0;
                minExtensionAngle = 180.0;
                // Initialize sensor times for first reading
                lastSensorTime = millis(); 
            }
            break;

        case STATE_ACTIVE_EXERCISE:
            calculateAngles();
            processRepCounting();

            unsigned long elapsed = millis() - sessionStartTime;
            int mins = (elapsed / 60000);
            int secs = (elapsed / 1000) % 60;

            display.printf("Mode: %s\n", (selectedExercise == EXERCISE_SIT_STAND) ? "Sit/Stand" : "Walk");
            display.printf("Reps: %d\n", currentReps);
            display.printf("Time: %02d:%02d\n", mins, secs);
            
            float knee = abs(thighAngle - calfAngle);
            display.printf("Knee: %.1f deg\n", knee);

            if (selectedTargetType == TARGET_REPS && currentReps >= targetValue) {
                endSession();
            } else if (selectedTargetType == TARGET_TIME && mins >= targetValue) {
                endSession();
            }
            break;
    }

    display.display();

    // Consume button presses so they don't fire multiple times per logical press
    btnUp.pressed = false;
    btnDown.pressed = false;
    btnSelect.pressed = false;
}
