#include "JsonHelper.h"

String JsonHelper::createSensorData(
    const String& deviceId,
    float temperature,
    bool tempValid,
    float light,
    bool lightValid,
    int wifiRssi,
    unsigned long freeHeap
) {
    String payload = "{";
    payload += "\"device_id\":\"" + escapeJsonString(deviceId) + "\",";
    
    if (tempValid) {
        payload += "\"temperature\":" + formatFloat(temperature) + ",";
    } else {
        payload += "\"temperature\":null,";
    }
    
    if (lightValid) {
        payload += "\"light\":" + formatFloat(light) + ",";
    } else {
        payload += "\"light\":null,";
    }
    
    payload += "\"temp_unit\":\"C\",";
    payload += "\"light_unit\":\"lux\",";
    payload += "\"timestamp\":" + String(getCurrentTimestamp()) + ",";
    payload += "\"wifi_rssi\":" + String(wifiRssi) + ",";
    payload += "\"free_heap\":" + String(freeHeap);
    payload += "}";
    
    return payload;
}

String JsonHelper::createStatusData(
    const String& deviceId,
    const String& status,
    int wifiRssi,
    unsigned long freeHeap,
    unsigned long uptime,
    int tempSensorCount,
    const String& lightSensorType
) {
    String payload = "{";
    payload += "\"device_id\":\"" + escapeJsonString(deviceId) + "\",";
    payload += "\"status\":\"" + escapeJsonString(status) + "\",";
    payload += "\"wifi_rssi\":" + String(wifiRssi) + ",";
    payload += "\"free_heap\":" + String(freeHeap) + ",";
    payload += "\"uptime\":" + String(uptime) + ",";
    payload += "\"temp_sensors_count\":" + String(tempSensorCount) + ",";
    payload += "\"light_sensor\":\"" + escapeJsonString(lightSensorType) + "\",";
    payload += "\"timestamp\":" + String(getCurrentTimestamp());
    payload += "}";
    
    return payload;
}

String JsonHelper::createSystemInfo(
    const String& deviceId,
    const String& firmwareVersion,
    const String& chipModel,
    int chipRevision,
    unsigned long flashSize,
    const String& sdkVersion
) {
    String payload = "{";
    payload += "\"device_id\":\"" + escapeJsonString(deviceId) + "\",";
    payload += "\"firmware_version\":\"" + escapeJsonString(firmwareVersion) + "\",";
    payload += "\"chip_model\":\"" + escapeJsonString(chipModel) + "\",";
    payload += "\"chip_revision\":" + String(chipRevision) + ",";
    payload += "\"flash_size\":" + String(flashSize) + ",";
    payload += "\"sdk_version\":\"" + escapeJsonString(sdkVersion) + "\",";
    payload += "\"timestamp\":" + String(getCurrentTimestamp());
    payload += "}";
    
    return payload;
}

String JsonHelper::createErrorData(
    const String& deviceId,
    const String& errorType,
    const String& errorMessage,
    unsigned long timestamp
) {
    String payload = "{";
    payload += "\"device_id\":\"" + escapeJsonString(deviceId) + "\",";
    payload += "\"error_type\":\"" + escapeJsonString(errorType) + "\",";
    payload += "\"error_message\":\"" + escapeJsonString(errorMessage) + "\",";
    payload += "\"timestamp\":" + String(timestamp);
    payload += "}";
    
    return payload;
}

String JsonHelper::escapeJsonString(const String& input) {
    String output = input;
    output.replace("\\", "\\\\");
    output.replace("\"", "\\\"");
    output.replace("\r", "\\r");
    output.replace("\n", "\\n");
    output.replace("\t", "\\t");
    return output;
}

bool JsonHelper::isValidJson(const String& json) {
    // Basic validation - check for balanced braces
    int braceCount = 0;
    bool inString = false;
    bool escapeNext = false;
    
    for (int i = 0; i < json.length(); i++) {
        char c = json.charAt(i);
        
        if (escapeNext) {
            escapeNext = false;
            continue;
        }
        
        if (c == '\\') {
            escapeNext = true;
            continue;
        }
        
        if (c == '"') {
            inString = !inString;
            continue;
        }
        
        if (!inString) {
            if (c == '{') {
                braceCount++;
            } else if (c == '}') {
                braceCount--;
            }
        }
    }
    
    return braceCount == 0 && !inString;
}

String JsonHelper::formatFloat(float value, int decimals) {
    return String(value, decimals);
}

unsigned long JsonHelper::getCurrentTimestamp() {
    return millis();
}
