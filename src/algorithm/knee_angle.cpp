#include "knee_angle.h"

// MPU6050 Registers
#define MPU6050_PWR_MGMT_1   0x6B
#define MPU6050_ACCEL_XOUT_H 0x3B
#define MPU6050_GYRO_YOUT_H  0x45

KneeAngleTracker::KneeAngleTracker(uint8_t thighAddr, uint8_t calfAddr) 
    : addrT(thighAddr), addrC(calfAddr), currentPhase(0) {}

bool KneeAngleTracker::initMPU(uint8_t addr) {
    Wire.beginTransmission(addr);
    Wire.write(MPU6050_PWR_MGMT_1);
    Wire.write(0); // Wake up MPU
    if (Wire.endTransmission() != 0) return false;
    
    // Set some basic settings if needed
    return true;
}

void KneeAngleTracker::readMPU(uint8_t addr, int16_t &ax, int16_t &az, int16_t &gy) {
    Wire.beginTransmission(addr);
    Wire.write(MPU6050_ACCEL_XOUT_H);
    Wire.endTransmission(false);
    Wire.requestFrom(addr, (uint8_t)14); // Read all 14 bytes (Acc, Temp, Gyro)
    
    if (Wire.available() >= 14) {
        ax = Wire.read() << 8 | Wire.read();
        Wire.read(); Wire.read(); // Skip Ay
        az = Wire.read() << 8 | Wire.read();
        
        Wire.read(); Wire.read(); // Skip Temp
        
        Wire.read(); Wire.read(); // Skip Gx
        gy = Wire.read() << 8 | Wire.read();
        Wire.read(); Wire.read(); // Skip Gz
    }
}

bool KneeAngleTracker::begin() {
    Serial.println("\n--- Manual I2C Scanner & Init ---");
    
    // Scan I2C Bus
    byte error, address;
    int nDevices = 0;
    for(address = 1; address < 127; address++ ) {
        Wire.beginTransmission(address);
        error = Wire.endTransmission();
        if (error == 0) {
            Serial.printf("I2C device found at address 0x%02X\n", address);
            nDevices++;
        }
    }
    if (nDevices == 0) Serial.println("No I2C devices found\n");

    bool okT = initMPU(addrT);
    Serial.printf("Thigh Init (0x%02X): %s\n", addrT, okT ? "OK" : "FAILED");
    
    bool okC = initMPU(addrC);
    Serial.printf("Calf Init (0x%02X): %s\n", addrC, okC ? "OK" : "FAILED");

    lastUpdate = millis();
    return okT && okC;
}

void KneeAngleTracker::setMode(ExerciseMode mode) {
    currentMode = mode;
    resetReps();
    currentPhase = 0;
}

void KneeAngleTracker::update() {
    unsigned long now = millis();
    float dt = (now - lastUpdate) / 1000.0;
    if (dt <= 0) return;
    lastUpdate = now;

    int16_t ax, az, gy;

    // Thigh
    readMPU(addrT, ax, az, gy);
    float thighAccelPitch = atan2((float)az, (float)ax) * 180.0 / PI;
    float thighGyroRate = (float)gy / 131.0;
    thighPitch = alpha * (thighPitch + thighGyroRate * dt) + (1.0 - alpha) * thighAccelPitch;

    // Calf
    readMPU(addrC, ax, az, gy);
    float calfAccelPitch = atan2((float)az, (float)ax) * 180.0 / PI;
    float calfGyroRate = (float)gy / 131.0;
    calfPitch = alpha * (calfPitch + calfGyroRate * dt) + (1.0 - alpha) * calfAccelPitch;

    kneeAngle = 180.0 - abs(calfPitch - thighPitch);

    if (currentMode == MODE_SIT_STAND) processSTS();
    else processWalking();
}

void KneeAngleTracker::processSTS() {
    // Phase logic (kept same as before)
    switch (currentPhase) {
        case 0: if (kneeAngle < 70.0) currentPhase = 1; break;
        case 1: 
            if (kneeAngle < 30.0) currentPhase = 2;
            if (kneeAngle > 80.0) currentPhase = 0;
            break;
        case 2: if (kneeAngle < 15.0) currentPhase = 3; break;
        case 3:
            if (kneeAngle > 80.0) {
                repCount++; repFlag = true; currentPhase = 0;
            }
            break;
    }
}

void KneeAngleTracker::processWalking() {
    switch (currentPhase) {
        case 0: if (kneeAngle > 30.0) currentPhase = 1; break;
        case 1:
            if (kneeAngle > 50.0) currentPhase = 2;
            if (kneeAngle < 20.0) currentPhase = 0;
            break;
        case 2: if (kneeAngle < 40.0) currentPhase = 3; break;
        case 3:
            if (kneeAngle < 20.0) {
                repCount++; repFlag = true; currentPhase = 0;
            }
            break;
    }
}

const char* KneeAngleTracker::getPhaseName() const {
    if (currentMode == MODE_SIT_STAND) {
        const char* p[] = {"SITTING", "LIFT-OFF", "RISING", "STANDING"};
        return p[currentPhase];
    } else {
        const char* p[] = {"STANCE", "PUSH-OFF", "SWING", "HEEL-STRK"};
        return p[currentPhase];
    }
    return "UNKNOWN";
}
