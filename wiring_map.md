# Wiring Map: Knee Rehab Exoskeleton (ESP32-C3)

| Peripheral Device | Pin Name | ESP32-C3 GPIO | Notes |
| :--- | :--- | :--- | :--- |
| **I2C Shared Bus** | **SDA** | **GPIO 8** | All devices (MPUs, OLED) |
| **I2C Shared Bus** | **SCL** | **GPIO 9** | All devices (MPUs, OLED) |
| MPU6050 #1 (Thigh) | AD0 | GND | Address: 0x68 |
| MPU6050 #2 (Calf) | AD0 | 3.3V | Address: 0x69 |
| SSD1306 OLED | - | - | Address: 0x3C |
| Mode Button | SIG | GPIO 1 | Pull-up enabled |
| Start/Stop Button | SIG | GPIO 2 | Pull-up enabled |
| Power Button | SIG | GPIO 3 | Pull-up enabled |
| Status LED | Anode | GPIO 10 | Via 220 Ohm resistor |
| VCC (All) | VCC | 3.3V | |
| GND (All) | GND | GND | |

## Critical Note:
The I2C pins **GPIO 8 (SDA)** and **GPIO 9 (SCL)** must be explicitly initialized in the firmware using `Wire.begin(8, 9)`.
