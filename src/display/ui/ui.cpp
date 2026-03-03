#include "ui.h"
#include "../oled.h"
#include "../driver/icons.h"

void UI::drawStatusBar(bool bluetoothEnabled, bool wifiEnabled)
{
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print("GasBird - LPG");

    if (bluetoothEnabled)
        display.drawBitmap(90, 0, bluetoothIcon, 16, 16, WHITE);
    if (wifiEnabled)
        display.drawBitmap(110, 0, wifiIcon, 16, 16, WHITE);
    display.drawFastHLine(0, 11, 80, WHITE);
}

void UI::drawPPMvalue(String value)
{
    display.setTextSize(3);
    display.setCursor(5, 22);
    display.print(value);
}

void UI::drawUnit()
{
    display.drawBitmap(85, 20, airIcon, 16, 16, WHITE);
    display.setTextSize(1);
    display.setCursor(85, 40);
    display.print("PPM");
}

void UI::drawCloudLastSynced(long milliSeconds)
{
    int seconds = milliSeconds / 1000;

    display.setTextSize(1);
    display.setCursor(108, 25);

    if (seconds < 0)
    {
        display.print("---");
    }
    else if (seconds > 99)
    {
        display.print("99+");
    }
    else
    {
        display.print(seconds);
        display.print("S");
    }

    display.setCursor(108, 40);
    display.print("API");
}

void UI::drawBottomMessage(String message)
{
    display.drawFastHLine(0, 55, 128, WHITE);
    display.setTextSize(1);
    display.setCursor(0, 57);
    display.print(message);
}

void UI::drawBootScreen()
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

    String subtitle = "booting...";

    display.getTextBounds(subtitle, 0, 0, &x1, &y1, &w, &h);

    int bottomX = (128 - w) / 2;
    int bottomY = 64 - h - 2;

    display.setCursor(bottomX, bottomY);
    display.print(subtitle);

    display.display();
}