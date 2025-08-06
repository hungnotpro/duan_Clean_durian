// ESP32 Sensor Station - Modular Architecture
// Version 2.0.1 - Optimized Performance

#include "config/Config.h"
#include "config/pins.h"
#include "utils/Logger.h"
#include "utils/PerformanceMonitor.h"
#include "sensors/TemperatureSensor.h"
#include "sensors/LightSensor.h"
#include "connectivity/WiFiManager.h"
#include "connectivity/MQTTManager.h"

// Global objects - Sử dụng con trỏ để tiết kiệm RAM
TemperatureSensor* tempSensor = nullptr;
LightSensor* lightSensor = nullptr;
WiFiManager* wifiManager = nullptr;
MQTTManager* mqttManager = nullptr;

// System variables
String deviceId;
unsigned long lastSensorRead = 0;
unsigned long lastStatusUpdate = 0;
bool systemInitialized = false;

// Performance monitoring
unsigned long lastMemoryCheck = 0;
unsigned long minFreeHeap = 0;

// Forward declarations
void generateDeviceId();
void handleMQTTMessage(String topic, String message);
void handleWiFiStatusChange(WiFiStatus status);
void handleMQTTStatusChange(MQTTConnectionStatus status);
void readAndSendSensorData();
void sendSystemStatus();
void handleSystemCommands(const String& command);
void initializeObjects();
void cleanupObjects();
void monitorSystemHealth();
void handleLowMemory();

// Generate unique device ID
void generateDeviceId() {
    uint64_t chipid = ESP.getEfuseMac();
    deviceId = "ESP32-" + String((uint32_t)chipid, HEX);
    deviceId.toUpperCase();
}

// Initialize dynamic objects
void initializeObjects() {
    LOG_I("Allocating memory for system objects...");
    
    // Kiểm tra memory trước khi allocate
    unsigned long freeHeap = ESP.getFreeHeap();
    LOG_IF("Free heap before allocation: %lu bytes", freeHeap);
    
    // Khởi tạo sensors
    tempSensor = new TemperatureSensor();
    if (!tempSensor) {
        LOG_E("Failed to allocate TemperatureSensor");
        ESP.restart();
    }
    
    lightSensor = new LightSensor();
    if (!lightSensor) {
        LOG_E("Failed to allocate LightSensor");
        ESP.restart();
    }
    
    // Khởi tạo WiFi Manager
    wifiManager = new WiFiManager(WIFI_SSID, WIFI_PASSWORD);
    if (!wifiManager) {
        LOG_E("Failed to allocate WiFiManager");
        ESP.restart();
    }
    
    // MQTT Manager sẽ được khởi tạo sau khi có deviceId
    
    freeHeap = ESP.getFreeHeap();
    minFreeHeap = freeHeap;
    LOG_IF("Free heap after allocation: %lu bytes", freeHeap);
    LOG_I("✓ Objects allocated successfully");
}

// Cleanup objects (if needed)
void cleanupObjects() {
    if (tempSensor) {
        delete tempSensor;
        tempSensor = nullptr;
    }
    if (lightSensor) {
        delete lightSensor;
        lightSensor = nullptr;
    }
    if (wifiManager) {
        delete wifiManager;
        wifiManager = nullptr;
    }
    if (mqttManager) {
        delete mqttManager;
        mqttManager = nullptr;
    }
    LOG_I("Objects cleaned up");
}

// Monitor system health
void monitorSystemHealth() {
    static unsigned long lastHealthCheck = 0;
    
    if (millis() - lastHealthCheck > 10000) { // Check every 10 seconds
        lastHealthCheck = millis();
        
        unsigned long currentHeap = ESP.getFreeHeap();
        
        // Update minimum heap
        if (currentHeap < minFreeHeap) {
            minFreeHeap = currentHeap;
        }
        
        // Log memory usage periodically
        if (millis() - lastMemoryCheck > 60000) { // Every minute
            lastMemoryCheck = millis();
            LOG_IF("System Health - Free Heap: %lu bytes (min: %lu)", currentHeap, minFreeHeap);
            LOG_IF("Uptime: %lu seconds", millis() / 1000);
        }
        
        // Handle low memory condition
        if (currentHeap < 10000) { // Less than 10KB
            handleLowMemory();
        }
    }
}

// Handle low memory situations
void handleLowMemory() {
    LOG_W("LOW MEMORY WARNING!");
    LOG_WF("Free heap: %lu bytes", ESP.getFreeHeap());
    
    // Có thể thêm logic cleanup hoặc restart nếu cần
    if (ESP.getFreeHeap() < 5000) { // Critical threshold
        LOG_E("Critical memory shortage - restarting system");
        if (mqttManager) {
            mqttManager->publishError("SYSTEM", "Critical memory shortage - restarting");
        }
        delay(1000);
        ESP.restart();
    }
}

// MQTT message handler - Tối ưu hóa
void handleMQTTMessage(String topic, String message) {
    LOG_IF("Processing command: %s", message.c_str());
    
    // Kiểm tra null pointer
    if (!mqttManager) {
        LOG_E("MQTT Manager not initialized");
        return;
    }
    
    if (topic == mqttManager->getControlTopic()) {
        handleSystemCommands(message);
    } else {
        LOG_WF("Unknown topic: %s", topic.c_str());
    }
}

// WiFi status change handler
void handleWiFiStatusChange(WiFiStatus status) {
    switch (status) {
        case WIFI_CONNECTED:
            LOG_I("WiFi connected event");
            break;
        case WIFI_DISCONNECTED:
            LOG_W("WiFi disconnected event");
            break;
        case WIFI_FAILED:
            LOG_E("WiFi connection failed event");
            break;
        default:
            break;
    }
}

// MQTT status change handler
void handleMQTTStatusChange(MQTTConnectionStatus status) {
    switch (status) {
        case MQTTConnectionStatus::CONNECTED:
            LOG_I("MQTT connected event");
            sendSystemStatus();
            break;
        case MQTTConnectionStatus::DISCONNECTED:
            LOG_W("MQTT disconnected event");
            break;
        case MQTTConnectionStatus::FAILED:
            LOG_E("MQTT connection failed event");
            break;
        default:
            break;
    }
}

// System command handler - Sửa pointer access
void handleSystemCommands(const String& command) {
    if (command == "restart") {
        LOG_I("Received restart command");
        if (mqttManager) {
            mqttManager->publishStatus("restarting", "Device restart requested");
        }
        delay(1000);
        ESP.restart();
    } 
    else if (command == "status") {
        LOG_I("Received status request command");
        sendSystemStatus();
    }
    else if (command == "reset_wifi") {
        LOG_I("Received WiFi reset command");
        if (wifiManager) {
            wifiManager->forceReconnect();
        }
    }
    else if (command == "reset_mqtt") {
        LOG_I("Received MQTT reset command");
        if (mqttManager) {
            mqttManager->reset();
        }
    }
    else if (command == "debug_sensors") {
        LOG_I("Received sensor debug command");
        if (tempSensor) tempSensor->printDebugInfo();
        if (lightSensor) lightSensor->printDebugInfo();
    }
    else if (command == "system_info") {
        LOG_I("Received system info request");
        Logger::printSystemInfo();
        if (wifiManager) wifiManager->printNetworkInfo();
        if (mqttManager) mqttManager->printDiagnostics();
    }
    else if (command == "memory_info") {
        LOG_I("Memory information:");
        LOG_IF("Free heap: %lu bytes", ESP.getFreeHeap());
        LOG_IF("Minimum heap: %lu bytes", minFreeHeap);
        LOG_IF("Heap fragmentation: %.1f%%", 
               100.0 - (float)ESP.getMaxAllocHeap() * 100.0 / ESP.getFreeHeap());
    }
    else if (command == "performance_report") {
        LOG_I("Generating performance report");
        PerformanceMonitor::printPerformanceReport();
    }
    else if (command == "system_stats") {
        LOG_I("System statistics");
        PerformanceMonitor::printSystemStats();
    }
    else if (command == "reset_stats") {
        LOG_I("Resetting performance statistics");
        PerformanceMonitor::resetStats();
    }
    else {
        LOG_WF("Unknown command: %s", command.c_str());
    }
}

// Send system status - Sửa pointer access
void sendSystemStatus() {
    if (!wifiManager || !mqttManager || !tempSensor) {
        LOG_E("Required objects not initialized for status update");
        return;
    }
    
    String statusPayload = JsonHelper::createStatusData(
        deviceId,
        "online",
        wifiManager->getRSSI(),
        ESP.getFreeHeap(),
        millis(),
        tempSensor->getDeviceCount(),
        "BH1750"
    );
    
    mqttManager->publishStatus("online", statusPayload);
    LOG_I("System status sent");
}

// Read sensors and send data - Tối ưu hóa
void readAndSendSensorData() {
    if (millis() - lastSensorRead < SENSOR_READ_INTERVAL) {
        return; // Not time to read yet
    }
    
    // Kiểm tra objects đã được khởi tạo
    if (!tempSensor || !lightSensor || !mqttManager || !wifiManager) {
        LOG_E("Sensors or managers not initialized");
        return;
    }
    
    lastSensorRead = millis();
    
    LOG_I("=== READING SENSORS ===");
    
    // Read temperature sensor
    float temperature = tempSensor->readTemperature();
    bool tempValid = tempSensor->isDataValid(temperature);
    
    if (tempValid) {
        LOG_IF("Temperature: %.2f°C", temperature);
    } else {
        LOG_E("Invalid temperature reading");
    }
    
    // Read light sensor
    float lightLevel = lightSensor->readLightLevel();
    bool lightValid = lightSensor->isDataValid(lightLevel);
    
    if (lightValid) {
        LOG_IF("Light: %.2f lux", lightLevel);
    } else {
        LOG_E("Invalid light reading");
    }
    
    // Send data if at least one sensor is valid
    if (tempValid || lightValid) {
        String sensorData = JsonHelper::createSensorData(
            deviceId,
            temperature,
            tempValid,
            lightLevel,
            lightValid,
            wifiManager->getRSSI(),
            ESP.getFreeHeap()
        );
        
        if (mqttManager->publishSensorData(sensorData)) {
            LOG_I("✓ Sensor data sent successfully");
        } else {
            LOG_E("✗ Failed to send sensor data");
        }
    } else {
        LOG_W("All sensors invalid - no data sent");
        
        // Thử reset sensors nếu liên tục thất bại
        static int consecutiveFailures = 0;
        consecutiveFailures++;
        PerformanceMonitor::recordSensorError();
        
        if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
            LOG_W("Too many consecutive sensor failures - attempting reset");
            if (tempSensor) tempSensor->reset();
            if (lightSensor) lightSensor->reset();
            consecutiveFailures = 0;
        }
    }
    
    LOG_I("======================");
}

void setup() {
    // Initialize logger
    Logger::begin(SERIAL_BAUD_RATE);
    
    Logger::printSeparator('=', 60);
    Logger::printHeader("ESP32 SENSOR STATION v2.0.1");
    Logger::printHeader("Optimized Performance Architecture");
    Logger::printSeparator('=', 60);
    
    // Initialize performance monitor
    PerformanceMonitor::begin();
    
    // Generate device ID
    generateDeviceId();
    Logger::setDeviceId(deviceId);
    Logger::printSystemInfo();
    
    // Initialize dynamic objects
    initializeObjects();
    
    // Initialize sensors
    LOG_I("=== INITIALIZING SENSORS ===");
    
    // Initialize temperature sensor
    if (tempSensor && tempSensor->begin()) {
        LOG_I("✓ Temperature sensor initialized");
    } else {
        LOG_E("✗ Temperature sensor initialization failed");
        PerformanceMonitor::recordSensorError();
    }
    
    // Initialize light sensor
    if (lightSensor && lightSensor->begin()) {
        LOG_I("✓ Light sensor initialized");
    } else {
        LOG_E("✗ Light sensor initialization failed");
        PerformanceMonitor::recordSensorError();
    }
    
    // Initialize WiFi
    LOG_I("=== INITIALIZING CONNECTIVITY ===");
    if (wifiManager) {
        wifiManager->setEventCallback(handleWiFiStatusChange);
        
        if (wifiManager->begin()) {
            LOG_I("✓ WiFi connected successfully");
            wifiManager->printNetworkInfo();
        } else {
            LOG_E("✗ WiFi connection failed");
            PerformanceMonitor::recordWiFiReconnect();
            delay(5000);
            ESP.restart();
        }
    }
    
    // Initialize MQTT với deviceId
    mqttManager = new MQTTManager(MQTT_SERVER, MQTT_PORT, deviceId);
    if (mqttManager) {
        mqttManager->setCredentials(MQTT_USER, MQTT_PASSWORD);
        mqttManager->setMessageCallback(handleMQTTMessage);
        mqttManager->setStatusCallback(handleMQTTStatusChange);
        
        if (mqttManager->begin()) {
            LOG_I("✓ MQTT manager initialized");
            if (mqttManager->connect()) {
                LOG_I("✓ MQTT connected successfully");
            } else {
                LOG_W("MQTT connection will retry automatically");
            }
        } else {
            LOG_E("✗ MQTT manager initialization failed");
            PerformanceMonitor::recordMQTTReconnect();
        }
    }
    
    // System initialization complete
    systemInitialized = true;
    
    Logger::printSeparator('=', 60);
    LOG_I("✓ SYSTEM INITIALIZATION COMPLETE");
    LOG_IF("Device ID: %s", deviceId.c_str());
    LOG_IF("Free Heap: %d bytes", ESP.getFreeHeap());
    minFreeHeap = ESP.getFreeHeap();
    Logger::printSeparator('=', 60);
    
    // Send initial status
    delay(2000);
    sendSystemStatus();
}

void loop() {
    // Start performance measurement
    PerformanceMonitor::startLoop();
    
    // Update performance monitor
    PerformanceMonitor::update();
    
    // Update connectivity managers - Kiểm tra null pointer
    if (wifiManager) wifiManager->update();
    if (mqttManager) mqttManager->update();
    
    // Check WiFi connection
    if (!wifiManager || !wifiManager->isConnected()) {
        LOG_W("WiFi disconnected - attempting reconnection");
        PerformanceMonitor::recordWiFiReconnect();
        delay(1000);
        return;
    }
    
    // Read and send sensor data
    readAndSendSensorData();
    
    // Send periodic status updates
    if (millis() - lastStatusUpdate > STATUS_UPDATE_INTERVAL) {
        lastStatusUpdate = millis();
        sendSystemStatus();
    }
    
    // End performance measurement
    PerformanceMonitor::endLoop();
    
    // Small delay to prevent watchdog reset
    delay(100);
}