#include "Config.h"

// Cấu hình WiFi
const char *WIFI_SSID = "3haocafe";
const char *WIFI_PASSWORD = "12344321";
const int WIFI_TIMEOUT_MS = 15000;
const int WIFI_MAX_ATTEMPTS = 30;

// Cấu hình MQTT - SỬA TOPIC FORMAT
const char *MQTT_SERVER = "2df0862387cd4a7aaafbde4c190fc9f9.s1.eu.hivemq.cloud";
const int MQTT_PORT = 8883;
const char *MQTT_USER = "manhhung";
const char *MQTT_PASSWORD = "Hung1234";
const char *MQTT_TOPIC_DATA = "esp32/temperature"; // Đơn giản hóa topic
const char *MQTT_TOPIC_CONTROL = "esp32/control";
const char *MQTT_TOPIC_STATUS = "esp32/status"; // Không thêm device ID
const int MQTT_KEEPALIVE_SEC = 60;
const int MQTT_SOCKET_TIMEOUT_SEC = 15;
const int MQTT_MAX_ATTEMPTS = 5;
const unsigned long MQTT_RECONNECT_INTERVAL = 10000;

// Cấu hình cảm biến
const unsigned long SENSOR_READ_INTERVAL = 5000;
const int TEMPERATURE_PRECISION = 12;
const float TEMP_MIN_VALID = -55.0;
const float TEMP_MAX_VALID = 125.0;
const float LIGHT_MIN_VALID = 0.0;
const float LIGHT_MAX_VALID = 100000.0;

// Cấu hình hệ thống
const unsigned long WATCHDOG_TIMEOUT = 30000;
const unsigned long STATUS_UPDATE_INTERVAL = 30000;
const int SERIAL_BAUD_RATE = 115200;