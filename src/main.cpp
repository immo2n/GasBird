#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include "BluetoothSerial.h"
#include "config.h"
#include "sender/iot_sender.h"
#include "display/oled.h"
#include "display/driver/text.h"

// Simplified system for memory optimization
BluetoothSerial SerialBT;
Preferences prefs;

// System states
enum State
{
    INIT,
    WIFI_MODE,
    BT_MODE,
    OPERATIONAL,
    ERROR
};
State currentState = INIT;

// Timing variables
unsigned long lastCheck = 0;
bool btActive = false;

// Function declarations
void startBluetooth();
void handleBluetooth();
void handleOperational();
bool parseWiFiCommand(String cmd, String &ssid, String &password);
void setupHostname();
String getHostname();
bool setHostname(String newHostname);

void setup()
{
    Serial.begin(SERIAL_BAUD_RATE);
    Serial.println(F(DEVICE_NAME " v" FIRMWARE_VERSION));

    prefs.begin(PREFS_NAMESPACE, false);

    // Initiate OLED
    initDisplay();

    // Setup hostname configuration
    setupHostname();

    // Init Sender
    IoTSender::begin(GASBIRD_API);

    // Try WiFi first if credentials exist
    if (prefs.getBool(WIFI_HAS_CREDS_KEY, false))
    {
        String ssid = prefs.getString(WIFI_SSID_KEY, "");
        String pass = prefs.getString(WIFI_PASS_KEY, "");

        if (ssid.length() > 0)
        {
            Serial.println(F("Connecting to WiFi..."));
            WiFi.begin(ssid.c_str(), pass.c_str());

            unsigned long start = millis();
            while (WiFi.status() != WL_CONNECTED && millis() - start < 15000)
            {
                delay(500);
            }

            if (WiFi.status() == WL_CONNECTED)
            {
                Serial.println(F("WiFi connected!"));
                Serial.println(WiFi.localIP());
                currentState = OPERATIONAL;
            }
            else
            {
                Serial.println(F("WiFi failed, starting Bluetooth"));
                startBluetooth();
            }
        }
        else
        {
            startBluetooth();
        }
    }
    else
    {
        startBluetooth();
    }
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

    default:
        break;
    }

    delay(MAIN_LOOP_DELAY);
}

void startBluetooth()
{
    text("Starting Bluetooth...");
    Serial.println(F("Starting Bluetooth..."));
    if (SerialBT.begin(BLUETOOTH_DEVICE_NAME))
    {
        currentState = BT_MODE;
        btActive = true;
        Serial.println(F("Bluetooth ready"));
    }
    else
    {
        Serial.println(F("BT failed"));
        currentState = ERROR;
    }
}

void handleBluetooth()
{
    if (SerialBT.available())
    {
        String cmd = SerialBT.readString();
        cmd.trim();

        if (cmd.equals("help"))
        {
            SerialBT.println(F("=== Gas Alarm MARK-I Commands ==="));
            SerialBT.println(F("wifi <ssid> <password>   - Connect to WiFi"));
            SerialBT.println(F("wifi \"My Network\" \"pass 123\" - Use quotes for spaces"));
            SerialBT.println(F("status                  - Show device status"));
            SerialBT.println(F("clear_wifi              - Clear saved WiFi"));
            SerialBT.println(F("hostname <name>         - Set device hostname"));
            SerialBT.println(F("restart                 - Restart device"));
            SerialBT.println(F("============================"));
        }
        else if (cmd.equals("status"))
        {
            SerialBT.println(F("Gas Alarm MARK-I Active"));
            SerialBT.println("Free: " + String(ESP.getFreeHeap()));
        }
        else if (cmd.startsWith(WIFI_CMD_PREFIX))
        {
            String ssid, password;
            if (parseWiFiCommand(cmd, ssid, password))
            {
                SerialBT.println(F("Configuring WiFi..."));
                SerialBT.println("SSID: '" + ssid + "'");
                SerialBT.println("Password: '" + password + "'");

                // Save credentials
                prefs.putString("ssid", ssid);
                prefs.putString("pass", password);
                prefs.putBool("has_wifi", true);

                SerialBT.println(F("Connecting to network..."));

                // Set hostname before connecting
                WiFi.setHostname(getHostname().c_str());

                // Try connection
                WiFi.begin(ssid.c_str(), password.c_str());
                unsigned long start = millis();

                while (WiFi.status() != WL_CONNECTED && millis() - start < 15000)
                {
                    delay(500);
                }

                if (WiFi.status() == WL_CONNECTED)
                {
                    SerialBT.println(F("✓ WiFi connected successfully!"));
                    SerialBT.println("IP Address: " + WiFi.localIP().toString());
                    SerialBT.println(F("Credentials saved. Switching to operational mode..."));
                    delay(2000);
                    SerialBT.end();
                    btActive = false;
                    currentState = OPERATIONAL;
                }
                else
                {
                    SerialBT.println(F("✗ WiFi connection failed"));
                    SerialBT.println(F("Please check credentials and try again."));
                }
            }
            else
            {
                SerialBT.println(F("Usage Examples:"));
                SerialBT.println(F("wifi MyNetwork MyPassword"));
                SerialBT.println(F("wifi \"Network Name\" \"Pass Word\""));
                SerialBT.println(F("Use quotes if SSID/password contain spaces"));
            }
        }
        else if (cmd.equals("clear_wifi"))
        {
            prefs.clear();
            SerialBT.println(F("WiFi credentials cleared"));
        }
        else if (cmd.startsWith(HOSTNAME_CMD_PREFIX))
        {
            String newHostname = cmd.substring(HOSTNAME_CMD_PREFIX_LENGTH);
            newHostname.trim();

            if (setHostname(newHostname))
            {
                SerialBT.println("Hostname set to: '" + newHostname + "'");
                SerialBT.println(F("Changes will take effect on next WiFi connection"));
            }
            else
            {
                SerialBT.println("Hostname must be " + String(MIN_HOSTNAME_LENGTH) + "-" + String(MAX_HOSTNAME_LENGTH) + " characters");
                SerialBT.println(F("Example: hostname My-Gas-Alarm"));
            }
        }
        else if (cmd.equals("restart"))
        {
            SerialBT.println(F("Restarting..."));
            delay(1000);
            ESP.restart();
        }
        else if (cmd.equals("info"))
        {
            SerialBT.println(F("=== Device Information ==="));
            SerialBT.println(F("Device: " DEVICE_NAME));
            SerialBT.println(F("Version: " FIRMWARE_VERSION));
            SerialBT.println("Hostname: " + getHostname());
            SerialBT.println("MAC Address: " + WiFi.macAddress());
            SerialBT.println("Free Memory: " + String(ESP.getFreeHeap()) + F(" bytes"));
            SerialBT.println("Uptime: " + String(millis() / 1000) + F(" seconds"));
            if (prefs.getBool(WIFI_HAS_CREDS_KEY, false))
            {
                SerialBT.println("Saved SSID: '" + prefs.getString(WIFI_SSID_KEY, "") + "'");
            }
            else
            {
                SerialBT.println(F("No WiFi credentials saved"));
            }
            SerialBT.println(F("========================"));
        }
        else
        {
            SerialBT.println(F("Unknown command. Type 'help' for available commands."));
        }
    }
}

void handleOperational()
{
    // Check WiFi connection
    if (WiFi.status() == WL_CONNECTED)
    {
        if (millis() - lastCheck > STATUS_UPDATE_INTERVAL)
        {
            text("Sending data now...");
            // Prepare and send data to server
            
            Serial.println(F("System OK - WiFi connected"));
            Serial.println("Hostname: " + String(WiFi.getHostname()));
            Serial.println("IP: " + WiFi.localIP().toString());
            Serial.println("SSID: " + WiFi.SSID());
            lastCheck = millis();

            IoTSender::sendFakeSensorData(DEVICE_TAG);
        }
    }
    else
    {
        Serial.println(F("WiFi lost, restarting BT"));
        startBluetooth();
        return;
    }

    // TODO: Add gas sensor monitoring here
}

// Robust WiFi command parser that handles quotes and spaces
bool parseWiFiCommand(String cmd, String &ssid, String &password)
{
    // Remove "wifi " prefix
    String params = cmd.substring(WIFI_CMD_PREFIX_LENGTH);
    params.trim();

    if (params.length() == 0)
    {
        return false;
    }

    int ssidStart = 0;
    int ssidEnd = -1;
    int passStart = -1;
    int passEnd = -1;
    bool ssidQuoted = false;
    bool passQuoted = false;

    // Check if SSID starts with quote
    if (params.charAt(0) == '"')
    {
        ssidQuoted = true;
        ssidStart = 1;
        // Find closing quote
        ssidEnd = params.indexOf('"', 1);
        if (ssidEnd == -1)
        {
            return false; // No closing quote
        }

        // Find start of password (skip spaces after closing quote)
        passStart = ssidEnd + 1;
        while (passStart < params.length() && params.charAt(passStart) == ' ')
        {
            passStart++;
        }
    }
    else
    {
        // SSID not quoted, find first space
        ssidEnd = params.indexOf(' ');
        if (ssidEnd == -1)
        {
            return false; // No password provided
        }
        passStart = ssidEnd + 1;
    }

    // Extract SSID
    if (ssidQuoted)
    {
        ssid = params.substring(ssidStart, ssidEnd);
    }
    else
    {
        ssid = params.substring(ssidStart, ssidEnd);
    }

    // Check if password starts with quote
    if (passStart < params.length() && params.charAt(passStart) == '"')
    {
        passQuoted = true;
        passStart++; // Skip opening quote
        passEnd = params.indexOf('"', passStart);
        if (passEnd == -1)
        {
            return false; // No closing quote for password
        }
        password = params.substring(passStart, passEnd);
    }
    else
    {
        // Password not quoted, take rest of string
        password = params.substring(passStart);
        password.trim();
    }

    // Validate that we have both SSID and password
    return (ssid.length() > 0 && password.length() > 0);
}

// Setup hostname from configuration
void setupHostname()
{
    String hostname = prefs.getString(HOSTNAME_PREFERENCE_KEY, DEFAULT_HOSTNAME);
    WiFi.setHostname(hostname.c_str());
    Serial.println("Hostname: " + hostname);
}

// Get current hostname
String getHostname()
{
    return prefs.getString(HOSTNAME_PREFERENCE_KEY, DEFAULT_HOSTNAME);
}

// Set new hostname with validation
bool setHostname(String newHostname)
{
    if (newHostname.length() >= MIN_HOSTNAME_LENGTH &&
        newHostname.length() <= MAX_HOSTNAME_LENGTH)
    {

        // Save hostname to preferences
        prefs.putString(HOSTNAME_PREFERENCE_KEY, newHostname);
        WiFi.setHostname(newHostname.c_str());
        return true;
    }
    return false;
}