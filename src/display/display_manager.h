#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Adafruit_SSD1306.h>

class DisplayManager {
public:
    DisplayManager(uint8_t addr = 0x3C);
    
    bool begin();
    void showSplashScreen();
    
    // Menu Rendering
    void drawMenu(const char* title, const char** options, int count, int selected);
    void drawActiveWorkout(const char* mode, int mins, int secs, float angle, int reps);
    void drawSummary(int reps, int mins, int secs);
    void showMessage(const char* msg);

private:
    Adafruit_SSD1306 display;
    uint8_t address;
};

#endif
