#ifndef BAT_H
#define BAT_H

#include <Arduino.h>

class Battery {
public:
    static float percentage(int adcReading);
};

#endif