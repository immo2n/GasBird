#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>

bool parseWiFiCommand(String cmd, String &ssid, String &password);

void setupHostname(Preferences &prefs);
String getHostname(Preferences &prefs);
bool setHostname(Preferences &prefs, String newHostname);

bool connectWiFi(String ssid, String password);

#endif