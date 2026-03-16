#ifndef IOT_SENDER_H
#define IOT_SENDER_H

#include <Arduino.h>

typedef void (*IoTSenderStatusCallback)(bool success, int httpCode);

class IoTSender
{
public:
    static void begin(const char *endpointUrl);
    static void sendSensorDataNonBlocking(const char *deviceTag, int batteryPercent, bool bluetoothOn);
    static void setStatusCallback(IoTSenderStatusCallback cb);

private:
    static String endpoint;
    static IoTSenderStatusCallback statusCallback;

    static void sendTask(void *param);
    static bool sendSensorDataInternal(const char *deviceTag, int batteryPercent, bool bluetoothOn);
};

#endif