#ifndef PERFORMANCE_MONITOR_H
#define PERFORMANCE_MONITOR_H

#include <Arduino.h>
#include "Logger.h"

class PerformanceMonitor {
private:
    static unsigned long bootTime;
    static unsigned long lastMemoryCheck;
    static unsigned long minFreeHeap;
    static unsigned long maxHeapUsed;
    static int wifiReconnects;
    static int mqttReconnects;
    static int sensorErrors;
    
    // Performance metrics
    static float avgLoopTime;
    static unsigned long loopCount;
    static unsigned long totalLoopTime;
    
public:
    static void begin();
    static void update();
    
    // Memory monitoring
    static void checkMemory();
    static unsigned long getMinFreeHeap() { return minFreeHeap; }
    static unsigned long getMaxHeapUsed() { return maxHeapUsed; }
    static float getHeapFragmentation();
    
    // Network monitoring
    static void recordWiFiReconnect() { wifiReconnects++; }
    static void recordMQTTReconnect() { mqttReconnects++; }
    static int getWiFiReconnects() { return wifiReconnects; }
    static int getMQTTReconnects() { return mqttReconnects; }
    
    // Sensor monitoring
    static void recordSensorError() { sensorErrors++; }
    static int getSensorErrors() { return sensorErrors; }
    
    // Performance monitoring
    static void startLoop();
    static void endLoop();
    static float getAverageLoopTime() { return avgLoopTime; }
    static unsigned long getLoopCount() { return loopCount; }
    
    // System info
    static unsigned long getUptime();
    static void printSystemStats();
    static void printPerformanceReport();
    
    // Reset statistics
    static void resetStats();
};

#endif
