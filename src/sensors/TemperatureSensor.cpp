#include "TemperatureSensor.h"

TemperatureSensor::TemperatureSensor() 
    : oneWire(nullptr), sensors(nullptr), initialized(false), 
      deviceCount(0), lastReadTime(0), lastTemperature(0.0), 
      lastReadValid(false), addressFound(false) {
}

TemperatureSensor::~TemperatureSensor() {
    if (sensors) delete sensors;
    if (oneWire) delete oneWire;
}

// ...existing code...

bool TemperatureSensor::begin()
{
    LOG_I("Initializing DS18B20 temperature sensor...");

    // Cấu hình GPIO với pull-up
    pinMode(ONE_WIRE_BUS, INPUT_PULLUP);

    // Khởi tạo OneWire và DallasTemperature
    oneWire = new OneWire(ONE_WIRE_BUS);
    sensors = new DallasTemperature(oneWire);

    if (!oneWire || !sensors)
    {
        LOG_E("Failed to allocate memory for temperature sensor");
        return false;
    }

    // Khởi tạo thư viện
    sensors->begin();
    delay(100);

    // Đếm số lượng cảm biến
    deviceCount = sensors->getDeviceCount();
    LOG_IF("Found %d DS18B20 devices", deviceCount);

    if (deviceCount == 0)
    {
        LOG_E("No DS18B20 sensors found!");
        LOG_E("Check wiring: VCC->3V3, GND->GND, Data->GPIO4");
        return false;
    }

    // Cấu hình độ phân giải
    setResolution(TEMPERATURE_PRECISION);

    // Lấy địa chỉ cảm biến đầu tiên - SỬA LỖI
    if (sensors->getAddress(sensorAddress, 0))
    {
        addressFound = true;
        String addr = "";
        for (int i = 0; i < 8; i++)
        {
            if (sensorAddress[i] < 16)
                addr += "0";
            addr += String(sensorAddress[i], HEX);
        }
        addr.toUpperCase();
        LOG_I("Primary sensor address: " + addr);
    }
    else
    {
        LOG_W("Could not get sensor address, using index method");
        addressFound = false;
    }

    // Test đọc lần đầu - SỬA LỖI
    sensors->requestTemperatures();
    delay(200); // Tăng thời gian đợi

    float testTemp;
    if (addressFound)
    {
        testTemp = sensors->getTempC(sensorAddress);
    }
    else
    {
        testTemp = sensors->getTempCByIndex(0);
    }

    if (isDataValid(testTemp))
    {
        LOG_I("✓ Temperature sensor initialized successfully");
        LOG_IF("Initial temperature: %.2f°C", testTemp);
        initialized = true;
        return true;
    }
    else
    {
        LOG_E("✗ Temperature sensor initialization failed - invalid reading");
        LOG_IF("Raw reading: %.2f", testTemp);
        // VẪN CHO PHÉP KHỞI TẠO để test tiếp
        initialized = true;
        return true;
    }
}

// ...existing code...
float TemperatureSensor::readTemperature() {
    return readTemperatureC();
}

float TemperatureSensor::readTemperatureC() {
    if (!initialized || !sensors) {
        LOG_E("Temperature sensor not initialized");
        return DEVICE_DISCONNECTED_C;
    }
    
    // Request temperature conversion
    sensors->requestTemperatures();
    
    // Đợi conversion hoàn thành (có thể tùy chỉnh)
    delay(100);
    
    float temperature;
    if (addressFound) {
        temperature = sensors->getTempC(sensorAddress);
    } else {
        temperature = sensors->getTempCByIndex(0);
    }
    
    // Cập nhật dữ liệu cuối cùng
    lastTemperature = temperature;
    lastReadTime = millis();
    lastReadValid = isDataValid(temperature);
    
    if (lastReadValid) {
        LOG_DF("Temperature reading: %.2f°C", temperature);
    } else {
        LOG_E("Invalid temperature reading: " + String(temperature));
    }
    
    return temperature;
}

float TemperatureSensor::readTemperatureF() {
    float tempC = readTemperatureC();
    if (isDataValid(tempC)) {
        return (tempC * 9.0 / 5.0) + 32.0;
    }
    return DEVICE_DISCONNECTED_F;
}

bool TemperatureSensor::isConnected() {
    if (!initialized || !sensors) return false;
    
    // Kiểm tra bằng cách đọc nhiệt độ
    sensors->requestTemperatures();
    delay(50);
    float temp = sensors->getTempCByIndex(0);
    
    return temp != DEVICE_DISCONNECTED_C;
}

bool TemperatureSensor::isDataValid(float temperature) {
    return (temperature != DEVICE_DISCONNECTED_C && 
            temperature >= TEMP_MIN_VALID && 
            temperature <= TEMP_MAX_VALID);
}

int TemperatureSensor::getDeviceCount() {
    return deviceCount;
}

void TemperatureSensor::setResolution(int resolution) {
    if (!initialized || !sensors) return;
    
    if (resolution < 9) resolution = 9;
    if (resolution > 12) resolution = 12;
    
    sensors->setResolution(resolution);
    LOG_IF("Temperature sensor resolution set to %d bits", resolution);
}

void TemperatureSensor::setWaitForConversion(bool wait) {
    if (!initialized || !sensors) return;
    sensors->setWaitForConversion(wait);
}

String TemperatureSensor::getDeviceAddress(int index) {
    if (!initialized || !sensors || index >= deviceCount) {
        return "Unknown";
    }
    
    DeviceAddress address;
    if (sensors->getAddress(address, index)) {
        String addr = "";
        for (int i = 0; i < 8; i++) {
            if (address[i] < 16) addr += "0";
            addr += String(address[i], HEX);
        }
        addr.toUpperCase();
        return addr;
    }
    return "Unknown";
}

String TemperatureSensor::getDeviceInfo() {
    String info = "DS18B20 Temperature Sensor\n";
    info += "Device Count: " + String(deviceCount) + "\n";
    info += "Resolution: " + String(TEMPERATURE_PRECISION) + " bits\n";
    info += "Valid Range: " + String(TEMP_MIN_VALID) + "°C to " + String(TEMP_MAX_VALID) + "°C\n";
    
    if (initialized && lastReadValid) {
        info += "Last Reading: " + String(lastTemperature, 2) + "°C\n";
        info += "Last Read Time: " + String(lastReadTime) + " ms\n";
    }
    
    return info;
}

bool TemperatureSensor::shouldRead(unsigned long interval) {
    return (millis() - lastReadTime >= interval);
}

void TemperatureSensor::reset() {
    LOG_I("Resetting temperature sensor...");
    initialized = false;
    deviceCount = 0;
    lastReadTime = 0;
    lastTemperature = 0.0;
    lastReadValid = false;
    addressFound = false;
    
    if (sensors) {
        delete sensors;
        sensors = nullptr;
    }
    if (oneWire) {
        delete oneWire;
        oneWire = nullptr;
    }
    
    // Reinitialize
    begin();
}

void TemperatureSensor::printDebugInfo() {
    LOG_I("=== Temperature Sensor Debug Info ===");
    LOG_IF("Initialized: %s", initialized ? "Yes" : "No");
    LOG_IF("Device Count: %d", deviceCount);
    LOG_IF("Address Found: %s", addressFound ? "Yes" : "No");
    LOG_IF("Last Temperature: %.2f°C", lastTemperature);
    LOG_IF("Last Read Valid: %s", lastReadValid ? "Yes" : "No");
    LOG_IF("Last Read Time: %lu ms", lastReadTime);
    
    if (deviceCount > 0) {
        for (int i = 0; i < deviceCount; i++) {
            LOG_IF("Device %d Address: %s", i, getDeviceAddress(i).c_str());
        }
    }
    LOG_I("=====================================");
}
