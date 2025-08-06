#ifndef JSON_HELPER_H
#define JSON_HELPER_H

#include <Arduino.h>

class JsonHelper {
public:
    // Tạo JSON payload cho dữ liệu cảm biến
    static String createSensorData(
        const String& deviceId,
        float temperature,
        bool tempValid,
        float light,
        bool lightValid,
        int wifiRssi,
        unsigned long freeHeap
    );
    
    // Tạo JSON payload cho thông tin trạng thái
    static String createStatusData(
        const String& deviceId,
        const String& status,
        int wifiRssi,
        unsigned long freeHeap,
        unsigned long uptime,
        int tempSensorCount,
        const String& lightSensorType
    );
    
    // Tạo JSON payload cho thông tin hệ thống
    static String createSystemInfo(
        const String& deviceId,
        const String& firmwareVersion,
        const String& chipModel,
        int chipRevision,
        unsigned long flashSize,
        const String& sdkVersion
    );
    
    // Tạo JSON payload cho lỗi
    static String createErrorData(
        const String& deviceId,
        const String& errorType,
        const String& errorMessage,
        unsigned long timestamp
    );
    
    // Helper functions để escape JSON strings
    static String escapeJsonString(const String& input);
    
    // Validate JSON structure (basic check)
    static bool isValidJson(const String& json);
    
    // Format số với độ chính xác
    static String formatFloat(float value, int decimals = 2);
    
    // Tạo timestamp hiện tại
    static unsigned long getCurrentTimestamp();
};

#endif
