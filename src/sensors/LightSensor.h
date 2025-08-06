#ifndef LIGHT_SENSOR_H
#define LIGHT_SENSOR_H

#include <Wire.h>
#include <BH1750.h>
#include "../config/pins.h"
#include "../config/Config.h"
#include "../utils/Logger.h"

enum BH1750Mode {
    CONTINUOUS_HIGH_RES = 0,
    CONTINUOUS_HIGH_RES2 = 1,
    CONTINUOUS_LOW_RES = 2,
    ONE_TIME_HIGH_RES = 3,
    ONE_TIME_HIGH_RES2 = 4,
    ONE_TIME_LOW_RES = 5
};

class LightSensor {
private:
    BH1750* lightMeter;
    bool initialized;
    unsigned long lastReadTime;
    float lastLux;
    bool lastReadValid;
    BH1750Mode currentMode;
    
    // I2C configuration
    uint8_t i2cAddress;
    
public:
    LightSensor(uint8_t address = BH1750_I2C_ADDRESS);
    ~LightSensor();

    // Khởi tạo cảm biến
    bool begin(BH1750Mode mode = CONTINUOUS_HIGH_RES);

    // Đọc cường độ ánh sáng
    float readLightLevel();
    float readLux();

    // Kiểm tra trạng thái
    bool isConnected();
    bool isDataValid(float lux);

    // Cấu hình mode
    bool setMode(BH1750Mode mode);
    BH1750Mode getMode() const { return currentMode; }
    String getModeString() const;

    // Thông tin cảm biến
    String getDeviceInfo();
    uint8_t getI2CAddress() const { return i2cAddress; }

    // Getter cho dữ liệu cuối cùng
    float getLastLux() const { return lastLux; }
    bool isLastReadValid() const { return lastReadValid; }
    unsigned long getLastReadTime() const { return lastReadTime; }

    // Kiểm tra khoảng thời gian đọc
    bool shouldRead(unsigned long interval = SENSOR_READ_INTERVAL);

    // Reset sensor
    void reset();

    // I2C scan
    bool scanI2CAddress(uint8_t address);
    void scanI2CBus();

    // Debug info
    void printDebugInfo();

    // Calibration (if needed)
    void setCalibrationFactor(float factor);
    float getCalibrationFactor() const { return calibrationFactor; }

private:
    float calibrationFactor;
    BH1750::Mode convertMode(BH1750Mode mode);
};

#endif
