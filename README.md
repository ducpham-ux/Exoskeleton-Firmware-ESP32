# Knee Rehabilitation Exoskeleton (ESP32-C3)

A professional IoT-based rehabilitation system designed for stroke patients to monitor, analyze, and count repetitions (reps) of knee flexion and extension exercises.

## 🚀 Key Features

- **Phased Biomechanical Tracking**: Implements 4-phase state machines for Sit-to-Stand (STS) and Walking based on clinical gait cycle analysis.
- **Advanced HMI**: Hierarchical menu system on an NFP1315 OLED with [UP], [DOWN], and [SELECT] navigation.
- **Workout Modes**:
  - **Sit-to-Stand**: Tracks SITTING, LIFT-OFF, RISING, and STANDING phases.
  - **Walking**: Tracks STANCE, PUSH-OFF, SWING, and HEEL-STRIKE phases.
- **Session Management**: Supports timed workouts (3 min, 5 min) and "Free Time" mode with an ending "Session Summary" scene.
- **Strict I2C Mapping**: Optimized for ESP32-C3 with dedicated GPIO 8 (SDA) and GPIO 9 (SCL) initialization.

## 🛠 Hardware Configuration

| Component | Pin / Address | ESP32-C3 GPIO |
| :--- | :--- | :--- |
| **I2C SDA** | - | **GPIO 8** |
| **I2C SCL** | - | **GPIO 9** |
| MPU6050 #1 (Thigh) | 0x68 (AD0 -> GND) | Shared I2C |
| MPU6050 #2 (Calf) | 0x69 (AD0 -> 3.3V) | Shared I2C |
| OLED Display | 0x3C | Shared I2C |
| UP Button | SIG | GPIO 1 |
| DOWN Button | SIG | GPIO 2 |
| SELECT Button | SIG | GPIO 3 (Supports Double-Click) |
| Status LED | Anode | GPIO 10 |

## 🧬 Algorithm & Logic

### Sit-to-Stand (STS)
- **Neutral (Sitting)**: Angle > 80°
- **Extension (Standing)**: Angle < 15°
- **Rep Logic**: Transitions from Sitting → Standing → Sitting.

### Walking (Stride)
- **Stance Phase**: Angle < 20°
- **Swing Phase**: Angle > 50°
- **Rep Logic**: Transitions from Stance → Swing → Stance (one full stride).

## 💻 Firmware Architecture

The code is modularized into:
- `src/algorithm/`: Biomechanical state machines and Complementary Filtering.
- `src/display/`: Menu rendering and workout HUD management.
- `src/hmi/`: Non-blocking button handling (debouncing, double-click).
- `src/main.cpp`: Central UI state machine and session timers.

## 🚦 Getting Started

1. **Hardware Setup**: Wire components according to the `wiring_map.md`.
2. **Library Installation**: Ensure the following libraries are installed via PlatformIO:
   - `Adafruit MPU6050`
   - `Adafruit SSD1306`
   - `Adafruit GFX Library`
   - `Adafruit Unified Sensor`
3. **Build & Upload**:
   ```bash
   pio run -t upload
   ```

## 📝 Ending Scene & Summary
At the end of every exercise, the system displays a summary screen showing:
- **Total Reps Counted**
- **Total Time Consumed**
- **Option to return to the Main Menu**

---
*Developed for clinical rehabilitation and gait analysis.*
