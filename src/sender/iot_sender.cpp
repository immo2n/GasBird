#include "iot_sender.h"
#include <HTTPClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include "config.h"
#include "sensor/sensor.h"

String IoTSender::endpoint = "";
IoTSenderStatusCallback IoTSender::statusCallback = nullptr;

void IoTSender::setStatusCallback(IoTSenderStatusCallback cb)
{
    statusCallback = cb;
}

struct IoTSenderTaskParam
{
    String deviceTag;
    int batteryPercent;
    bool bluetoothOn;
};

void IoTSender::begin(const char *endpointUrl)
{
    endpoint = String(endpointUrl);
}

/*
 * Public API
 */
void IoTSender::sendSensorDataNonBlocking(const char *deviceTag, int batteryPercent, bool bluetoothOn)
{
    if (WiFi.status() != WL_CONNECTED)
        return;

    if (endpoint.length() == 0)
        return;

    auto *param = new IoTSenderTaskParam();
    param->deviceTag = deviceTag;
    param->batteryPercent = batteryPercent;
    param->bluetoothOn = bluetoothOn;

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

    sendSensorDataInternal(taskParam->deviceTag.c_str(), taskParam->batteryPercent, taskParam->bluetoothOn);

    delete taskParam;

    vTaskDelete(nullptr);
}

/*
 * Actual HTTP Sender
 */
bool IoTSender::sendSensorDataInternal(const char *deviceTag, int batteryPercent, bool bluetoothOn)
{
    HTTPClient http;

    http.setTimeout(API_TIMEOUT);

    if (!http.begin(endpoint))
        return false;

    http.addHeader("Content-Type", "application/json");

    JsonDocument doc;

    doc["deviceId"] = deviceTag;

    JsonObject sensors = doc["sensors"].to<JsonObject>();
    sensors["gasLevel"] = GasSensor::readRaw();

    JsonObject system = doc["system"].to<JsonObject>();
    system["batteryPercent"] = batteryPercent;
    system["wifiSsid"] = WiFi.SSID();
    system["wifiRssi"] = WiFi.RSSI();
    system["wifiConnected"] = (WiFi.status() == WL_CONNECTED);
    system["bluetoothOn"] = bluetoothOn;
    system["hostname"] = WiFi.getHostname();
    system["ip"] = WiFi.localIP().toString();
    system["firmwareVersion"] = FIRMWARE_VERSION;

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