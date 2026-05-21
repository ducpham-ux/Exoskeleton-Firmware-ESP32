@echo off
REM setup.bat - Windows setup script for downloading toolchain and dependencies

echo Bootstrapping PlatformIO environment for ESP32-C6 Exoskeleton Firmware...

REM Check if pio is in PATH
where pio >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo PlatformIO CLI [pio] could not be found.
    echo Please install it via "pip install platformio" or use the VSCode extension.
    exit /b 1
)

echo Running PlatformIO environment setup...
REM Run build command to trigger toolchain and library downloads
pio run --environment esp32-c6 -t clean
pio pkg install

echo Setup Complete. Dependencies and Toolchains downloaded successfully.
