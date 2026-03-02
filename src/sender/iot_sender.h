#ifndef IOT_SENDER_H
#define IOT_SENDER_H

#include <Arduino.h>

class IoTSender {
public:
    static void begin(const char* endpointUrl);
    static void sendFakeSensorData(const char* deviceTag);

private:
    static String endpoint;
};

#endif