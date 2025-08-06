#include "Logger.h"
#include <stdarg.h>

LogLevel Logger::currentLevel = LOG_INFO;
bool Logger::initialized = false;
String Logger::deviceId = "";

void Logger::begin(int baudRate) {
    if (!initialized) {
        Serial.begin(baudRate);
        delay(1000);
        initialized = true;
        
        printSeparator();
        printHeader("LOGGER INITIALIZED");
        infof("Serial baud rate: %d", baudRate);
        printSeparator();
    }
}

void Logger::setLevel(LogLevel level) {
    currentLevel = level;
    infof("Log level set to: %s", getLevelString(level).c_str());
}

void Logger::setDeviceId(const String& id) {
    deviceId = id;
    infof("Device ID set to: %s", id.c_str());
}

String Logger::getLevelString(LogLevel level) {
    switch (level) {
        case LOG_DEBUG: return "DEBUG";
        case LOG_INFO: return "INFO";
        case LOG_WARNING: return "WARN";
        case LOG_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

String Logger::getTimestamp() {
    unsigned long ms = millis();
    unsigned long seconds = ms / 1000;
    unsigned long minutes = seconds / 60;
    unsigned long hours = minutes / 60;
    
    ms %= 1000;
    seconds %= 60;
    minutes %= 60;
    hours %= 24;
    
    char timestamp[32];
    sprintf(timestamp, "%02lu:%02lu:%02lu.%03lu", hours, minutes, seconds, ms);
    return String(timestamp);
}

void Logger::debug(const String& message) {
    if (currentLevel <= LOG_DEBUG && initialized) {
        Serial.printf("[%s] [DEBUG] %s\n", getTimestamp().c_str(), message.c_str());
    }
}

void Logger::info(const String& message) {
    if (currentLevel <= LOG_INFO && initialized) {
        Serial.printf("[%s] [INFO ] %s\n", getTimestamp().c_str(), message.c_str());
    }
}

void Logger::warning(const String& message) {
    if (currentLevel <= LOG_WARNING && initialized) {
        Serial.printf("[%s] [WARN ] %s\n", getTimestamp().c_str(), message.c_str());
    }
}

void Logger::error(const String& message) {
    if (currentLevel <= LOG_ERROR && initialized) {
        Serial.printf("[%s] [ERROR] %s\n", getTimestamp().c_str(), message.c_str());
    }
}

void Logger::printSeparator(char character, int length) {
    if (initialized) {
        for (int i = 0; i < length; i++) {
            Serial.print(character);
        }
        Serial.println();
    }
}

void Logger::printHeader(const String& title) {
    if (initialized) {
        int padding = (50 - title.length()) / 2;
        String header = "";
        for (int i = 0; i < padding; i++) header += " ";
        header += title;
        Serial.println(header);
    }
}

void Logger::printSystemInfo() {
    if (initialized) {
        printSeparator();
        printHeader("SYSTEM INFORMATION");
        infof("Chip Model: %s", ESP.getChipModel());
        infof("Chip Revision: %d", ESP.getChipRevision());
        infof("CPU Frequency: %d MHz", ESP.getCpuFreqMHz());
        infof("Free Heap: %d bytes", ESP.getFreeHeap());
        infof("Flash Size: %d bytes", ESP.getFlashChipSize());
        infof("SDK Version: %s", ESP.getSdkVersion());
        if (deviceId.length() > 0) {
            infof("Device ID: %s", deviceId.c_str());
        }
        printSeparator();
    }
}

void Logger::printWiFiInfo() {
    if (initialized && WiFi.status() == WL_CONNECTED) {
        printSeparator();
        printHeader("WIFI INFORMATION");
        infof("SSID: %s", WiFi.SSID().c_str());
        infof("IP Address: %s", WiFi.localIP().toString().c_str());
        infof("Gateway: %s", WiFi.gatewayIP().toString().c_str());
        infof("DNS: %s", WiFi.dnsIP().toString().c_str());
        infof("RSSI: %d dBm", WiFi.RSSI());
        infof("MAC Address: %s", WiFi.macAddress().c_str());
        printSeparator();
    }
}

void Logger::debugf(const char* format, ...) {
    if (currentLevel <= LOG_DEBUG && initialized) {
        va_list args;
        va_start(args, format);
        char buffer[512];
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        debug(String(buffer));
    }
}

void Logger::infof(const char* format, ...) {
    if (currentLevel <= LOG_INFO && initialized) {
        va_list args;
        va_start(args, format);
        char buffer[512];
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        info(String(buffer));
    }
}

void Logger::warningf(const char* format, ...) {
    if (currentLevel <= LOG_WARNING && initialized) {
        va_list args;
        va_start(args, format);
        char buffer[512];
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        warning(String(buffer));
    }
}

void Logger::errorf(const char* format, ...) {
    if (currentLevel <= LOG_ERROR && initialized) {
        va_list args;
        va_start(args, format);
        char buffer[512];
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        error(String(buffer));
    }
}
