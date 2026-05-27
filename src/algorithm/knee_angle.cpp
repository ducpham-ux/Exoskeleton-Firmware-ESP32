#include "knee_angle.h"
#include <Arduino.h>

KneeAngleTracker::KneeAngleTracker(uint8_t thighAddr, uint8_t calfAddr) 
    : addrT(thighAddr), addrC(calfAddr), currentPhase(0) {}

bool KneeAngleTracker::begin() {
    if (!mpuThigh.begin(addrT) || !mpuCalf.begin(addrC)) return false;
    mpuThigh.setFilterBandwidth(MPU6050_BAND_21_HZ);
    mpuCalf.setFilterBandwidth(MPU6050_BAND_21_HZ);
    lastUpdate = millis();
    return true;
}

void KneeAngleTracker::setMode(ExerciseMode mode) {
    currentMode = mode;
    resetReps();
    currentPhase = 0; // Start at phase 0
}

float KneeAngleTracker::calculatePitch(sensors_event_t &a, sensors_event_t &g, float &prevPitch, float dt) {
    float accelPitch = atan2(a.acceleration.z, a.acceleration.x) * 180.0 / PI;
    float gyroRate = g.gyro.y * 180.0 / PI;
    prevPitch = alpha * (prevPitch + gyroRate * dt) + (1.0 - alpha) * accelPitch;
    return prevPitch;
}

void KneeAngleTracker::update() {
    unsigned long now = millis();
    float dt = (now - lastUpdate) / 1000.0;
    if (dt <= 0) return;
    lastUpdate = now;

    sensors_event_t aT, gT, tempT, aC, gC, tempC;
    mpuThigh.getEvent(&aT, &gT, &tempT);
    mpuCalf.getEvent(&aC, &gC, &tempC);

    thighPitch = calculatePitch(aT, gT, thighPitch, dt);
    calfPitch = calculatePitch(aC, gC, calfPitch, dt);

    // Differential angle (180 straight, 0 flexed)
    kneeAngle = 180.0 - abs(calfPitch - thighPitch);

    if (currentMode == MODE_SIT_STAND) processSTS();
    else processWalking();
}

void KneeAngleTracker::processSTS() {
    // 4-Phase STS Logic
    switch (currentPhase) {
        case STS_PHASE_SITTING:
            if (kneeAngle < 70.0) currentPhase = STS_PHASE_LIFT_OFF;
            break;
        case STS_PHASE_LIFT_OFF:
            if (kneeAngle < 30.0) currentPhase = STS_PHASE_EXTENSION;
            if (kneeAngle > 80.0) currentPhase = STS_PHASE_SITTING; // Back to sitting
            break;
        case STS_PHASE_EXTENSION:
            if (kneeAngle < 15.0) currentPhase = STS_PHASE_STANDING;
            break;
        case STS_PHASE_STANDING:
            if (kneeAngle > 80.0) {
                repCount++;
                repFlag = true;
                currentPhase = STS_PHASE_SITTING;
            }
            break;
    }
}

void KneeAngleTracker::processWalking() {
    // 4-Phase Walking Logic (similar structure to STS)
    switch (currentPhase) {
        case WALK_PHASE_STANCE:
            if (kneeAngle > 30.0) currentPhase = WALK_PHASE_PUSH_OFF;
            break;
        case WALK_PHASE_PUSH_OFF:
            if (kneeAngle > 50.0) currentPhase = WALK_PHASE_SWING;
            if (kneeAngle < 20.0) currentPhase = WALK_PHASE_STANCE; // Back to stance
            break;
        case WALK_PHASE_SWING:
            if (kneeAngle < 40.0) currentPhase = WALK_PHASE_HEEL_STRIKE;
            break;
        case WALK_PHASE_HEEL_STRIKE:
            if (kneeAngle < 20.0) {
                repCount++;
                repFlag = true;
                currentPhase = WALK_PHASE_STANCE;
            }
            break;
    }
}

const char* KneeAngleTracker::getPhaseName() const {
    if (currentMode == MODE_SIT_STAND) {
        switch (currentPhase) {
            case STS_PHASE_SITTING: return "SITTING";
            case STS_PHASE_LIFT_OFF: return "LIFT-OFF";
            case STS_PHASE_EXTENSION: return "RISING";
            case STS_PHASE_STANDING: return "STANDING";
        }
    } else {
        switch (currentPhase) {
            case WALK_PHASE_STANCE: return "STANCE";
            case WALK_PHASE_PUSH_OFF: return "PUSH-OFF";
            case WALK_PHASE_SWING: return "SWING";
            case WALK_PHASE_HEEL_STRIKE: return "HEEL-STRK";
        }
    }
    return "UNKNOWN";
}
