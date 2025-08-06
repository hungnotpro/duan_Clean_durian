#ifndef PINS_H
#define PINS_H

// GPIO pins cho cảm biến nhiệt độ DS18B20
#define ONE_WIRE_BUS 4          // GPIO4 (Pin 20) - Data line cho DS18B20

// GPIO pins cho cảm biến ánh sáng BH1750 (I2C)
#define SDA_PIN 21              // GPIO21 (Pin 25) - I2C SDA
#define SCL_PIN 22              // GPIO22 (Pin 26) - I2C SCL

// GPIO pins cho LED status (optional)
#define LED_WIFI_STATUS 2       // GPIO2 - Built-in LED cho WiFi status
#define LED_MQTT_STATUS 25      // GPIO25 - LED cho MQTT status

// GPIO pins cho button (optional)
#define BUTTON_RESET 0          // GPIO0 - Boot button (Reset config)

// I2C address cho BH1750
#define BH1750_I2C_ADDRESS 0x23

// Pull-up resistor cho OneWire
#define ONEWIRE_PULLUP_ENABLED true

#endif
