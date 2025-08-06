#ifndef TEMPERATURE_SENSOR_H
#define TEMPERATURE_SENSOR_H

#include <OneWire.h>
#include <DallasTemperature.h>
#include "../config/pins.h"
#include "../config/Config.h"
#include "../utils/Logger.h"

class TemperatureSensor {
private:
    OneWire *oneWire;           // Giao tiếp OneWire
    DallasTemperature *sensors; // Thư viện Dallas Temperature
    bool initialized;           // Trạng thái khởi tạo
    int deviceCount;            // Số lượng cảm biến tìm thấy
    unsigned long lastReadTime; // Thời gian đọc cuối
    float lastTemperature;      // Nhiệt độ đọc cuối
    bool lastReadValid;         // Trạng thái đọc cuối có hợp lệ không
    
    // Địa chỉ cảm biến (nếu có nhiều cảm biến)
    DeviceAddress sensorAddress; // Địa chỉ ROM 64-bit của cảm biến
    bool addressFound;           // Đã tìm thấy địa chỉ chưa

public:
    TemperatureSensor();
    ~TemperatureSensor();
    
    // Khởi tạo cảm biến
    bool begin();
    
    // Đọc nhiệt độ
    float readTemperature(); 
    float readTemperatureC();
    float readTemperatureF();
    
    // Kiểm tra trạng thái
    bool isConnected();
    bool isDataValid(float temperature);
    int getDeviceCount();
    
    // Cấu hình
    void setResolution(int resolution = TEMPERATURE_PRECISION);
    void setWaitForConversion(bool wait = true);
    
    // Thông tin cảm biến
    String getDeviceAddress(int index = 0);
    String getDeviceInfo();
    
    // Getter cho dữ liệu cuối cùng
    float getLastTemperature() const { return lastTemperature; }
    bool isLastReadValid() const { return lastReadValid; }
    unsigned long getLastReadTime() const { return lastReadTime; }
    
    // Kiểm tra khoảng thời gian đọc
    bool shouldRead(unsigned long interval = SENSOR_READ_INTERVAL);
    
    // Reset sensor
    void reset();
    
    // Debug info
    void printDebugInfo();
};

#endif
