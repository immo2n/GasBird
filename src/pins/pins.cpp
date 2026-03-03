#include "pins.h"
#include "../display/oled.h"

void PinActions::resetSystem(Preferences &prefs)
{
    display.clearDisplay();
    display.setTextSize(2);
    String title = "GasBird";

    int16_t x1, y1;
    uint16_t w, h;

    display.getTextBounds(title, 0, 0, &x1, &y1, &w, &h);

    int centerX = (128 - w) / 2;
    int centerY = (64 - h) / 2;

    display.setCursor(centerX, centerY);
    display.print(title);

    display.setTextSize(1);

    String subtitle = "resetting...";

    display.getTextBounds(subtitle, 0, 0, &x1, &y1, &w, &h);

    int bottomX = (128 - w) / 2;
    int bottomY = 64 - h - 2;

    display.setCursor(bottomX, bottomY);
    display.print(subtitle);

    display.display();

    delay(1000);

    prefs.clear();

    delay(1000);
    ESP.restart();
}