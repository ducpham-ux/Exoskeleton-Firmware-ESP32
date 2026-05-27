#ifndef KNEE_ANGLE_H
#define KNEE_ANGLE_H

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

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
    Adafruit_MPU6050 mpuThigh;
    Adafruit_MPU6050 mpuCalf;
    uint8_t addrT, addrC;

    float thighPitch = 0, calfPitch = 0;
    float kneeAngle = 0;
    int repCount = 0;
    bool repFlag = false;
    ExerciseMode currentMode = MODE_SIT_STAND;

    unsigned long lastUpdate = 0;
    const float alpha = 0.98;

    // Phased State Machine for Sit-to-Stand (STS)
    enum STSPhase {
        STS_PHASE_SITTING,      // Angle > 80
        STS_PHASE_LIFT_OFF,     // Angle decreasing, butt off chair
        STS_PHASE_EXTENSION,    // Angle reaching < 15
        STS_PHASE_STANDING      // Fully extended
    };

    // Phased State Machine for Walking
    enum WalkingPhase {
        WALK_PHASE_STANCE,      // Angle < 20 (Stable)
        WALK_PHASE_PUSH_OFF,    // Angle increasing (20 -> 40)
        WALK_PHASE_SWING,       // Angle > 50 (Peak flexion)
        WALK_PHASE_HEEL_STRIKE  // Angle returning to < 20
    };

    int currentPhase = 0; // Generic phase tracker for display

    float calculatePitch(sensors_event_t &a, sensors_event_t &g, float &prevPitch, float dt);
    void processSTS();
    void processWalking();
};

#endif
