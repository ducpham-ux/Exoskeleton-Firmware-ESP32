#include "display_manager.h"
#include <Wire.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

DisplayManager::DisplayManager(uint8_t addr) 
    : display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET), address(addr) {}

bool DisplayManager::begin() {
    if(!display.begin(SSD1306_SWITCHCAPVCC, address)) return false;
    display.setTextColor(SSD1306_WHITE);
    return true;
}

void DisplayManager::showSplashScreen() {
    display.clearDisplay();
    display.setCursor(10, 20);
    display.setTextSize(1);
    display.println("EXO REHAB v3.0");
    display.println("Phased Tracking");
    display.display();
    delay(1500);
}

void DisplayManager::drawMenu(const char* title, const char** options, int count, int selected) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(1);
    display.println(title);
    display.println("---------------------");
    for (int i = 0; i < count; i++) {
        if (i == selected) display.print("> ");
        else display.print("  ");
        display.println(options[i]);
    }
    display.display();
}

void DisplayManager::drawActiveWorkout(const char* mode, int mins, int secs, float angle, int reps) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(1);
    display.print("M:"); display.print(mode);
    display.print(" "); display.printf("%02d:%02d", mins, secs);
    
    display.setCursor(0, 15);
    display.setTextSize(1);
    display.printf("Angle: %.1f", angle);
    
    display.setCursor(0, 30);
    display.setTextSize(2);
    display.printf("REPS: %d", reps);
    
    display.setCursor(0, 52);
    display.setTextSize(1);
    display.println("[SELECT] Double: STOP");
    
    display.display();
}

void DisplayManager::drawSummary(int reps, int mins, int secs) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(1);
    display.println("==== SESSION END ====");
    display.setTextSize(1);
    display.setCursor(0, 15);
    display.println("Great Job!");
    display.println("---------------------");
    display.setTextSize(1);
    display.printf("Total Reps: %d\n", reps);
    display.printf("Duration:   %02d:%02d\n", mins, secs);
    display.println("---------------------");
    display.println("\n[SELECT] Main Menu");
    display.display();
}

void DisplayManager::showMessage(const char* msg) {
    display.clearDisplay();
    display.setCursor(0, 20);
    display.setTextSize(1);
    display.println(msg);
    display.display();
}
