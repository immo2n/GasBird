#include "oled.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Arduino.h>

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

bool initDisplay()
{
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    {
        Serial.println(F("SSD1306 allocation failed"));
        return false;
    }
    display.clearDisplay();
    display.display();
    display.setTextColor(WHITE);
    return true;
}

void clearDisplay()
{
    display.clearDisplay();
}

void updateDisplay()
{
    display.display();
}

void setTextSize(uint8_t size)
{
    display.setTextSize(size);
}

void setCursor(uint8_t x, uint8_t y)
{
    display.setCursor(x, y);
}

void printText(const char *text)
{
    display.print(text);
}