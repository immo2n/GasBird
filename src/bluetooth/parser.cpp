#include "parser.h"

String commandResult = "";

bool BTParser::availableCommand(BluetoothSerial &bt)
{
    while (bt.available())
    {
        char c = bt.read();

        if (c == '\r')
            continue;

        if (c == '\n')
        {
            buffer[index] = '\0';
            commandResult = String(buffer);
            index = 0;
            return true;
        }

        if (index < BT_BUFFER_SIZE - 1)
        {
            buffer[index++] = c;
        }
        else
        {
            index = 0;
        }
    }

    return false;
}

String BTParser::getCommand()
{
    return commandResult;
}