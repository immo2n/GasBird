#ifndef BLUETOOTH_MANAGER_H
#define BLUETOOTH_MANAGER_H

#include <Arduino.h>
#include "BluetoothSerial.h"
#include <Preferences.h>

bool startBluetooth(BluetoothSerial &bt, const char *deviceName);

bool handleBluetoothCommand(
    BluetoothSerial &bt,
    Preferences &prefs,
    const String &cmd);

#endif