#include "LightSensor.h"

LightSensor::LightSensor(uint8_t address) 
    : lightMeter(nullptr), initialized(false), lastReadTime(0), 
      lastLux(0.0), lastReadValid(false), currentMode(CONTINUOUS_HIGH_RES),
      i2cAddress(address), calibrationFactor(1.0) {
}

LightSensor::~LightSensor() {
    if (lightMeter) delete lightMeter;
}

bool LightSensor::begin(BH1750Mode mode) {
    LOG_I("Initializing BH1750 light sensor...");
    
    // Khởi tạo I2C
    Wire.begin(SDA_PIN, SCL_PIN);
    delay(100);
    
    // Scan I2C để kiểm tra sensor
    LOG_IF("Scanning I2C address 0x%02X...", i2cAddress);
    if (!this->scanI2CAddress(i2cAddress)) {
        LOG_E("BH1750 not found at I2C address 0x" + String(i2cAddress, HEX));
        LOG_E("Check wiring: VCC->3V3, GND->GND, SDA->GPIO21, SCL->GPIO22");
        this->scanI2CBus(); // Scan toàn bộ bus để debug
        return false;
    }
    
    // Khởi tạo BH1750
    lightMeter = new BH1750();
    if (!lightMeter) {
        LOG_E("Failed to allocate memory for light sensor");
        return false;
    }
    
    // Khởi tạo với mode mặc định
    BH1750::Mode bh1750Mode = convertMode(mode);
    if (lightMeter->begin(bh1750Mode)) {
        initialized = true;
        currentMode = mode;
        LOG_I("✓ Light sensor initialized successfully");
        LOG_IF("Mode: %s", getModeString().c_str());
        
        // Test đọc lần đầu
        delay(200); // Đợi sensor ổn định
        float testLux = readLightLevel();
        if (isDataValid(testLux)) {
            LOG_IF("Initial light level: %.2f lux", testLux);
            return true;
        } else {
            LOG_W("Initial reading may be invalid: " + String(testLux));
            return true; // Vẫn coi là thành công vì sensor đã phản hồi
        }
    } else {
        LOG_E("✗ Failed to initialize BH1750");
        return false;
    }
}

float LightSensor::readLightLevel() {
    return readLux();
}

float LightSensor::readLux() {
    if (!initialized || !lightMeter) {
        LOG_E("Light sensor not initialized");
        return -1.0;
    }
    
    float lux = lightMeter->readLightLevel();
    
    // Apply calibration factor
    lux *= calibrationFactor;
    
    // Cập nhật dữ liệu cuối cùng
    lastLux = lux;
    lastReadTime = millis();
    lastReadValid = isDataValid(lux);
    
    if (lastReadValid) {
        LOG_DF("Light reading: %.2f lux", lux);
    } else {
        LOG_E("Invalid light reading: " + String(lux));
    }
    
    return lux;
}

bool LightSensor::isConnected() {
    if (!initialized) return false;
    
    // Kiểm tra bằng cách scan I2C address
    return this->scanI2CAddress(i2cAddress);
}

bool LightSensor::isDataValid(float lux) {
    return (lux >= LIGHT_MIN_VALID && lux <= LIGHT_MAX_VALID);
}

bool LightSensor::setMode(BH1750Mode mode) {
    if (!initialized || !lightMeter) {
        LOG_E("Light sensor not initialized");
        return false;
    }
    
    BH1750::Mode bh1750Mode = convertMode(mode);
    if (lightMeter->configure(bh1750Mode)) {
        currentMode = mode;
        LOG_IF("Light sensor mode changed to: %s", getModeString().c_str());
        return true;
    } else {
        LOG_E("Failed to change light sensor mode");
        return false;
    }
}

String LightSensor::getModeString() const {
    switch (currentMode) {
        case CONTINUOUS_HIGH_RES: return "Continuous High Resolution";
        case CONTINUOUS_HIGH_RES2: return "Continuous High Resolution 2";
        case CONTINUOUS_LOW_RES: return "Continuous Low Resolution";
        case ONE_TIME_HIGH_RES: return "One Time High Resolution";
        case ONE_TIME_HIGH_RES2: return "One Time High Resolution 2";
        case ONE_TIME_LOW_RES: return "One Time Low Resolution";
        default: return "Unknown";
    }
}

String LightSensor::getDeviceInfo() {
    String info = "BH1750 Light Sensor\n";
    info += "I2C Address: 0x" + String(i2cAddress, HEX) + "\n";
    info += "Mode: " + getModeString() + "\n";
    info += "Valid Range: " + String(LIGHT_MIN_VALID) + " to " + String(LIGHT_MAX_VALID) + " lux\n";
    info += "Calibration Factor: " + String(calibrationFactor, 3) + "\n";
    
    if (initialized && lastReadValid) {
        info += "Last Reading: " + String(lastLux, 2) + " lux\n";
        info += "Last Read Time: " + String(lastReadTime) + " ms\n";
    }
    
    return info;
}

bool LightSensor::shouldRead(unsigned long interval) {
    return (millis() - lastReadTime >= interval);
}

void LightSensor::reset() {
    LOG_I("Resetting light sensor...");
    initialized = false;
    lastReadTime = 0;
    lastLux = 0.0;
    lastReadValid = false;
    
    if (lightMeter) {
        delete lightMeter;
        lightMeter = nullptr;
    }
    
    // Reinitialize
    begin(currentMode);
}

bool LightSensor::scanI2CAddress(uint8_t address) {
    Wire.beginTransmission(address);
    byte error = Wire.endTransmission();
    return (error == 0);
}

void LightSensor::scanI2CBus() {
    LOG_I("Scanning I2C bus...");
    bool found = false;
    for (uint8_t address = 1; address < 127; address++) {
        Wire.beginTransmission(address);
        byte error = Wire.endTransmission();
        if (error == 0) {
            LOG_IF("I2C device found at address 0x%02X", address);
            found = true;
        }
    }
    if (!found) {
        LOG_W("No I2C devices found");
    }
}

void LightSensor::printDebugInfo() {
    LOG_I("=== Light Sensor Debug Info ===");
    LOG_IF("Initialized: %s", initialized ? "Yes" : "No");
    LOG_IF("I2C Address: 0x%02X", i2cAddress);
    LOG_IF("Mode: %s", getModeString().c_str());
    LOG_IF("Calibration Factor: %.3f", calibrationFactor);
    LOG_IF("Last Lux: %.2f", lastLux);
    LOG_IF("Last Read Valid: %s", lastReadValid ? "Yes" : "No");
    LOG_IF("Last Read Time: %lu ms", lastReadTime);
    LOG_IF("Connected: %s", isConnected() ? "Yes" : "No");
    LOG_I("===============================");
}

void LightSensor::setCalibrationFactor(float factor) {
    if (factor > 0.1 && factor < 10.0) {
        calibrationFactor = factor;
        LOG_IF("Calibration factor set to: %.3f", factor);
    } else {
        LOG_W("Invalid calibration factor: " + String(factor));
    }
}

BH1750::Mode LightSensor::convertMode(BH1750Mode mode) {
    switch (mode) {
        case CONTINUOUS_HIGH_RES: return BH1750::CONTINUOUS_HIGH_RES_MODE;
        case CONTINUOUS_HIGH_RES2: return BH1750::CONTINUOUS_HIGH_RES_MODE_2;
        case CONTINUOUS_LOW_RES: return BH1750::CONTINUOUS_LOW_RES_MODE;
        case ONE_TIME_HIGH_RES: return BH1750::ONE_TIME_HIGH_RES_MODE;
        case ONE_TIME_HIGH_RES2: return BH1750::ONE_TIME_HIGH_RES_MODE_2;
        case ONE_TIME_LOW_RES: return BH1750::ONE_TIME_LOW_RES_MODE;
        default: return BH1750::CONTINUOUS_HIGH_RES_MODE;
    }
}
