#include "iot_sender.h"
#include <HTTPClient.h>
#include <WiFi.h>

String IoTSender::endpoint = "";

void IoTSender::begin(const char *endpointUrl)
{
    endpoint = String(endpointUrl);
}

void IoTSender::sendFakeSensorData(const char *deviceTag)
{
    if (WiFi.status() != WL_CONNECTED)
        return;
    if (endpoint.length() == 0)
        return;

    HTTPClient http;

    http.begin(endpoint);
    http.addHeader("Content-Type", "application/json");

    String payload = "{";
    payload += "\"deviceId\":\"";
    payload += String(deviceTag);
    payload += "\",";
    payload += "\"timestamp\":\"" + String(millis()) + "\",";
    payload += "\"sensors\":{";
    payload += "\"temperature\":24.5,";
    payload += "\"humidity\":65.2,";
    payload += "\"gasLevel\":42.3,";
    payload += "\"pressure\":1012.1";
    payload += "},";
    payload += "\"batteryLevel\":90,";
    payload += "\"signalStrength\":" + String(WiFi.RSSI());
    payload += "}";

    int httpCode = http.POST(payload);

    Serial.println("IoT Sender HTTP Code: " + String(httpCode));

    if (httpCode > 0)
    {
        Serial.println(http.getString());
    }

    http.end();
}