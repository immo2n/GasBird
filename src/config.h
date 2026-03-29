#ifndef CONFIG_H
#define CONFIG_H

// ===========================================
// GasBird Configuration
// ===========================================

// Device Information
#define DEVICE_NAME "GasBird"
#define FIRMWARE_VERSION "1.0.0"
#define BLUETOOTH_DEVICE_NAME "GasBird"
#define DEVICE_TAG "Bird01"
#define GASBIRD_API "https://gasbird.vercel.app/api/iot-data"

// OTA
#define OTA_CHECK_INTERVAL 3600000UL // 1 hour in ms
#define OTA_MANIFEST_URL "https://gasbird.vercel.app/fw/manifest.json"
// 32-byte AES-256 key — replace with your own secret key before deploying
#define OTA_AES_KEY {0xd4, 0x1c, 0x59, 0xf6, 0x7e, 0x1a, 0x3e, 0x88, 0xc8, 0x2e, 0xf4, 0xd0, 0x62, 0xeb, 0x34, 0x30, 0x71, 0xf9, 0x2b, 0x6e, 0x17, 0xca, 0x07, 0xa5, 0xa6, 0xde, 0xc9, 0xc3, 0x48, 0x37, 0x81, 0x4a}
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