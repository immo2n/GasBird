#ifndef PINS_H
#define PINS_H

#include <Preferences.h>

class PinActions
{
public:
    static void resetSystem(Preferences &prefs);
    static void restartDevice();
    static void showTouchMessage(String msg);
};

#endif