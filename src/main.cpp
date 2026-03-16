#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include "BluetoothSerial.h"

#include "config.h"
#include "pins.h"
#include "wifi/wifi.h"
#include "bluetooth/bluetooth.h"
#include "bluetooth/parser.h"
#include "utils/utils.h"
#include "battery/battery.h"

#include "sender/iot_sender.h"
#include "display/oled.h"
#include "display/ui/ui.h"
#include "pins/pins.h"
#include "sensor/sensor.h"

/* System setup*/
BluetoothSerial SerialBT;
BTParser btParser;
Preferences prefs;

/* ENUMS */
enum State
{
    INIT,
    WIFI_MODE,
    BT_MODE,
    OPERATIONAL,
    ERROR
};
enum class UiVariable
{
    Bluetooth,
    Wifi
};
/* ENUMS */

/* System setup*/

State currentState = INIT;

static unsigned long lastCloudSync = 0;
static unsigned long lastCloudSyncSuccess = -1;

// LED status state
static bool blueFlashActive = false;
static unsigned long lastBlueFlashAt = 0;
static unsigned long blueFlashStartedAt = 0;

static bool wifiGreenOn = false;
static unsigned long wifiGreenOnSince = 0;

static bool apiGreenFlashActive = false;
static unsigned long apiGreenFlashStartedAt = 0;

void handleBluetooth();
void handleOperational();
bool bootstrapNetwork();
bool startBluetoothOnBootstrap();
void setUiVariable(UiVariable type, bool state, String value);
void onCloudStatus(bool success, int httpCode);
void checkPins();
bool updateBuzzer();
void checkMicrophone(unsigned long now);
void updateStatusLeds(unsigned long now);

unsigned long lastLoopRun = 0;
unsigned long lastDisplayUpdate = 0;
static int currentSensorReading = -1;
static String bottomMessage = "GasBird.vercell.app";
static bool needsRedraw = true;
static bool networkBootstrapped = false;

static bool bluetoothON = false;
static bool wifiON = false;

static bool resetPinTrigger = false;

static bool buzzState = false;
static unsigned long lastBuzzToggle = 0;

// Tool fucntions

bool updateBuzzer()
{
    // Below alarm threshold: show gas level as red LED brightness, buzzer off
    if (currentSensorReading <= GAS_ALARM_THRESHOLD)
    {
        digitalWrite(BUZZER_RING_PIN, LOW);

        int safeReading = currentSensorReading < 0 ? 0 : currentSensorReading;
        if (safeReading > GAS_ALARM_THRESHOLD)
            safeReading = GAS_ALARM_THRESHOLD;

        int brightness = map(safeReading, 0, GAS_ALARM_THRESHOLD, 0, 255);
        analogWrite(LED_RED, brightness);

        return false;
    }

    // Above threshold: alarm mode – blink red + buzzer, faster when gas is higher
    int over = currentSensorReading - GAS_ALARM_THRESHOLD;
    if (over < 0)
        over = 0;
    int maxOver = GAS_ALARM_THRESHOLD;
    if (over > maxOver)
        over = maxOver;

    // Map over-range to blink interval: 300ms (just over) → 50ms (very high)
    int interval = 300 - (over * (300 - 50) / maxOver);
    if (interval < 50)
        interval = 50;

    if (millis() - lastBuzzToggle > (unsigned long)interval)
    {
        lastBuzzToggle = millis();
        buzzState = !buzzState;
        digitalWrite(BUZZER_RING_PIN, buzzState);
        digitalWrite(LED_RED, buzzState ? HIGH : LOW);
    }

    return true;
}

void onCloudStatus(bool success, int httpCode)
{
    if (!success)
    {
        bottomMessage = "API Failed!";
        Serial.println(httpCode);
    }
    else
    {
        bottomMessage = "Data sent to API!";
        apiGreenFlashActive = true;
        apiGreenFlashStartedAt = millis();
    }
    needsRedraw = true;
}

void setUiVariable(UiVariable type, bool state = false, String value = "")
{
    switch (type)
    {
    case UiVariable::Bluetooth:
        bluetoothON = state;
        needsRedraw = true;
        break;

    case UiVariable::Wifi:
        wifiON = state;
        needsRedraw = true;
        break;
    }
}

static bool touchActive = false;
static unsigned long touchStartTime = 0;

static bool displayActive = true;
static unsigned long lastMicTrigger = 0;

void checkMicrophone(unsigned long now)
{
    int micState = digitalRead(MICROPHONE_PIN);
    if (!displayActive && micState == MIC_THRESHOLD)
    {
        displayActive = true;
        lastMicTrigger = now;
        needsRedraw = true;
    }

    // Only allow trigger when display is OFF
    if (!displayActive && micState == MIC_THRESHOLD)
    {
        displayActive = true;
        lastMicTrigger = now;
        needsRedraw = true;
    }

    // Turn display OFF after timeout, but not during a gas alarm
    bool gasAlarm = currentSensorReading > GAS_ALARM_THRESHOLD;
    if (displayActive && !gasAlarm && (now - lastMicTrigger >= DISPLAY_ACTIVE_TIME))
    {
        displayActive = false;
        needsRedraw = false;

        display.clearDisplay();
        display.display();
    }

    // Wake display and reset timer when gas alarm triggers
    if (gasAlarm)
    {
        lastMicTrigger = now; // keep resetting so timeout starts fresh after alarm clears
        if (!displayActive)
        {
            displayActive = true;
            needsRedraw = true;
        }
    }
}

void updateStatusLeds(unsigned long now)
{
    // Bluetooth mode: flash blue LED quickly every 10 seconds
    if (currentState == BT_MODE && bluetoothON)
    {
        if (!blueFlashActive && (now - lastBlueFlashAt >= 10000))
        {
            blueFlashActive = true;
            blueFlashStartedAt = now;
            lastBlueFlashAt = now;
            digitalWrite(LED_BLUE, HIGH);
        }
    }
    else
    {
        blueFlashActive = false;
        digitalWrite(LED_BLUE, LOW);
    }

    if (blueFlashActive && (now - blueFlashStartedAt >= 50))
    {
        blueFlashActive = false;
        digitalWrite(LED_BLUE, LOW);
    }

    // Green LED: WiFi connect (250ms solid) and API success (short flash)
    bool greenShouldBeOn = false;

    if (wifiGreenOn)
    {
        if (now - wifiGreenOnSince >= 250)
        {
            wifiGreenOn = false;
        }
        else
        {
            greenShouldBeOn = true;
        }
    }

    if (apiGreenFlashActive)
    {
        if (now - apiGreenFlashStartedAt >= 100)
        {
            apiGreenFlashActive = false;
        }
        else
        {
            greenShouldBeOn = true;
        }
    }

    digitalWrite(LED_GREEN, greenShouldBeOn ? HIGH : LOW);
}

void checkPins()
{
    int touchValue = (touchRead(TOUCHPAD_PIN) + touchRead(TOUCHPAD_PIN)) / 2;
    bool pressed = touchValue < TOUCH_SENSITIVITY;

    if (pressed && !touchActive)
    {
        touchActive = true;
        touchStartTime = millis();
        PinActions::showTouchMessage("hold to restart");
    }

    if (pressed && touchActive)
    {
        unsigned long duration = millis() - touchStartTime;

        if (duration > TOUCH_FACTORY_RESET_TIME)
        {
            PinActions::showTouchMessage("release to reset");
        }
        else if (duration > TOUCH_RESTART_TIME)
        {
            PinActions::showTouchMessage("release to restart");
        }
    }

    if (!pressed && touchActive)
    {
        unsigned long duration = millis() - touchStartTime;
        touchActive = false;

        if (duration >= TOUCH_FACTORY_RESET_TIME)
        {
            PinActions::resetSystem(prefs);
        }
        else if (duration >= TOUCH_RESTART_TIME)
        {
            PinActions::restartDevice();
        }

        displayActive = true;
        lastMicTrigger = millis();
        needsRedraw = true;
    }
}

static unsigned long lastBatteryCheck = 0;
static int batteryPercentage = 0;

void checkBattery(unsigned long now)
{
    if (now - lastBatteryCheck >= BATTERY_CHECK_INTERVAL)
    {
        lastBatteryCheck = now;

        int adc = analogRead(BATTERY_ADC_PIN);
        int percentage = (int)Battery::percentage(adc);

        // Only update if increase is significant
        if (percentage - batteryPercentage >= BATTERY_HYSTERESIS)
        {
            batteryPercentage = percentage;
            needsRedraw = true;
        }
    }
}
// Tool fucntions

void setup()
{
    /* Analog setup */
    analogReadResolution(12);       // 4096 position reading range
    analogSetAttenuation(ADC_11db); // measure full 3.3v range
    /* Analog setup */

    /* Caliberate the Gas Sensor */
    GasSensor::begin();
    /* Caliberate the Gas Sensor */

    /* PIN setup */
    pinMode(RESET_TRIGGER_PIN, INPUT);
    pinMode(BUZZER_RING_PIN, OUTPUT);
    pinMode(MICROPHONE_PIN, INPUT);
    pinMode(LED_RED, OUTPUT);
    pinMode(LED_GREEN, OUTPUT);
    pinMode(LED_BLUE, OUTPUT);
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_BLUE, LOW);
    /* PIN setup */

    Serial.begin(SERIAL_BAUD_RATE);
    Serial.println(F(DEVICE_NAME " v" FIRMWARE_VERSION));

    prefs.begin(PREFS_NAMESPACE, false);

    // Initialize OLED
    if (initDisplay())
    {
        Serial.println(F("Dispaly initiated!"));
    }
    else
    {
        Serial.println(F("Display failed to start!"));
        // Turn a red LED on to indicated display issue!
    }

    // Initialize hostname system
    setupHostname(prefs);

    // Initialize remote sender
    IoTSender::begin(GASBIRD_API);
    IoTSender::setStatusCallback(onCloudStatus);

    // Initialize battery
    int adc = analogRead(BATTERY_ADC_PIN);
    batteryPercentage = (int)Battery::percentage(adc);

    lastMicTrigger = millis();
}
/* System setup*/

void loop()
{
    unsigned long currentMillis = millis();

    GasSensor::update();

    updateStatusLeds(currentMillis);

    checkPins();
    checkBattery(currentMillis);
    checkMicrophone(currentMillis);

    if (currentState == ERROR)
    {
        static bool errorLogged = false;
        if (!errorLogged)
        {
            Serial.println(F("Network stack has errored. Try restarting..."));
            errorLogged = true;
        }
    }

    // System booted normally so, run the net stack after the start for the first time
    // Also must run first as it connects and blocks
    if (!networkBootstrapped)
    {
        if (needsRedraw)
        {
            UI::drawBootScreen();
        }
        networkBootstrapped = bootstrapNetwork();
        return;
    }

    /* Display Operations */
    if (displayActive && needsRedraw && (currentMillis - lastDisplayUpdate >= DISPLAY_DELAY_MS))
    {
        lastDisplayUpdate = currentMillis;

        display.clearDisplay();
        UI::drawStatusBar(bluetoothON, wifiON, batteryPercentage);

        String gasValue = Utils::formatSensorReading(currentSensorReading);
        UI::drawGASvalue(gasValue);

        UI::drawUnit();
        long lastSyncFinal = lastCloudSyncSuccess < 0 ? -1 : millis() - lastCloudSyncSuccess;
        if (lastSyncFinal / 1000 == 10) // 10th second
        {
            bottomMessage = "GasBird.vercell.app";
        }
        UI::drawCloudLastSynced(lastSyncFinal);

        UI::drawBottomMessage(bottomMessage);
        display.display();

        needsRedraw = false;
    }
    /* Display Operations */

    /** As sensor itself needs a delay, its okay to let this block */
    if (currentMillis - lastLoopRun >= MAIN_LOOP_DELAY)
    {
        lastLoopRun = currentMillis;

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

        /* Sensor update code goes here */
        if (GasSensor::isCalibrated())
        {
            currentSensorReading = (int)GasSensor::readRaw();
            updateBuzzer();
            // Hold the main UI if touch is active, as it has it's own UI
            if (!touchActive && displayActive)
            {
                needsRedraw = true;
            } // When touch is active checkPin did operation, so no need to render further ui
        }
    }
}

static bool wifiRequested = false;
static unsigned long wifiRequestTime = 0;
static unsigned long lastWifiRetryAttempt = 0;

bool startBluetoothOnBootstrap()
{
    if (currentState == BT_MODE)
        return true;
    if (startBluetooth(SerialBT, BLUETOOTH_DEVICE_NAME))
    {
        Serial.println(F("Bluetooth Started!"));
        currentState = BT_MODE;
        setUiVariable(UiVariable::Bluetooth, true);
    }
    else
    {
        currentState = ERROR;
    }
    // Even if bluettoth has failed, return true, so net bootstrap stops.
    // And the rest of the device is functional
    return true;
}

bool bootstrapNetwork()
{
    unsigned long now = millis();

    if (wifiRequested)
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            currentState = OPERATIONAL;
            setUiVariable(UiVariable::Wifi, true);
            Serial.println(F("Wifi Connected"));
            wifiGreenOn = true;
            wifiGreenOnSince = now;
            return true;
        }
        else
        {
            if (now - wifiRequestTime >= WIFI_TIMEOUT)
            {
                Serial.println(F("Wifi failed, starting bluetooth!"));
                WiFi.disconnect(true);
                return startBluetoothOnBootstrap();
            }

            return false;
        }
    }

    if (prefs.getBool(WIFI_HAS_CREDS_KEY, false))
    {
        Serial.println(F("Using saved wifi credentials"));
        String ssid = prefs.getString(WIFI_SSID_KEY, "");
        String pass = prefs.getString(WIFI_PASS_KEY, "");

        if (ssid.length() > 0)
        {
            connectWiFi(ssid, pass);
            wifiRequestTime = now;
            wifiRequested = true;
            Serial.println(F("Wifi Requested!"));
        }
    }
    else
    {
        Serial.println(F("No credentials saved!"));
        return startBluetoothOnBootstrap();
    }

    return false;
}

static bool bluetoothRequestedWifi = false;
static unsigned long bluetoothRequestedWifiAt = 0;
static bool bluetoothForecOff = false;
void handleBluetooth()
{

    if (bluetoothForecOff || !bluetoothON || currentState != BT_MODE)
        return;
    unsigned long now = millis();

    // Periodically retry WiFi connection in BT mode (every 10 seconds)
    if (WiFi.status() != WL_CONNECTED && prefs.getBool(WIFI_HAS_CREDS_KEY, false))
    {
        if (now - lastWifiRetryAttempt >= 10000)
        {
            lastWifiRetryAttempt = now;

            String ssid = prefs.getString(WIFI_SSID_KEY, "");
            String pass = prefs.getString(WIFI_PASS_KEY, "");

            if (ssid.length() > 0)
            {
                Serial.println(F("Retrying WiFi from Bluetooth mode..."));
                connectWiFi(ssid, pass);
            }
        }
    }
    else if (WiFi.status() == WL_CONNECTED)
    {
        // WiFi came back while in BT mode: transition back to operational WiFi mode
        Serial.println(F("WiFi reconnected while in Bluetooth mode"));
        setUiVariable(UiVariable::Wifi, true);
        wifiGreenOn = true;
        wifiGreenOnSince = now;

        if (stopBluetooth(SerialBT))
        {
            setUiVariable(UiVariable::Bluetooth, false);
            bluetoothForecOff = true;
            currentState = OPERATIONAL;
            Serial.println(F("Bluetooth stopped after WiFi reconnect"));
        }
    }

    if (bluetoothRequestedWifi)
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            SerialBT.println("Wifi connected. Turning off bluetooth...");
            setUiVariable(UiVariable::Wifi, true);
            delay(50);

            if (stopBluetooth(SerialBT))
            {
                bluetoothRequestedWifi = false;
                bluetoothRequestedWifiAt = 0;

                setUiVariable(UiVariable::Bluetooth, false);

                bluetoothForecOff = true;
                currentState = OPERATIONAL;

                return;
            }
        }
        else
        {
            if (now - bluetoothRequestedWifiAt >= WIFI_TIMEOUT)
            {
                Serial.println(F("Wifi connection failed!"));
                SerialBT.println("Wifi connection failed!");
                WiFi.disconnect(true);
                bluetoothRequestedWifi = false;
                bluetoothRequestedWifiAt = 0;
            }
        }
    }
    if (btParser.availableCommand(SerialBT))
    {
        String cmd = btParser.getCommand();
        cmd.trim();

        Serial.println(F("BT Received:"));
        Serial.println(cmd);

        bluetoothRequestedWifi = handleBluetoothCommand(SerialBT, prefs, cmd);
        if (bluetoothRequestedWifi)
            bluetoothRequestedWifiAt = now;
    }
}

void handleOperational()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println(F("WiFi lost → restarting Bluetooth mode"));
        setUiVariable(UiVariable::Wifi, false);

        if (currentState != BT_MODE)
        {
            startBluetooth(SerialBT, BLUETOOTH_DEVICE_NAME);
            currentState = BT_MODE;
            setUiVariable(UiVariable::Bluetooth, true);
        }

        return;
    }

    if (millis() - lastCloudSync > API_UPDATE_INTERVAL)
    {
        lastCloudSync = millis();
        Serial.println(F("Sending data..."));
        IoTSender::sendSensorDataNonBlocking(DEVICE_TAG, batteryPercentage, bluetoothON);
        lastCloudSyncSuccess = millis();
    }
}