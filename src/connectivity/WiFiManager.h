#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include "../config/Config.h"
#include "../utils/Logger.h"

enum WiFiStatus {
    WIFI_DISCONNECTED = 0,
    WIFI_CONNECTING = 1,
    WIFI_CONNECTED = 2,
    WIFI_FAILED = 3
};

class WiFiManager {
private:
    String ssid;                           // WiFi SSID
    String password;                // WiFi password    
    WiFiStatus currentStatus;           // 
    unsigned long lastConnectAttempt;
    int connectAttempts;
    unsigned long connectionStartTime;
    
    // Network info
    IPAddress localIP;
    IPAddress gatewayIP;
    IPAddress dnsIP;
    String macAddress;
    int rssi;
    
public:
    WiFiManager(const String& ssid, const String& password);
    
    // Connection management
    bool begin();
    bool connect();
    bool reconnect();
    void disconnect();
    
    // Status checking
    bool isConnected();
    WiFiStatus getStatus();
    String getStatusString();
    
    // Network information
    IPAddress getLocalIP() const { return localIP; }
    IPAddress getGatewayIP() const { return gatewayIP; }
    IPAddress getDNSIP() const { return dnsIP; }
    String getMacAddress() const { return macAddress; }
    int getRSSI();
    String getSSID() const { return ssid; }
    
    // Connection quality
    String getSignalQuality();
    bool hasInternetConnection();
    
    // Configuration
    void setCredentials(const String& newSsid, const String& newPassword);
    void setTimeout(unsigned long timeoutMs);
    
    // Event handling
    void update(); // Call in main loop
    
    // Network diagnostics
    void printNetworkInfo();
    void printDiagnostics();
    bool pingGateway();
    bool testDNS();
    
    // Reset and recovery
    void reset();
    void forceReconnect();
    
    // Callbacks (optional)
    typedef void (*WiFiEventCallback)(WiFiStatus status);
    void setEventCallback(WiFiEventCallback callback);
    
private:
    WiFiEventCallback eventCallback;
    unsigned long timeoutMs;
    
    void updateNetworkInfo();
    void onStatusChanged(WiFiStatus newStatus);
    bool waitForConnection(unsigned long timeout);
    void handleConnectionTimeout();
};

#endif
