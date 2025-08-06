#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>
#include <WiFi.h>

enum LogLevel {
    LOG_DEBUG = 0,
    LOG_INFO = 1,
    LOG_WARNING = 2,
    LOG_ERROR = 3
};

class Logger {
private:
    static LogLevel currentLevel;
    static bool initialized;
    static String deviceId;
    
    static String getLevelString(LogLevel level);
    static String getTimestamp();
    
public:
    static void begin(int baudRate = 115200);
    static void setLevel(LogLevel level);
    static void setDeviceId(const String& id);
    
    static void debug(const String& message);
    static void info(const String& message);
    static void warning(const String& message);
    static void error(const String& message);
    
    static void printSeparator(char character = '=', int length = 50);
    static void printHeader(const String& title);
    static void printSystemInfo();
    static void printWiFiInfo();
    
    // Formatted logging
    static void debugf(const char* format, ...);
    static void infof(const char* format, ...);
    static void warningf(const char* format, ...);
    static void errorf(const char* format, ...);
};

// Macro để đơn giản hóa việc logging
#define LOG_D(msg) Logger::debug(msg)
#define LOG_I(msg) Logger::info(msg)
#define LOG_W(msg) Logger::warning(msg)
#define LOG_E(msg) Logger::error(msg)

#define LOG_DF(fmt, ...) Logger::debugf(fmt, ##__VA_ARGS__)
#define LOG_IF(fmt, ...) Logger::infof(fmt, ##__VA_ARGS__)
#define LOG_WF(fmt, ...) Logger::warningf(fmt, ##__VA_ARGS__)
#define LOG_EF(fmt, ...) Logger::errorf(fmt, ##__VA_ARGS__)

#endif
