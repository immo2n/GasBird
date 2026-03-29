#ifndef CONFIG_H
#define CONFIG_H

// ===========================================
// GasBird Configuration
// ===========================================

// Device Information
#define DEVICE_NAME "GasBird"
#define FIRMWARE_VERSION "1.1.2"
#define BLUETOOTH_DEVICE_NAME "GasBird"
#define DEVICE_TAG "Bird01"
#define GASBIRD_API "https://gasbird.vercel.app/api/iot-data"

// OTA
#define OTA_CHECK_INTERVAL 3600000UL // 1 hour in ms
#define OTA_MANIFEST_URL "https://gasbird.vercel.app/fw/manifest.json"
// 32-byte AES-256 key — replace with your own secret key before deploying
#define OTA_AES_KEY {0x85, 0xe9, 0xb7, 0x51, 0x9f, 0x7f, 0x11, 0x3c, 0x26, 0x30, 0x67, 0xec, 0x5b, 0xa4, 0xa0, 0xc7, 0x35, 0xca, 0x13, 0xd6, 0xa5, 0x49, 0x07, 0xeb, 0x66, 0x54, 0xbb, 0xdd, 0xa6, 0xae, 0x9d, 0x1b}
#define API_TIMEOUT 5000
#define API_UPDATE_INTERVAL 30000 // 30 Seconds

// Battery management
#define MAX_ADC_VALUE_12BIT 4095.0 // 0-4095 ADC range
#define SOC_VOLTAGE_REF 3.3        // Max voltage supported by the board
#define ADC_DIVIDE_RATIO 2.0
#define ADC_CALIBRATION_VALUE 1.058  // May chabge depedning on the cell
#define BATTERY_CHECK_INTERVAL 30000 // 30 Seconds
#define BATTERY_HYSTERESIS 2

// Alarm config
#define GAS_ALARM_THRESHOLD 20 // VERY VERY IMPORTANT

// Serial Configuration
#define SERIAL_BAUD_RATE 115200

// Touchpad
#define TOUCH_SENSITIVITY 40
#define TOUCH_RESTART_TIME 5000
#define TOUCH_FACTORY_RESET_TIME 15000

// Microphone
#define DISPLAY_ACTIVE_TIME 30000 // 30 second
#define MIC_THRESHOLD HIGH

// OLED
#define DISPLAY_DELAY_MS 30 // Around 33FPS

// Network Hostname Configuration
#define DEFAULT_HOSTNAME "GasBird"
#define HOSTNAME_PREFERENCE_KEY "hostname"
#define MAX_HOSTNAME_LENGTH 32
#define MIN_HOSTNAME_LENGTH 1
#define WIFI_CONNECT_TIMEOUT_MS 15000
#define WIFI_TIMEOUT 5000 // Max 5 second wait to connect

// Preferences Configuration
#define PREFS_NAMESPACE "gas_alarm"
#define WIFI_SSID_KEY "ssid"
#define WIFI_PASS_KEY "pass"
#define WIFI_HAS_CREDS_KEY "has_wifi"

// WiFi Configuration
#define WIFI_CONNECTION_TIMEOUT 15000

// System Timing
#define MAIN_LOOP_DELAY 1000 // Production grade delay based on the sensor

// Bluetooth Command Parsing
#define HOSTNAME_CMD_PREFIX "hostname "
#define HOSTNAME_CMD_PREFIX_LENGTH 9
#define WIFI_CMD_PREFIX "wifi "
#define WIFI_CMD_PREFIX_LENGTH 5

#endif