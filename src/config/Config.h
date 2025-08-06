#ifndef CONFIG_H
#define CONFIG_H

// Thông tin phiên bản
#define FIRMWARE_VERSION "2.0.1"
#define DEVICE_NAME "ESP32-Sensor-Station"

// Memory thresholds
#define MIN_FREE_HEAP 10000        // Minimum free heap before warning
#define CRITICAL_FREE_HEAP 5000    // Critical heap threshold for restart
#define MEMORY_CHECK_INTERVAL 10000 // Check memory every 10 seconds

// Performance settings
#define MAX_CONSECUTIVE_FAILURES 5  // Max sensor failures before reset
#define WATCHDOG_FEED_INTERVAL 5000 // Feed watchdog every 5 seconds

// Cấu hình WiFi
extern const char* WIFI_SSID;
extern const char* WIFI_PASSWORD;
extern const int WIFI_TIMEOUT_MS;
extern const int WIFI_MAX_ATTEMPTS;

// Cấu hình MQTT
extern const char* MQTT_SERVER;
extern const int MQTT_PORT;
extern const char* MQTT_USER;
extern const char* MQTT_PASSWORD;
extern const char* MQTT_TOPIC_DATA;
extern const char* MQTT_TOPIC_CONTROL;
extern const char* MQTT_TOPIC_STATUS;
extern const int MQTT_KEEPALIVE_SEC;
extern const int MQTT_SOCKET_TIMEOUT_SEC;
extern const int MQTT_MAX_ATTEMPTS;
extern const unsigned long MQTT_RECONNECT_INTERVAL;

// Cấu hình cảm biến
extern const unsigned long SENSOR_READ_INTERVAL;
extern const int TEMPERATURE_PRECISION;
extern const float TEMP_MIN_VALID;
extern const float TEMP_MAX_VALID;
extern const float LIGHT_MIN_VALID;
extern const float LIGHT_MAX_VALID;

// Cấu hình hệ thống
extern const unsigned long WATCHDOG_TIMEOUT;
extern const unsigned long STATUS_UPDATE_INTERVAL;
extern const int SERIAL_BAUD_RATE;

#endif
