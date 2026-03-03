#include "text.h"
#include "../oled.h"

void Text::text(const char* message, int x, int y, int size) {
    display.setTextSize(size);
    display.setTextColor(WHITE);
    display.setCursor(x, y);
    display.print(message);
}

void Text::marquee(String message, int &offset, unsigned long &lastUpdate, int interval) {
    if (millis() - lastUpdate >= interval) {
        lastUpdate = millis();
        offset -= 2; 
        int textWidth = message.length() * 6;
        if (offset < -textWidth) {
            offset = 128;
        }
    }
    display.drawFastHLine(0, 55, 128, WHITE);
    display.setCursor(offset, 57);
    display.setTextSize(1);
    display.print(message);
}