#ifndef TEXT_H
#define TEXT_H

#include <Arduino.h>

class Text {
public:
    static void text(const char* message, int x = 0, int y = 0, int size = 1);
    static void marquee(String message, int &offset, unsigned long &lastUpdate, int interval = 50);
};

#endif