#include <Arduino.h>
#include "MQTTManager.h"

// Static instance for callback
MQTTManager* MQTTManager::instance = nullptr;

MQTTManager::MQTTManager(const String& server, int port, const String& deviceId) 
    : server(server), port(port), deviceId(deviceId), currentStatus(MQTTConnectionStatus::DISCONNECTED),
      lastConnectionAttempt(0), lastMessageTime(0), connectionAttempts(0),
      messageCallback(nullptr), statusCallback(nullptr),
      queueHead(0), queueTail(0), queueSize(0) {
    
    // Set static instance for callbacks
    instance = this;
    
    // Initialize WiFi client
    wifiClient = new WiFiClientSecure();
    if (!wifiClient) {
        LOG_E("Failed to create WiFi client");
        return;
    }
    
    // Initialize MQTT client
    mqttClient = new PubSubClient(*wifiClient);
    if (!mqttClient) {
        LOG_E("Failed to create MQTT client");
        return;
    }
    
    // Generate client ID
    clientId = generateClientId();
    
    // Setup topics
    setupTopics();
}

MQTTManager::~MQTTManager() {
    if (mqttClient) delete mqttClient;
    if (wifiClient) delete wifiClient;
}

bool MQTTManager::begin() {
    LOG_I("Initializing MQTT Manager...");
    
    if (!wifiClient || !mqttClient) {
        LOG_E("MQTT client not properly initialized");
        return false;
    }
    
    // Configure MQTT client
    mqttClient->setServer(server.c_str(), port);
    mqttClient->setCallback(messageCallbackWrapper);
    mqttClient->setKeepAlive(MQTT_KEEPALIVE_SEC);
    mqttClient->setSocketTimeout(MQTT_SOCKET_TIMEOUT_SEC);
    
    // Set SSL configuration
    setInsecure(); // Use insecure connection for now
    
    LOG_IF("MQTT Server: %s:%d", server.c_str(), port);
    LOG_IF("Client ID: %s", clientId.c_str());
    LOG_IF("Device ID: %s", deviceId.c_str());
    
    return true;
}

bool MQTTManager::connect() {
    if (currentStatus == MQTTConnectionStatus::CONNECTING) {
        LOG_W("Already attempting MQTT connection");
        return false;
    }
    
    LOG_I("=== MQTT CONNECTION ===");
    currentStatus = MQTTConnectionStatus::CONNECTING;
    connectionAttempts = 0;
    onStatusChanged(MQTTConnectionStatus::CONNECTING);
    
    return attemptConnection();
}

bool MQTTManager::attemptConnection() {
    if (connectionAttempts >= MQTT_MAX_ATTEMPTS) {
        LOG_E("Maximum MQTT connection attempts reached");
        currentStatus = MQTTConnectionStatus::FAILED;
        onStatusChanged(MQTTConnectionStatus::FAILED);
        return false;
    }
    
    connectionAttempts++;
    lastConnectionAttempt = millis();
    
    LOG_IF("MQTT connection attempt %d/%d", connectionAttempts, MQTT_MAX_ATTEMPTS);
    LOG_IF("Server: %s:%d", server.c_str(), port);
    LOG_IF("Client ID: %s", clientId.c_str());
    
    // Attempt connection
    bool connected = mqttClient->connect(clientId.c_str(), username.c_str(), password.c_str());
    
    if (connected) {
        currentStatus = MQTTConnectionStatus::CONNECTED;
        connectionAttempts = 0;
        onStatusChanged(MQTTConnectionStatus::CONNECTED);
        
        LOG_I("✓ MQTT connected successfully!");
        
        // Subscribe to control topic
        if (subscribe(controlTopic)) {
            LOG_IF("✓ Subscribed to: %s", controlTopic.c_str());
        } else {
            LOG_EF("✗ Failed to subscribe to: %s", controlTopic.c_str());
        }
        
        // Publish online status
        publishStatus("online", "Device connected");
        
        // Process any queued messages
        processMessageQueue();
        
        return true;
    } else {
        currentStatus = MQTTConnectionStatus::FAILED;
        int errorCode = mqttClient->state();
        handleConnectionError(errorCode);
        onStatusChanged(MQTTConnectionStatus::FAILED);
        return false;
    }
}

bool MQTTManager::reconnect() {
    if (currentStatus == MQTTConnectionStatus::CONNECTING) {
        return false;
    }
    
    // Reset connection attempts for reconnect
    connectionAttempts = 0;
    
    LOG_I("Attempting MQTT reconnection...");
    return connect();
}

void MQTTManager::disconnect() {
    if (mqttClient && mqttClient->connected()) {
        // Publish offline status before disconnecting
        publishStatus("offline", "Device disconnecting");
        mqttClient->disconnect();
    }
    
    currentStatus = MQTTConnectionStatus::DISCONNECTED;
    onStatusChanged(MQTTConnectionStatus::DISCONNECTED);
    LOG_I("MQTT disconnected");
}

bool MQTTManager::isConnected() {
    bool clientConnected = mqttClient && mqttClient->connected();
    
    if (!clientConnected && currentStatus == MQTTConnectionStatus::CONNECTED) {
        currentStatus = MQTTConnectionStatus::DISCONNECTED;
        onStatusChanged(MQTTConnectionStatus::DISCONNECTED);
    }
    
    return clientConnected;
}

MQTTConnectionStatus MQTTManager::getStatus() {
    // Update status based on actual client state
    if (mqttClient) {
        if (mqttClient->connected() && currentStatus != MQTTConnectionStatus::CONNECTED) {
            currentStatus = MQTTConnectionStatus::CONNECTED;
            onStatusChanged(MQTTConnectionStatus::CONNECTED);
        } else if (!mqttClient->connected() && currentStatus == MQTTConnectionStatus::CONNECTED) {
            currentStatus = MQTTConnectionStatus::DISCONNECTED;
            onStatusChanged(MQTTConnectionStatus::DISCONNECTED);
        }
    }
    
    return currentStatus;
}

String MQTTManager::getStatusString() {
    switch (getStatus()) {
        case MQTTConnectionStatus::DISCONNECTED: return "Disconnected";
        case MQTTConnectionStatus::CONNECTING: return "Connecting";
        case MQTTConnectionStatus::CONNECTED: return "Connected";
        case MQTTConnectionStatus::FAILED: return "Failed";
        default: return "Unknown";
    }
}

bool MQTTManager::publishSensorData(const String& jsonData) {
    return publish(dataTopic, jsonData);
}

bool MQTTManager::publishStatus(const String& status, const String& message) {
    String payload = JsonHelper::createStatusData(
        deviceId, status, 0, ESP.getFreeHeap(), millis(), 0, "BH1750"
    );
    
    if (!message.isEmpty()) {
        // Add message to JSON
        payload = payload.substring(0, payload.length() - 1); // Remove closing brace
        payload += ",\"message\":\"" + JsonHelper::escapeJsonString(message) + "\"}";
    }
    
    return publish(statusTopic, payload);
}

bool MQTTManager::publishError(const String& errorType, const String& errorMessage) {
    String payload = JsonHelper::createErrorData(deviceId, errorType, errorMessage, millis());
    return publish(errorTopic, payload);
}

bool MQTTManager::publish(const String& topic, const String& payload, bool retained) {
    if (!isConnected()) {
        LOG_W("MQTT not connected - adding to queue");
        return addToQueue(topic, payload, retained);
    }
    
    bool success = mqttClient->publish(topic.c_str(), payload.c_str(), retained);
    
    if (success) {
        lastMessageTime = millis();
        LOG_DF("✓ Published to %s: %s", topic.c_str(), payload.c_str());
    } else {
        LOG_EF("✗ Failed to publish to %s", topic.c_str());
        // Add to queue for retry
        addToQueue(topic, payload, retained);
    }
    
    return success;
}

bool MQTTManager::subscribe(const String& topic) {
    if (!isConnected()) {
        LOG_EF("Cannot subscribe to %s - not connected", topic.c_str());
        return false;
    }
    
    return mqttClient->subscribe(topic.c_str());
}

bool MQTTManager::unsubscribe(const String& topic) {
    if (!isConnected()) {
        return false;
    }
    
    return mqttClient->unsubscribe(topic.c_str());
}

void MQTTManager::setCredentials(const String& user, const String& pass) {
    username = user;
    password = pass;
    LOG_IF("MQTT credentials updated - User: %s", user.c_str());
}

void MQTTManager::setClientId(const String& id) {
    clientId = id;
    LOG_IF("MQTT client ID set to: %s", id.c_str());
}

void MQTTManager::setKeepAlive(int keepAlive) {
    if (mqttClient) {
        mqttClient->setKeepAlive(keepAlive);
        LOG_IF("MQTT keep alive set to: %d seconds", keepAlive);
    }
}

void MQTTManager::setSocketTimeout(int timeout) {
    if (mqttClient) {
        mqttClient->setSocketTimeout(timeout);
        LOG_IF("MQTT socket timeout set to: %d seconds", timeout);
    }
}

void MQTTManager::setInsecure() {
    if (wifiClient) {
        wifiClient->setInsecure();
        LOG_I("MQTT SSL set to insecure mode");
    }
}

void MQTTManager::setCACert(const char* rootCA) {
    if (wifiClient) {
        wifiClient->setCACert(rootCA);
        LOG_I("MQTT CA certificate set");
    }
}

void MQTTManager::update() {
    if (mqttClient && isConnected()) {
        mqttClient->loop();
    }
    
    // Auto-reconnect if disconnected
    if (!isConnected() && currentStatus != MQTTConnectionStatus::CONNECTING) {
        if (millis() - lastConnectionAttempt > MQTT_RECONNECT_INTERVAL) {
            reconnect();
        }
    }
    
    // Process message queue
    if (hasQueuedMessages() && isConnected()) {
        processMessageQueue();
    }
}

void MQTTManager::setMessageCallback(MessageCallback callback) {
    messageCallback = callback;
}

void MQTTManager::setStatusCallback(StatusCallback callback) {
    statusCallback = callback;
}

void MQTTManager::setTopics(const String& dataTopicSuffix, const String& controlTopicSuffix, 
                           const String& statusTopicSuffix, const String& errorTopicSuffix) {
    dataTopic = dataTopicSuffix;
    controlTopic = controlTopicSuffix;
    statusTopic = statusTopicSuffix;
    errorTopic = errorTopicSuffix;
    
    LOG_IF("Topics updated - Data: %s, Control: %s, Status: %s, Error: %s", 
           dataTopic.c_str(), controlTopic.c_str(), statusTopic.c_str(), errorTopic.c_str());
}

String MQTTManager::generateClientId() {
    return deviceId + "-" + String(random(0xffff), HEX);
}

void MQTTManager::setupTopics() {
    dataTopic = String(MQTT_TOPIC_DATA);
    controlTopic = String(MQTT_TOPIC_CONTROL);
    statusTopic = String(MQTT_TOPIC_STATUS) + "/" + deviceId;
    errorTopic = "esp32/error/" + deviceId;
}

void MQTTManager::messageCallbackWrapper(char* topic, byte* payload, unsigned int length) {
    if (instance) {
        instance->onMessageReceived(topic, payload, length);
    }
}

void MQTTManager::onMessageReceived(char* topic, byte* payload, unsigned int length) {
    String message = "";
    for (unsigned int i = 0; i < length; i++) {
        message += (char)payload[i];
    }
    
    String topicStr = String(topic);
    
    LOG_I("=== MQTT MESSAGE RECEIVED ===");
    LOG_IF("Topic: %s", topicStr.c_str());
    LOG_IF("Message: %s", message.c_str());
    LOG_I("============================");
    
    if (messageCallback) {
        messageCallback(topicStr, message);
    }
}

void MQTTManager::onStatusChanged(MQTTConnectionStatus newStatus) {
    if (statusCallback) {
        statusCallback(newStatus);
    }
}

bool MQTTManager::addToQueue(const String& topic, const String& payload, bool retained) {
    if (queueSize >= MAX_QUEUE_SIZE) {
        LOG_W("Message queue full - dropping oldest message");
        // Remove oldest message
        queueHead = (queueHead + 1) % MAX_QUEUE_SIZE;
        queueSize--;
    }
    
    messageQueue[queueTail].topic = topic;
    messageQueue[queueTail].payload = payload;
    messageQueue[queueTail].retained = retained;
    messageQueue[queueTail].timestamp = millis();
    
    queueTail = (queueTail + 1) % MAX_QUEUE_SIZE;
    queueSize++;
    
    LOG_DF("Message queued (%d/%d): %s", queueSize, MAX_QUEUE_SIZE, topic.c_str());
    return true;
}

bool MQTTManager::hasQueuedMessages() {
    return queueSize > 0;
}

void MQTTManager::processMessageQueue() {
    if (queueSize == 0 || !isConnected()) {
        return;
    }
    
    LOG_IF("Processing message queue (%d messages)", queueSize);
    
    while (queueSize > 0 && isConnected()) {
        QueuedMessage& msg = messageQueue[queueHead];
        
        if (mqttClient->publish(msg.topic.c_str(), msg.payload.c_str(), msg.retained)) {
            LOG_DF("✓ Queued message sent: %s", msg.topic.c_str());
            queueHead = (queueHead + 1) % MAX_QUEUE_SIZE;
            queueSize--;
        } else {
            LOG_EF("✗ Failed to send queued message: %s", msg.topic.c_str());
            break; // Stop processing if sending fails
        }
    }
}

void MQTTManager::handleConnectionError(int errorCode) {
    LOG_EF("✗ MQTT connection failed, error code: %d", errorCode);
    
    switch (errorCode) {
        case -4:
            LOG_E("  -> Connection timeout");
            break;
        case -3:
            LOG_E("  -> Connection lost");
            break;
        case -2:
            LOG_E("  -> Connect failed");
            break;
        case -1:
            LOG_E("  -> Disconnected");
            break;
        case 1:
            LOG_E("  -> Bad protocol version");
            break;
        case 2:
            LOG_E("  -> Bad client ID");
            break;
        case 3:
            LOG_E("  -> Server unavailable");
            break;
        case 4:
            LOG_E("  -> Bad credentials");
            break;
        case 5:
            LOG_E("  -> Unauthorized");
            break;
        default:
            LOG_EF("  -> Unknown error: %d", errorCode);
            break;
    }
}

void MQTTManager::printDiagnostics() {
    LOG_I("=== MQTT DIAGNOSTICS ===");
    LOG_IF("Status: %s", getStatusString().c_str());
    LOG_IF("Server: %s:%d", server.c_str(), port);
    LOG_IF("Client ID: %s", clientId.c_str());
    LOG_IF("Connected: %s", isConnected() ? "Yes" : "No");
    LOG_IF("Connection Attempts: %d", connectionAttempts);
    LOG_IF("Last Connection Attempt: %lu ms ago", millis() - lastConnectionAttempt);
    LOG_IF("Last Message Time: %lu ms ago", millis() - lastMessageTime);
    LOG_IF("Queued Messages: %d/%d", queueSize, MAX_QUEUE_SIZE);
    
    if (mqttClient) {
        LOG_IF("Client State: %d", mqttClient->state());
    }
    LOG_I("========================");
}

void MQTTManager::reset() {
    LOG_I("Resetting MQTT Manager...");
    disconnect();
    
    currentStatus = MQTTConnectionStatus::DISCONNECTED;
    connectionAttempts = 0;
    lastConnectionAttempt = 0;
    lastMessageTime = 0;
    
    // Clear message queue
    queueHead = 0;
    queueTail = 0;
    queueSize = 0;
}
