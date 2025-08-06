#include "PerformanceMonitor.h"

// Static variables initialization
unsigned long PerformanceMonitor::bootTime = 0;
unsigned long PerformanceMonitor::lastMemoryCheck = 0;
unsigned long PerformanceMonitor::minFreeHeap = 0;
unsigned long PerformanceMonitor::maxHeapUsed = 0;
int PerformanceMonitor::wifiReconnects = 0;
int PerformanceMonitor::mqttReconnects = 0;
int PerformanceMonitor::sensorErrors = 0;
float PerformanceMonitor::avgLoopTime = 0.0;
unsigned long PerformanceMonitor::loopCount = 0;
unsigned long PerformanceMonitor::totalLoopTime = 0;

void PerformanceMonitor::begin() {
    bootTime = millis();
    minFreeHeap = ESP.getFreeHeap();
    maxHeapUsed = ESP.getHeapSize() - ESP.getFreeHeap();
    LOG_I("Performance Monitor initialized");
    LOG_IF("Initial free heap: %lu bytes", minFreeHeap);
}

void PerformanceMonitor::update() {
    checkMemory();
    
    // Update average loop time
    if (loopCount > 0) {
        avgLoopTime = (float)totalLoopTime / loopCount;
    }
}

void PerformanceMonitor::checkMemory() {
    static unsigned long lastCheck = 0;
    
    if (millis() - lastCheck > 5000) { // Check every 5 seconds
        lastCheck = millis();
        
        unsigned long currentHeap = ESP.getFreeHeap();
        unsigned long heapUsed = ESP.getHeapSize() - currentHeap;
        
        // Update minimum free heap
        if (currentHeap < minFreeHeap) {
            minFreeHeap = currentHeap;
        }
        
        // Update maximum heap used
        if (heapUsed > maxHeapUsed) {
            maxHeapUsed = heapUsed;
        }
        
        // Log memory status periodically
        if (millis() - lastMemoryCheck > 60000) { // Every minute
            lastMemoryCheck = millis();
            LOG_IF("Memory Stats - Free: %lu, Min: %lu, Used: %lu, Max: %lu", 
                   currentHeap, minFreeHeap, heapUsed, maxHeapUsed);
        }
        
        // Warning for low memory
        if (currentHeap < 15000) {
            LOG_WF("Low memory warning: %lu bytes free", currentHeap);
        }
    }
}

float PerformanceMonitor::getHeapFragmentation() {
    unsigned long freeHeap = ESP.getFreeHeap();
    unsigned long maxAlloc = ESP.getMaxAllocHeap();
    
    if (freeHeap == 0) return 100.0;
    
    return 100.0 - ((float)maxAlloc * 100.0 / freeHeap);
}

void PerformanceMonitor::startLoop() {
    // Called at start of main loop
}

void PerformanceMonitor::endLoop() {
    static unsigned long lastLoopTime = 0;
    unsigned long currentTime = millis();
    
    if (lastLoopTime > 0) {
        unsigned long loopDuration = currentTime - lastLoopTime;
        totalLoopTime += loopDuration;
        loopCount++;
        
        // Warning for slow loops
        if (loopDuration > 1000) {
            LOG_WF("Slow loop detected: %lu ms", loopDuration);
        }
    }
    
    lastLoopTime = currentTime;
}

unsigned long PerformanceMonitor::getUptime() {
    return (millis() - bootTime) / 1000; // Return uptime in seconds
}

void PerformanceMonitor::printSystemStats() {
    LOG_I("=== SYSTEM STATISTICS ===");
    LOG_IF("Uptime: %lu seconds (%.1f hours)", getUptime(), getUptime() / 3600.0);
    LOG_IF("Loop Count: %lu", loopCount);
    LOG_IF("Average Loop Time: %.2f ms", avgLoopTime);
    LOG_IF("Free Heap: %lu bytes", ESP.getFreeHeap());
    LOG_IF("Min Free Heap: %lu bytes", minFreeHeap);
    LOG_IF("Max Heap Used: %lu bytes", maxHeapUsed);
    LOG_IF("Heap Fragmentation: %.1f%%", getHeapFragmentation());
    LOG_IF("WiFi Reconnects: %d", wifiReconnects);
    LOG_IF("MQTT Reconnects: %d", mqttReconnects);
    LOG_IF("Sensor Errors: %d", sensorErrors);
    LOG_I("=========================");
}

void PerformanceMonitor::printPerformanceReport() {
    LOG_I("=== PERFORMANCE REPORT ===");
    
    // Calculate performance metrics
    float hoursUptime = getUptime() / 3600.0;
    float loopsPerSecond = loopCount / (float)getUptime();
    float errorRate = (float)(wifiReconnects + mqttReconnects + sensorErrors) / hoursUptime;
    
    LOG_IF("System Uptime: %.2f hours", hoursUptime);
    LOG_IF("Total Loop Cycles: %lu", loopCount);
    LOG_IF("Loops Per Second: %.1f", loopsPerSecond);
    LOG_IF("Average Loop Time: %.2f ms", avgLoopTime);
    LOG_IF("Memory Efficiency: %.1f%% (%.1f%% fragmentation)", 
           (float)minFreeHeap * 100.0 / ESP.getHeapSize(), getHeapFragmentation());
    LOG_IF("Error Rate: %.2f errors/hour", errorRate);
    
    // Performance assessment
    if (avgLoopTime < 100 && getHeapFragmentation() < 20 && errorRate < 1.0) {
        LOG_I("✓ System Performance: EXCELLENT");
    } else if (avgLoopTime < 200 && getHeapFragmentation() < 40 && errorRate < 5.0) {
        LOG_I("✓ System Performance: GOOD");
    } else {
        LOG_W("⚠ System Performance: NEEDS ATTENTION");
    }
    
    LOG_I("==========================");
}

void PerformanceMonitor::resetStats() {
    bootTime = millis();
    wifiReconnects = 0;
    mqttReconnects = 0;
    sensorErrors = 0;
    loopCount = 0;
    totalLoopTime = 0;
    avgLoopTime = 0.0;
    minFreeHeap = ESP.getFreeHeap();
    maxHeapUsed = ESP.getHeapSize() - ESP.getFreeHeap();
    
    LOG_I("Performance statistics reset");
}
