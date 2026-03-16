#ifndef BT_PARSER_H
#define BT_PARSER_H

#include <Arduino.h>
#include "BluetoothSerial.h"

#define BT_BUFFER_SIZE 256

/* Ring buffer parser for the incoming network stream via bluetooth 
* Non-blocking safety critical for the gasbird firmware
*/

class BTParser
{
private:
    char buffer[BT_BUFFER_SIZE];
    uint16_t index = 0;

public:
    bool availableCommand(BluetoothSerial &bt);
    String getCommand();
};

#endif