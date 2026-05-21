# ESP32-C6 Exoskeleton Firmware

Lower-limb rehabilitation exoskeleton firmware built for the ESP32-C6 microcontroller.
It uses two MPU6050 IMUs to track knee angles and count repetitions of rehabilitation exercises.

## Hardware Wiring & Schematic Connection

| Sub-Module / Component          | ESP32-C6 Pin | Notes                              |
| ------------------------------- | ------------ | ---------------------------------- |
| **Power System**                |              |                                    |
| 5V BMS / Step-down              | `5V / 3.3V`  | Step-down 5V to 3.3V for MCU logic |
| System Ground                   | `GND`        | Common ground for all components   |
| **Sensors & Display (I2C Bus)** |              |                                    |
| I2C SDA                         | `GPIO_6`     | Shared across both MPUs and OLED   |
| I2C SCL                         | `GPIO_7`     | Shared across both MPUs and OLED   |
| MPU6050 (Thigh)                 | `I2C 0x68`   | `AD0` connected to `GND`           |
| MPU6050 (Calf)                  | `I2C 0x69`   | `AD0` connected to `3.3V / VCC`    |
| NFP1315 OLED                    | `I2C 0x3C`   | SSD1306/SH1106 compatible driver   |
| **Actuators**                   |              |                                    |
| 3V Active Buzzer                | `GPIO_18`    | Active HIGH                        |
| LED Indicator                | `GPIO_19`    | Active HIGH                        |

## Troubleshooting (No Display)

If the OLED screen is completely black after uploading:
1. **Check Serial Monitor**: Open the serial monitor at 115200 baud. The firmware runs an I2C scanner on boot and will print "Found device at 0xXX". Ensure `0x3C`, `0x68`, and `0x69` are detected.
2. **Physical Indication**: If the onboard LED (GPIO 19) is blinking rapidly (100ms), it means a hardware initialization error occurred. Check the I2C bus wiring and pull-ups.
3. **Driver Compatibility**: If the scanner finds `0x3C` but the screen is still black/garbage, your NFP1315 might be using an **SH1106** controller instead of SSD1306. In this case, you may need to swap the `Adafruit_SSD1306` library for `Adafruit_SH110X`.
4. **I2C Pull-ups**: ESP32-C6 internal pull-ups are weak. Ensure your I2C bus has external 4.7k or 10k resistors if the modules don't provide them.

| **User Inputs**                 |              |                                    |
| BUTTON_UP                       | `GPIO_1`     | Internal Pull-up, Active LOW       |
| BUTTON_DOWN                     | `GPIO_2`     | Internal Pull-up, Active LOW       |
| BUTTON_SELECT                   | `GPIO_3`     | Internal Pull-up, Active LOW       |

## Session Logging (Data Persistence)

The firmware logs exercise session data to the ESP32's internal flash using the `LittleFS` filesystem. Data is appended to a plain-text file `/session_log.txt` during the session.

### Log Format Specification

Each repetition successful cycle appends a line to the log file in the following format:

```
[Session_ID][Timestamp_Seconds][Rep_Number][Max_Flexion_Angle][Min_Extension_Angle]
```

**Fields Description:**

- `Session_ID`: The system uptime in milliseconds when the session was started (unique per power cycle).
- `Timestamp_Seconds`: System uptime in seconds when the repetition was completed.
- `Rep_Number`: The sequential index of the repetition within the current session.
- `Max_Flexion_Angle`: The maximum knee angle (in degrees) achieved during the flexion phase of the repetition.
- `Min_Extension_Angle`: The minimum knee angle (in degrees) achieved when extending to finish the repetition.

## Getting Started (Bootstrapping)

To develop and flash this firmware, you need [PlatformIO](https://platformio.org/).
If you are starting from a fresh clone, run the provided setup scripts to automatically download the Espressif 32 toolchains and Adafruit libraries:

- **Windows:** Run `setup.bat`
- **Linux/Mac:** Run `setup.sh`

Build and upload via PlatformIO:

```bash
pio run -t upload
```
