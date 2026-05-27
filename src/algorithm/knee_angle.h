#ifndef KNEE_ANGLE_H
#define KNEE_ANGLE_H

#include <Arduino.h>
#include <Wire.h>

enum ExerciseMode {
    MODE_SIT_STAND,
    MODE_WALKING
};

class KneeAngleTracker {
public:
    KneeAngleTracker(uint8_t thighAddr = 0x68, uint8_t calfAddr = 0x69);
    
    bool begin();
    void update();
    void setMode(ExerciseMode mode);
    
    float getKneeAngle() const { return kneeAngle; }
    int getRepCount() const { return repCount; }
    void resetReps() { repCount = 0; }
    bool hasNewRep() { bool r = repFlag; repFlag = false; return r; }

    const char* getPhaseName() const;

private:
    uint8_t addrT, addrC;

    float thighPitch = 0, calfPitch = 0;
    float kneeAngle = 0;
    int repCount = 0;
    bool repFlag = false;
    ExerciseMode currentMode = MODE_SIT_STAND;

    unsigned long lastUpdate = 0;
    const float alpha = 0.98;

    // Phased State Machine
    int currentPhase = 0;

    // Manual I2C Helpers
    bool initMPU(uint8_t addr);
    void readMPU(uint8_t addr, int16_t &ax, int16_t &az, int16_t &gy);

    void processSTS();
    void processWalking();
};

#endif
