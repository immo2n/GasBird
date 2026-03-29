#ifndef UI_H
#define UI_H

#include <Arduino.h>

class UI {
public:
    static void drawStatusBar(bool bluetoothEnabled = false, bool wifiEnabled = false, int batteryPercentage = 0);
    static void drawGASvalue(String value);
    static void drawUnit();
    static void drawCloudLastSynced(long miliSeconds);
    static void drawBottomMessage(String message);
    static void drawBootScreen();
    static void drawOtaScreen(int progress, const char *status);
};

#endif