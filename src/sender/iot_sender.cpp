#include "iot_sender.h"
#include <HTTPClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include "config.h"

String IoTSender::endpoint = "";

void IoTSender::begin(const char *endpointUrl)
{
    endpoint = String(endpointUrl);
}

bool IoTSender::sendFakeSensorData(const char *deviceTag)
{
    if (WiFi.status() != WL_CONNECTED)
        return false;

    if (endpoint.length() == 0)
        return false;

    HTTPClient http;

    http.setTimeout(API_TIMEOUT);

    if (!http.begin(endpoint))
        return false;

    http.addHeader("Content-Type", "application/json");

    StaticJsonDocument<256> doc;

    // Device metadata
    doc["deviceId"] = deviceTag;
    doc["timestamp"] = "2024-01-01T00:00:00Z";

    // Sensors
    JsonObject sensors = doc.createNestedObject("sensors");
    sensors["temperature"] = 24.5;
    sensors["humidity"] = 65.2;
    sensors["gasLevel"] = 42.3;
    sensors["pressure"] = 1012.1;

    // Location placeholder (optional for now)
    JsonObject location = doc.createNestedObject("location");
    location["latitude"] = 0.0;
    location["longitude"] = 0.0;

    // Power and signal metrics
    doc["batteryLevel"] = 90;
    doc["signalStrength"] = WiFi.RSSI();

    String payload;
    serializeJson(doc, payload);

    int httpCode = http.POST(payload);

    Serial.println("IoT Sender HTTP Code: " + String(httpCode));

    bool success = false;

    if (httpCode >= 200 && httpCode < 300)
    {
        success = true;
        Serial.println(http.getString());
    }

    http.end();
    return success;
}