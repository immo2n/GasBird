#include "bluetooth.h"
#include "wifi/wifi.h"
#include "config.h"

bool startBluetooth(BluetoothSerial &bt, const char *deviceName)
{
    Serial.println(F("Starting Bluetooth..."));

    if (!bt.begin(deviceName))
    {
        Serial.println(F("Bluetooth start failed"));
        return false;
    }

    delay(200); // Stack stabilization window

    return true;
}

bool stopBluetooth(BluetoothSerial &bt)
{
    Serial.println(F("Stopping Bluetooth..."));

    bt.end();          // Stops SPP + releases BT stack

    delay(100);        // Small stabilization delay (optional but safe)

    Serial.println(F("Bluetooth stopped"));
    return true;
}

/* Only reuturns true when wifi connection is requested */
bool handleBluetoothCommand(
    BluetoothSerial &bt,
    Preferences &prefs,
    const String &cmd)
{
    if (cmd.equals("help"))
    {
        bt.println(F("=== GasBird Bluetooth V1.0 Commands ==="));
        bt.println(F("wifi <ssid> <password>"));
        bt.println(F("clear_wifi"));
        bt.println(F("restart"));

        return false;
    }

    if (cmd.equals("clear_wifi"))
    {
        prefs.clear();
        bt.println(F("WiFi credentials cleared"));

        return false;
    }

    if (cmd.startsWith(WIFI_CMD_PREFIX))
    {
        String ssid, password;

        if (parseWiFiCommand(cmd, ssid, password))
        {
            prefs.putString(WIFI_SSID_KEY, ssid);
            prefs.putString(WIFI_PASS_KEY, password);
            prefs.putBool(WIFI_HAS_CREDS_KEY, true);

            connectWiFi(ssid, password);
            bt.println(F("Wifi Connection requested..."));
            return true;
        }

        return false;
    }

    if (cmd.equals("restart"))
    {
        bt.println(F("Restarting..."));
        delay(500);
        ESP.restart();
        return false;
    }

    bt.println(F("Invalid command - send 'help'"));
    return false;
}