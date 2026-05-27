# Conceptual Hardware Schematic: Knee Rehab Exoskeleton (ESP32-C3)

## 1. Block Diagram

```text
       +---------------------------------------+
       |             ESP32-C3 MCU              |
       |                                       |
       | [GPIO 5] SDA <---+------> MPU1 (Thigh)| (0x68)
       | [GPIO 6] SCL <---|------> MPU2 (Calf) | (0x69)
       |                  +------> OLED Display| (0x3C)
       |                                       |
       | [GPIO 1] <--- Mode Button (Pull-up)   |
       | [GPIO 2] <--- Start Button (Pull-up)  |
       | [GPIO 3] <--- Power Button (Pull-up)  |
       |                                       |
       | [GPIO 10] ---> Status LED (High-Vis)  |
       +---------------------------------------+
```

## 2. Component Interconnections

### I2C Bus Management
- **SDA (GPIO 5)** and **SCL (GPIO 6)** require 4.7kΩ pull-up resistors to 3.3V.
- **MPU6050 #1 (Thigh):** AD0 pin tied to **GND** (I2C Address: 0x68).
- **MPU6050 #2 (Calf):** AD0 pin tied to **3.3V** (I2C Address: 0x69).
- **OLED Display:** I2C Address: 0x3C.

### Human-Machine Interface (HMI)
- **Buttons:** Tactile switches connecting GPIO to GND. Internal pull-ups enabled in firmware.
- **LED:** Connected to GPIO 10 via a 220Ω current-limiting resistor to GND.

### Power Supply
- **LDO/Regulator:** 5V (USB) to 3.3V (MCU and Sensors).
- **Decoupling:** 0.1µF capacitors near each MPU6050 and the MCU VCC pins.
