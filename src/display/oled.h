#ifndef DISPLAY_H
#define DISPLAY_H

#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

extern Adafruit_SSD1306 display;

bool initDisplay();
void clearDisplay();
void updateDisplay();

void setTextSize(uint8_t size);
void setCursor(uint8_t x, uint8_t y);
void printText(const char *text);

#endif