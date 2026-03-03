#include "wifi.h"
#include "config.h"

bool connectWiFi(String ssid, String password)
{
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true);
    delay(100);

    WiFi.begin(ssid.c_str(), password.c_str());

    const unsigned long CONNECT_TIMEOUT = WIFI_CONNECT_TIMEOUT_MS;
    const unsigned long OBSERVATION_WINDOW = WIFI_STABILITY_OBSERVATION_WINDOW;

    unsigned long start = millis();

    while (millis() - start < CONNECT_TIMEOUT)
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            // Stability observation window
            unsigned long observeStart = millis();

            while (millis() - observeStart < OBSERVATION_WINDOW)
            {
                if (WiFi.status() != WL_CONNECTED)
                {
                    WiFi.disconnect(true);
                    return false;
                }

                delay(50);
            }

            return WiFi.status() == WL_CONNECTED;
        }

        delay(50);
    }

    WiFi.disconnect(true);
    return false;
}

bool parseWiFiCommand(String cmd, String &ssid, String &password)
{
    String params = cmd.substring(WIFI_CMD_PREFIX_LENGTH);
    params.trim();

    if (params.length() == 0)
        return false;

    int ssidStart = 0;
    int ssidEnd = -1;
    int passStart = -1;
    int passEnd = -1;

    bool ssidQuoted = false;

    if (params.charAt(0) == '"')
    {
        ssidQuoted = true;
        ssidStart = 1;

        ssidEnd = params.indexOf('"', 1);
        if (ssidEnd == -1)
            return false;

        passStart = ssidEnd + 1;

        while (passStart < params.length() &&
               params.charAt(passStart) == ' ')
            passStart++;
    }
    else
    {
        ssidEnd = params.indexOf(' ');
        if (ssidEnd == -1)
            return false;

        passStart = ssidEnd + 1;
    }

    ssid = params.substring(ssidStart, ssidEnd);

    if (passStart < params.length() &&
        params.charAt(passStart) == '"')
    {
        passStart++;

        passEnd = params.indexOf('"', passStart);
        if (passEnd == -1)
            return false;

        password = params.substring(passStart, passEnd);
    }
    else
    {
        password = params.substring(passStart);
        password.trim();
    }

    return (ssid.length() > 0 && password.length() > 0);
}

void setupHostname(Preferences &prefs)
{
    String hostname =
        prefs.getString(HOSTNAME_PREFERENCE_KEY,
                        DEFAULT_HOSTNAME);

    WiFi.setHostname(hostname.c_str());
}

String getHostname(Preferences &prefs)
{
    return prefs.getString(HOSTNAME_PREFERENCE_KEY,
                           DEFAULT_HOSTNAME);
}

bool setHostname(Preferences &prefs, String newHostname)
{
    if (newHostname.length() >= MIN_HOSTNAME_LENGTH &&
        newHostname.length() <= MAX_HOSTNAME_LENGTH)
    {
        prefs.putString(HOSTNAME_PREFERENCE_KEY,
                        newHostname);

        WiFi.setHostname(newHostname.c_str());
        return true;
    }

    return false;
}