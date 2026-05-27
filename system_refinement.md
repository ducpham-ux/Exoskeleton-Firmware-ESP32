# System Refinement: Advanced HMI & Biomechanical Algorithms

## 1. Hierarchical HMI System
The project now features a state-machine driven UI on the NFP1315 OLED:
- **Navigation:** UP/DOWN buttons cycle through options; SELECT confirms.
- **Dynamic Feedback:** A double-click on SELECT acts as an "Emergency Stop" or session termination, providing immediate access to the workout summary.
- **Visuals:** The UI clearly distinguishes between setup (menus) and active phases (real-time data).

## 2. Biomechanical Algorithm Refinement

### A. Sit-to-Stand (STS) Mode
Refined to track the four phases of rising from a chair:
- **Thresholds:** Sitting (>80°) and Standing (<15°).
- **Sequence:** A full rep requires transitioning from a seated position to full upright extension and returning to seated. This ensures the patient completes the full eccentric and concentric phases of the movement.

### B. Walking Mode (Gait Cycle)
A simplified 1-DOF gait tracker:
- **Stance Phase (<25°):** The leg is straight and load-bearing.
- **Swing Phase (>50°):** The leg flexes to clear the ground.
- **Detection Logic:** A "Rep" (Stride) is counted when the system detects a transition from Stance -> Swing -> Stance. This effectively tracks the heel-strike to heel-strike cycle of the instrumented leg.

## 3. Timer & Session Management
- **Interrupts:** The workout loop checks the `millis()` based timer against the selected duration (3m, 5m). 
- **Auto-Termination:** If the countdown reaches zero, the session automatically transitions to the `UI_SUMMARY` state, preserving the final rep count.
- **Free Time:** In this mode, the timer counts up indefinitely until the user manually stops via a double-click.

## 4. Hardware Feedback
The status LED is now tied to the algorithm's `repFlag`. Every successful rep trigger activates a 200ms non-blocking blink, providing tactile/visual confirmation to the patient without interrupting the high-frequency IMU sampling loop (approx. 50Hz).
