#include "WiFiManager.h"

WiFiManager::WiFiManager(const String& ssid, const String& password) 
    : ssid(ssid), password(password), currentStatus(WIFI_DISCONNECTED),
      lastConnectAttempt(0), connectAttempts(0), connectionStartTime(0),
      eventCallback(nullptr), timeoutMs(WIFI_TIMEOUT_MS), rssi(0) {
}

bool WiFiManager::begin() {
    LOG_I("Initializing WiFi Manager...");
    
    // Set WiFi mode
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.persistent(true);
    
    // Get MAC address
    macAddress = WiFi.macAddress();
    LOG_IF("MAC Address: %s", macAddress.c_str());
    
    return connect();
}

bool WiFiManager::connect() {
    if (currentStatus == WIFI_CONNECTING) {
        LOG_W("Already attempting to connect");
        return false;
    }
    
    LOG_I("=== WIFI CONNECTION ===");
    LOG_IF("SSID: %s", ssid.c_str());
    LOG_I("Connecting...");
    
    currentStatus = WIFI_CONNECTING;
    connectAttempts = 0;
    connectionStartTime = millis();
    onStatusChanged(WIFI_CONNECTING);
    
    WiFi.begin(ssid.c_str(), password.c_str());
    
    return waitForConnection(timeoutMs);
}

bool WiFiManager::waitForConnection(unsigned long timeout) {
    unsigned long startTime = millis();
    
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < timeout) {
        delay(500);
        connectAttempts++;
        LOG_D(".");
        
        if (connectAttempts % 10 == 0) {
            LOG_IF("Attempt %d, elapsed: %lu ms", connectAttempts, millis() - startTime);
        }
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        currentStatus = WIFI_CONNECTED;
        updateNetworkInfo();
        onStatusChanged(WIFI_CONNECTED);
        
        LOG_I("✓ WiFi connected successfully!");
        printNetworkInfo();
        return true;
    } else {
        currentStatus = WIFI_FAILED;
        onStatusChanged(WIFI_FAILED);
        
        LOG_E("✗ WiFi connection failed!");
        LOG_EF("Attempts: %d, Timeout: %lu ms", connectAttempts, timeout);
        
        // Print diagnostic info
        printDiagnostics();
        return false;
    }
}

bool WiFiManager::reconnect() {
    LOG_I("Attempting WiFi reconnection...");
    
    if (currentStatus == WIFI_CONNECTING) {
        return false;
    }
    
    disconnect();
    delay(1000);
    
    return connect();
}

void WiFiManager::disconnect() {
    LOG_I("Disconnecting WiFi...");
    WiFi.disconnect(true);
    currentStatus = WIFI_DISCONNECTED;
    onStatusChanged(WIFI_DISCONNECTED);
}

bool WiFiManager::isConnected() {
    return (WiFi.status() == WL_CONNECTED && currentStatus == WIFI_CONNECTED);
}

WiFiStatus WiFiManager::getStatus() {
    // Update status based on actual WiFi state
    if (WiFi.status() == WL_CONNECTED && currentStatus != WIFI_CONNECTED) {
        currentStatus = WIFI_CONNECTED;
        updateNetworkInfo();
        onStatusChanged(WIFI_CONNECTED);
    } else if (WiFi.status() != WL_CONNECTED && currentStatus == WIFI_CONNECTED) {
        currentStatus = WIFI_DISCONNECTED;
        onStatusChanged(WIFI_DISCONNECTED);
    }
    
    return currentStatus;
}

String WiFiManager::getStatusString() {
    switch (getStatus()) {
        case WIFI_DISCONNECTED: return "Disconnected";
        case WIFI_CONNECTING: return "Connecting";
        case WIFI_CONNECTED: return "Connected";
        case WIFI_FAILED: return "Failed";
        default: return "Unknown";
    }
}

int WiFiManager::getRSSI() {
    if (isConnected()) {
        rssi = WiFi.RSSI();
    }
    return rssi;
}

String WiFiManager::getSignalQuality() {
    int rssiValue = getRSSI();
    
    if (rssiValue >= -50) return "Excellent";
    else if (rssiValue >= -60) return "Good";
    else if (rssiValue >= -70) return "Fair";
    else if (rssiValue >= -80) return "Weak";
    else return "Very Weak";
}

bool WiFiManager::hasInternetConnection() {
    if (!isConnected()) return false;
    
    WiFiClient client;
    if (client.connect("google.com", 80)) {
        client.stop();
        return true;
    }
    return false;
}

void WiFiManager::setCredentials(const String& newSsid, const String& newPassword) {
    ssid = newSsid;
    password = newPassword;
    LOG_IF("WiFi credentials updated - SSID: %s", ssid.c_str());
}

void WiFiManager::setTimeout(unsigned long timeoutMs) {
    this->timeoutMs = timeoutMs;
    LOG_IF("WiFi timeout set to: %lu ms", timeoutMs);
}

void WiFiManager::update() {
    // Check connection status periodically
    static unsigned long lastCheck = 0;
    if (millis() - lastCheck > 5000) { // Check every 5 seconds
        getStatus(); // This updates the status
        lastCheck = millis();
    }
    
    // Handle connection timeout
    if (currentStatus == WIFI_CONNECTING) {
        if (millis() - connectionStartTime > timeoutMs) {
            handleConnectionTimeout();
        }
    }
}

void WiFiManager::printNetworkInfo() {
    if (!isConnected()) {
        LOG_W("WiFi not connected - cannot show network info");
        return;
    }
    
    LOG_I("=== NETWORK INFORMATION ===");
    LOG_IF("SSID: %s", WiFi.SSID().c_str());
    LOG_IF("IP Address: %s", WiFi.localIP().toString().c_str());
    LOG_IF("Gateway: %s", WiFi.gatewayIP().toString().c_str());
    LOG_IF("DNS: %s", WiFi.dnsIP().toString().c_str());
    LOG_IF("Subnet Mask: %s", WiFi.subnetMask().toString().c_str());
    LOG_IF("MAC Address: %s", WiFi.macAddress().c_str());
    LOG_IF("RSSI: %d dBm (%s)", getRSSI(), getSignalQuality().c_str());
    LOG_IF("Channel: %d", WiFi.channel());
    LOG_I("===========================");
}

void WiFiManager::printDiagnostics() {
    LOG_I("=== WIFI DIAGNOSTICS ===");
    LOG_IF("WiFi Status: %d", WiFi.status());
    LOG_IF("Manager Status: %s", getStatusString().c_str());
    LOG_IF("Connect Attempts: %d", connectAttempts);
    LOG_IF("Last Attempt: %lu ms ago", millis() - lastConnectAttempt);
    
    switch (WiFi.status()) {
        case WL_NO_SHIELD:
            LOG_E("WiFi shield not present");
            break;
        case WL_IDLE_STATUS:
            LOG_I("WiFi is idle");
            break;
        case WL_NO_SSID_AVAIL:
            LOG_E("SSID not available");
            break;
        case WL_SCAN_COMPLETED:
            LOG_I("WiFi scan completed");
            break;
        case WL_CONNECTED:
            LOG_I("WiFi connected");
            break;
        case WL_CONNECT_FAILED:
            LOG_E("WiFi connection failed");
            break;
        case WL_CONNECTION_LOST:
            LOG_E("WiFi connection lost");
            break;
        case WL_DISCONNECTED:
            LOG_I("WiFi disconnected");
            break;
        default:
            LOG_WF("Unknown WiFi status: %d", WiFi.status());
            break;
    }
    LOG_I("========================");
}

bool WiFiManager::pingGateway() {
    // Simple connectivity test to gateway
    if (!isConnected()) return false;
    
    WiFiClient client;
    IPAddress gateway = WiFi.gatewayIP();
    
    // Try to connect to gateway on port 80
    return client.connect(gateway, 80);
}

bool WiFiManager::testDNS() {
    if (!isConnected()) return false;
    
    // Try to resolve a known domain
    IPAddress result;
    return WiFi.hostByName("google.com", result);
}

void WiFiManager::reset() {
    LOG_I("Resetting WiFi Manager...");
    disconnect();
    WiFi.mode(WIFI_OFF);
    delay(1000);
    WiFi.mode(WIFI_STA);
    currentStatus = WIFI_DISCONNECTED;
    connectAttempts = 0;
    lastConnectAttempt = 0;
}

void WiFiManager::forceReconnect() {
    LOG_I("Force reconnecting WiFi...");
    reset();
    delay(2000);
    begin();
}

void WiFiManager::setEventCallback(WiFiEventCallback callback) {
    eventCallback = callback;
}

void WiFiManager::updateNetworkInfo() {
    if (isConnected()) {
        localIP = WiFi.localIP();
        gatewayIP = WiFi.gatewayIP();
        dnsIP = WiFi.dnsIP();
        rssi = WiFi.RSSI();
    }
}

void WiFiManager::onStatusChanged(WiFiStatus newStatus) {
    if (eventCallback) {
        eventCallback(newStatus);
    }
}

void WiFiManager::handleConnectionTimeout() {
    LOG_E("WiFi connection timeout!");
    currentStatus = WIFI_FAILED;
    onStatusChanged(WIFI_FAILED);
}
