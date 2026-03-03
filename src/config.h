#ifndef CONFIG_H
#define CONFIG_H

// ===========================================
// GasBird Configuration
// ===========================================

// Device Information
#define DEVICE_NAME "GasBird"
#define FIRMWARE_VERSION "1.0.0"
#define BLUETOOTH_DEVICE_NAME "GasBird"
#define DEVICE_TAG "gasbird-test-device"
#define GASBIRD_API "https://gas-bird.vercel.app/api/iot-data"
#define API_TIMEOUT 5000

// Serial Configuration
#define SERIAL_BAUD_RATE 115200

// Watchdog
#define SUPERVISOR_NETWORK_CHECK_INTERVAL 30000
#define SUPERVISOR_HEARTBEAT_TIMEOUT 120000

// Network Hostname Configuration
#define DEFAULT_HOSTNAME "GasBird"
#define HOSTNAME_PREFERENCE_KEY "hostname"
#define MAX_HOSTNAME_LENGTH 32
#define MIN_HOSTNAME_LENGTH 1
#define WIFI_CONNECT_TIMEOUT_MS 15000
#define WIFI_STABILITY_OBSERVATION_WINDOW 2000

// Preferences Configuration
#define PREFS_NAMESPACE "gas_alarm"
#define WIFI_SSID_KEY "ssid"
#define WIFI_PASS_KEY "pass"
#define WIFI_HAS_CREDS_KEY "has_wifi"

// WiFi Configuration
#define WIFI_CONNECTION_TIMEOUT 15000    // 15 seconds

// System Timing
#define STATUS_UPDATE_INTERVAL 30000     // 30 seconds
#define MAIN_LOOP_DELAY 100              // 100 ms

// Bluetooth Command Parsing
#define HOSTNAME_CMD_PREFIX "hostname "
#define HOSTNAME_CMD_PREFIX_LENGTH 9
#define WIFI_CMD_PREFIX "wifi "
#define WIFI_CMD_PREFIX_LENGTH 5

#endif