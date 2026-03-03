#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include "BluetoothSerial.h"

#include "config.h"
#include "wifi/wifi.h"
#include "bluetooth/bluetooth.h"
#include "bluetooth/parser.h"

#include "sender/iot_sender.h"
#include "display/oled.h"
#include "display/driver/text.h"

/* System setup*/
BluetoothSerial SerialBT;
BTParser btParser;
Preferences prefs;

enum State
{
    INIT,
    WIFI_MODE,
    BT_MODE,
    OPERATIONAL,
    ERROR
};

State currentState = INIT;

unsigned long lastCheck = 0;

void handleBluetooth();
void handleOperational();
void bootstrapNetwork();
/* System setup*/

void setup()
{
    Serial.begin(SERIAL_BAUD_RATE);
    Serial.println(F(DEVICE_NAME " v" FIRMWARE_VERSION));

    prefs.begin(PREFS_NAMESPACE, false);

    // Initialize OLED
    initDisplay();

    // Initialize hostname system
    setupHostname(prefs);

    // Initialize remote sender
    IoTSender::begin(GASBIRD_API);

    // Network bootstrap
    bootstrapNetwork();
}

void loop()
{
    switch (currentState)
    {
    case BT_MODE:
        handleBluetooth();
        break;

    case OPERATIONAL:
        handleOperational();
        break;

    case ERROR:
        Serial.println(F("Network stack is errored, to try again restart the device!"));
        break;

    default:
        break;
    }

    delay(MAIN_LOOP_DELAY);
}

void bootstrapNetwork()
{
    if (prefs.getBool(WIFI_HAS_CREDS_KEY, false))
    {
        Serial.println(F("Using saved wifi credentials"));
        String ssid = prefs.getString(WIFI_SSID_KEY, "");
        String pass = prefs.getString(WIFI_PASS_KEY, "");

        if (ssid.length() > 0 && connectWiFi(ssid, pass))
        {
            Serial.println(F("Wifi Connected!"));
            currentState = OPERATIONAL;
            return;
        }
        else {
            Serial.println(F("Wifi failed, starting bluetooth!"));
        }
    }
    else {
        Serial.println(F("No credentials saved!"));
    }

    Serial.println(F("Starting bluetooth"));
    if(startBluetooth(SerialBT, BLUETOOTH_DEVICE_NAME)){
        Serial.println(F("Bluetooth Started!"));
        currentState = BT_MODE;
    }
    else {
        currentState = ERROR;
    }
}

void handleBluetooth()
{
    if (btParser.availableCommand(SerialBT))
    {
        String cmd = btParser.getCommand();
        cmd.trim();

        Serial.println(F("BT Received:"));
        Serial.println(cmd);

        if (handleBluetoothCommand(SerialBT, prefs, cmd))
        {
            Serial.println(F("Wifi connected: Transition to network OPERATIONAL"));
            currentState = OPERATIONAL;
        }
    }
}

void handleOperational()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println(F("WiFi lost → restarting Bluetooth mode"));

        startBluetooth(SerialBT, BLUETOOTH_DEVICE_NAME);
        currentState = BT_MODE;
        return;
    }

    if (millis() - lastCheck > STATUS_UPDATE_INTERVAL)
    {

        Serial.println(F("System OK"));
        Serial.println("Hostname: " + String(WiFi.getHostname()));
        Serial.println("IP: " + WiFi.localIP().toString());
        Serial.println("SSID: " + WiFi.SSID());

        lastCheck = millis();

        Serial.println(F("Sending data..."));

        text("Sending data now...", 0, 0, 1);
        if(IoTSender::sendFakeSensorData(DEVICE_TAG)){
            text("Data Sent!", 0, 0, 1);
        }
        else {
             text("Failed to Send!", 0, 0, 1);
        }
    }
}