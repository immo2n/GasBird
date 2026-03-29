#include "ui.h"
#include "../oled.h"
#include "../driver/icons.h"

void UI::drawStatusBar(bool bluetoothEnabled, bool wifiEnabled, int batteryPercentage)
{
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print("GasBird");

    const uint8_t *icon;
    if (batteryPercentage < 10)
        icon = bat0;
    else if (batteryPercentage < 30)
        icon = bat25;
    else if (batteryPercentage < 60)
        icon = bat50;
    else if (batteryPercentage < 80)
        icon = bat75;
    else
        icon = bat100;

    display.drawBitmap(50, 0, icon, 16, 16, WHITE);

    display.setCursor(65, 4);
    display.print(batteryPercentage);
    display.print("%");

    if (bluetoothEnabled)
        display.drawBitmap(90, 0, bluetoothIcon, 16, 16, WHITE);
    if (wifiEnabled)
        display.drawBitmap(110, 0, wifiIcon, 16, 16, WHITE);
    display.drawFastHLine(0, 11, 45, WHITE);
}

void UI::drawGASvalue(String value)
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
    display.print("ADC");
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

void UI::drawOtaScreen(int progress, const char *status) {
    display.clearDisplay();

    // Title
    display.setTextSize(2);
    const char *title = "OTA Update";
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(title, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((128 - w) / 2, 0);
    display.print(title);

    // Progress bar (x=4, y=22, width=120, height=10)
    display.drawRect(4, 22, 120, 10, WHITE);
    int fill = (int)((progress / 100.0f) * 116);
    if (fill > 0)
        display.fillRect(6, 24, fill, 6, WHITE);

    // Percentage
    display.setTextSize(1);
    String pct = String(progress) + "%";
    display.getTextBounds(pct, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((128 - w) / 2, 34);
    display.print(pct);

    // Status
    display.getTextBounds(status, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((128 - w) / 2, 52);
    display.print(status);

    display.display();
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