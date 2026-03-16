#include "iot_sender.h"
#include <HTTPClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include "config.h"

String IoTSender::endpoint = "";
IoTSenderStatusCallback IoTSender::statusCallback = nullptr;

void IoTSender::setStatusCallback(IoTSenderStatusCallback cb)
{
    statusCallback = cb;
}

struct IoTSenderTaskParam
{
    String deviceTag;
};

void IoTSender::begin(const char *endpointUrl)
{
    endpoint = String(endpointUrl);
}

/*
 * Public API
 */
void IoTSender::sendFakeSensorDataNonBlocking(const char *deviceTag)
{
    if (WiFi.status() != WL_CONNECTED)
        return;

    if (endpoint.length() == 0)
        return;

    auto *param = new IoTSenderTaskParam();
    param->deviceTag = deviceTag;

    xTaskCreate(
        sendTask,
        "iot_sender_task",
        8192,
        param,
        1,
        nullptr);
}

/*
 * FreeRTOS Task Entry
 */
void IoTSender::sendTask(void *param)
{
    auto *taskParam = (IoTSenderTaskParam *)param;

    sendFakeSensorDataInternal(taskParam->deviceTag.c_str());

    delete taskParam;

    vTaskDelete(nullptr);
}

/*
 * Actual HTTP Sender
 */
bool IoTSender::sendFakeSensorDataInternal(const char *deviceTag)
{
    HTTPClient http;

    http.setTimeout(API_TIMEOUT);

    if (!http.begin(endpoint))
        return false;

    http.addHeader("Content-Type", "application/json");

    StaticJsonDocument<256> doc;

    doc["deviceId"] = deviceTag;
    doc["timestamp"] = "2024-01-01T00:00:00Z";

    JsonObject sensors = doc.createNestedObject("sensors");
    sensors["temperature"] = 24.5;
    sensors["humidity"] = 65.2;
    sensors["gasLevel"] = 42.3;
    sensors["pressure"] = 1012.1;

    JsonObject location = doc.createNestedObject("location");
    location["latitude"] = 0.0;
    location["longitude"] = 0.0;

    doc["batteryLevel"] = 90;
    doc["signalStrength"] = WiFi.RSSI();

    String payload;
    serializeJson(doc, payload);

    int httpCode = http.POST(payload);

    bool success = (httpCode >= 200 && httpCode < 300);

    if (statusCallback != nullptr)
    {
        statusCallback(success, httpCode);
    }

    Serial.println("IoT Sender HTTP Code: " + String(httpCode));

    if (httpCode >= 200 && httpCode < 300)
    {
        Serial.println(http.getString());
    }

    http.end();

    return true;
}