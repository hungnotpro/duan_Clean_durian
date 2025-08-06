#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "../config/Config.h"
#include "../utils/Logger.h"
#include "../utils/JsonHelper.h"

// MQTT connection status enum to avoid conflicts with PubSubClient
enum class MQTTConnectionStatus : uint8_t {
    DISCONNECTED = 0,
    CONNECTING = 1,
    CONNECTED = 2,
    FAILED = 3
};

class MQTTManager {
private:
    WiFiClientSecure* wifiClient;
    PubSubClient* mqttClient;
    
    String server;     // MQTT server address
    int port;          // MQTT server port
    String username;   // MQTT username
    String password;   // MQTT password
    String clientId;   // MQTT client ID
    String deviceId;   // Device ID
    
    MQTTConnectionStatus currentStatus;
    unsigned long lastConnectionAttempt;
    unsigned long lastMessageTime;
    int connectionAttempts;
    
    // Topics
    String dataTopic;
    String controlTopic;
    String statusTopic;
    String errorTopic;
    
    // Callbacks
    typedef void (*MessageCallback)(String topic, String message);
    MessageCallback messageCallback;
    
    typedef void (*StatusCallback)(MQTTConnectionStatus status);
    StatusCallback statusCallback;
    
public:
    MQTTManager(const String& server, int port, const String& deviceId);
    ~MQTTManager();
    
    // Connection management
    bool begin();
    bool connect();
    bool reconnect();
    void disconnect();
    
    // Status checking
    bool isConnected();
    MQTTConnectionStatus getStatus();
    String getStatusString();
    
    // Publishing
    bool publishSensorData(const String& jsonData);
    bool publishStatus(const String& status, const String& message = "");
    bool publishError(const String& errorType, const String& errorMessage);
    bool publish(const String& topic, const String& payload, bool retained = false);
    
    // Subscription
    bool subscribe(const String& topic);
    bool unsubscribe(const String& topic);
    
    // Configuration
    void setCredentials(const String& user, const String& pass);
    void setClientId(const String& id);
    void setKeepAlive(int keepAlive);
    void setSocketTimeout(int timeout);
    
    // SSL/TLS configuration
    void setInsecure();
    void setCACert(const char* rootCA);
    
    // Event handling
    void update(); // Call in main loop
    void setMessageCallback(MessageCallback callback);
    void setStatusCallback(StatusCallback callback);
    
    // Topic management
    String getDataTopic() const { return dataTopic; }
    String getControlTopic() const { return controlTopic; }
    String getStatusTopic() const { return statusTopic; }
    String getErrorTopic() const { return errorTopic; }
    
    void setTopics(const String& dataTopicSuffix, const String& controlTopicSuffix, 
                   const String& statusTopicSuffix, const String& errorTopicSuffix = "error");
    
    // Diagnostics
    void printDiagnostics();
    bool testConnection();
    
    // Reset and recovery
    void reset();
    
    // Message queuing (simple)
    bool hasQueuedMessages();
    void processMessageQueue();
    
private:
    // Message queue
    struct QueuedMessage {
        String topic;
        String payload;
        bool retained;
        unsigned long timestamp;
    };
    
    static const int MAX_QUEUE_SIZE = 10;
    QueuedMessage messageQueue[MAX_QUEUE_SIZE];
    int queueHead;
    int queueTail;
    int queueSize;
    
    // Internal methods
    bool attemptConnection();
    void onMessageReceived(char* topic, byte* payload, unsigned int length);
    void onStatusChanged(MQTTConnectionStatus newStatus);
    String generateClientId();
    void setupTopics();
    bool addToQueue(const String& topic, const String& payload, bool retained);
    void handleConnectionError(int errorCode);
    
    // Static callback wrapper
    static void messageCallbackWrapper(char* topic, byte* payload, unsigned int length);
    static MQTTManager* instance; // For static callback
};

#endif
