# SensESP DS1603L Sensor Library

![DS1603L sensor](images/DS1603L.jpg)

[![SensESP Compatible](https://img.shields.io/badge/SensESP-v3.0%2B-blue.svg)](https://github.com/SignalK/SensESP)
[![PlatformIO Compatible](https://img.shields.io/badge/PlatformIO-Latest-blue.svg)](https://platformio.org)
[![ESP-IDF Compatible](https://img.shields.io/badge/ESP--IDF-v5.0+-blue.svg)](https://github.com/espressif/esp-idf)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

A reusable SensESP-integrated DS1603L ultrasonic distance sensor library for PlatformIO projects. This package is intentionally named differently from the ESP-IDF component to avoid repository and registry confusion.

This repository includes a PlatformIO-focused adaptation and packaging by Peter Kristensen.

## Overview

This component provides a complete, production-ready driver for the DS1603L ultrasonic distance sensor with:

- **SensESP Integration** - Native support for SensESP framework with sensor class extending `NumericSensor<float>`
- **PlatformIO Support** - Full PlatformIO library support with automatic dependency management
- **Thread-safe operation** with mutex protection for multi-task environments
- **Moving average filtering** for stable and reliable readings
- **Automatic sensor health monitoring** and timeout detection
- **Level percentage calculation** for tank monitoring applications
- **C and C++ APIs** - Low-level C driver + high-level C++ SensESP wrapper
- **Configurable parameters** for different use cases and environments
- **Comprehensive error handling** with ESP-IDF standard error codes

## Features

- ✅ SensESP `NumericSensor<float>` integration for IoT frameworks
- ✅ PlatformIO library with automatic dependency resolution
- ✅ UART communication with configurable pins and baud rate
- ✅ Automatic packet validation with checksum verification
- ✅ Configurable moving average filter (1-255 samples)
- ✅ Tank level percentage calculation
- ✅ Sensor health monitoring and timeout detection
- ✅ Thread-safe API with mutex protection
- ✅ Comprehensive error handling
- ✅ Debug logging support
- ✅ JSON data output for network integration

## Hardware Requirements

- ESP32 or compatible ESP-IDF supported microcontroller
- DS1603L ultrasonic distance sensor
- UART connection (TX/RX pins)
- 3.3V/5V power supply for sensor

## Wiring

| DS1603L Pin | ESP32 Pin | Description                      |
| ----------- | --------- | -------------------------------- |
| VCC         | 3.3V/5V   | Power supply                     |
| GND         | GND       | Ground                           |
| TX          | GPIO22*   | Sensor transmit to ESP receive   |
| RX          | GPIO27*   | Sensor receive from ESP transmit |

*Default pins - configurable in code - RX is never used and can be omitted

## Installation

### PlatformIO `lib_deps` reference options

You can reference this library in `platformio.ini` in three common ways:

1. **Registry name** (recommended for stable releases):

```ini
lib_deps =
    sensesp-ds1603l-sensor
```

2. **Git URL** (use latest branch or a tag/commit):

```ini
lib_deps =
    https://github.com/stangsdal/sensesp-ds1603l-sensor.git
```

3. **Local path** (for development on your machine):

```ini
lib_deps =
    /absolute/path/to/sensesp-ds1603l-sensor
```

PlatformIO uses the library manifest (`library.json`) and the standard `include/` + `src/` layout to find headers and source files automatically.

### Method 1: PlatformIO Library (Recommended for new projects)

For PlatformIO projects, add to `platformio.ini`:

```ini
[env:esp32]
lib_deps =
    sensesp-ds1603l-sensor
```

Or search for "sensesp-ds1603l-sensor" in PlatformIO's Library Manager.

### Method 2: SensESP Integration (for SensESP projects)

Add to your SensESP project's `platformio.ini`:

```ini
[env:esp32]
lib_deps =
    SignalK/SensESP@^3.0.0
    sensesp-ds1603l-sensor
```

Then include the SensESP sensor class:

```cpp
#include "DS1603LSensor.h"
```

### Method 3: Manual Installation

1. Clone the repository:
```bash
git clone https://github.com/stangsdal/sensesp-ds1603l-sensor.git
```

2. For PlatformIO: Copy to your project's `lib` folder
3. For ESP-IDF: Copy to your project's `components` folder

### Method 4: Git Submodule (for version control)

```bash
git submodule add https://github.com/stangsdal/sensesp-ds1603l-sensor.git components/sensesp_ds1603l_sensor
git submodule update --init --recursive
```

## Usage

### SensESP Integration (C++ - Recommended for IoT)

```cpp
#include "sensesp_app.h"
#include "DS1603LSensor.h"

using namespace sensesp;

void setup() {
    SensESPApp *app = new SensESPApp();

    // Create sensor configuration
    auto config = std::make_shared<DS1603LConfig>();
    config->tx_pin = 27;
    config->rx_pin = 22;
    config->tank_height_mm = 1000;  // 1-meter tank
    config->filter_size = 15;

    // Create sensor (update every 2 seconds)
    auto sensor = new DS1603LSensor(config, 2000);
    sensor->set_display_name("Tank Distance");

    // Connect to JSON output
    sensor->connect_to(new JsonConsumer("/sensors/distance"));

    app->start();
}

void loop() {
    delay(1);
}
```

### Pure C API (Low-level ESP-IDF)

```c
#include "ds1603l_sensor.h"

void app_main(void)
{
    // Configure sensor
    ds1603l_config_t config = DS1603L_DEFAULT_CONFIG();
    config.tx_pin = 16;  // ESP32 TX to sensor RX
    config.rx_pin = 17;  // ESP32 RX to sensor TX
    config.tank_height_mm = 1000;  // 1-meter tank

    // Initialize sensor
    ds1603l_handle_t sensor;
    esp_err_t ret = ds1603l_init(&config, &sensor);
    if (ret != ESP_OK) {
        ESP_LOGE("MAIN", "Failed to initialize sensor: %s", esp_err_to_name(ret));
        return;
    }

    while (1) {
        uint16_t distance_mm;

        // Read filtered distance
        ret = ds1603l_read_filtered(sensor, &distance_mm);
        if (ret == ESP_OK && distance_mm != 0xFFFF) {
            // Calculate level percentage
            uint8_t level_percent;
            ds1603l_calculate_level(sensor, distance_mm, &level_percent);

            printf("Distance: %d mm, Level: %d%%\\n", distance_mm, level_percent);
        }

        vTaskDelay(pdMS_TO_TICKS(1000)); // Read every second
    }

    // Cleanup (if needed)
    ds1603l_deinit(sensor);
}
```

### Advanced Usage with Status Monitoring

```c
#include "ds1603l_sensor.h"

void sensor_task(void *pvParameters)
{
    ds1603l_handle_t sensor = (ds1603l_handle_t)pvParameters;

    while (1) {
        uint16_t distance_mm;
        ds1603l_status_t status;
        bool is_ok, new_data;

        // Read sensor
        esp_err_t ret = ds1603l_read_filtered(sensor, &distance_mm);
        if (ret != ESP_OK) {
            ESP_LOGE("SENSOR", "Failed to read sensor: %s", esp_err_to_name(ret));
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        // Check sensor health
        ds1603l_is_sensor_ok(sensor, &is_ok);
        ds1603l_get_status(sensor, &status);
        ds1603l_is_new_data_available(sensor, &new_data);

        if (is_ok && new_data) {
            uint8_t level_percent;
            ds1603l_calculate_level(sensor, distance_mm, &level_percent);

            ESP_LOGI("SENSOR", "Distance: %d mm, Level: %d%%, Status: %d",
                     distance_mm, level_percent, status);
        } else if (!is_ok) {
            ESP_LOGW("SENSOR", "Sensor not OK, status: %d", status);
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
```

## PlatformIO Configuration

### Quick Start

Add to your `platformio.ini`:

```ini
[env:esp32]
platform = espressif32
board = esp32doit-devkit-v1
framework = espidf

lib_deps =
    sensesp-ds1603l-sensor
```

### For SensESP Integration

```ini
[env:esp32]
platform = espressif32
board = esp32doit-devkit-v1
framework = espidf

lib_deps =
    SignalK/SensESP@^3.0.0
    sensesp-ds1603l-sensor

build_flags =
    -std=c++17
    -fexceptions
```

### Build and Upload

```bash
# Build the project
pio run

# Build and upload to device
pio run -t upload

# Monitor serial output
pio device monitor
```

## Configuration

### Default Configuration

The `DS1603L_DEFAULT_CONFIG()` macro provides sensible defaults:

```c
{
    .uart_num = UART_NUM_2,
    .tx_pin = 16,
    .rx_pin = 17,
    .baud_rate = 9600,
    .uart_buffer_size = 256,
    .read_timeout_ms = 5000,
    .sensor_timeout_ms = 10000,
    .filter_size = 10,
    .tank_height_mm = 400
}
```

### Customizing Configuration

```c
ds1603l_config_t config = DS1603L_DEFAULT_CONFIG();

// Customize specific parameters
config.uart_num = UART_NUM_1;          // Use UART1 instead
config.tx_pin = 27;                    // Different TX pin (yellow - never used)
config.rx_pin = 26;                    // Different RX pin (white)
config.filter_size = 20;               // Larger filter for more stability
config.tank_height_mm = 2000;          // 2-meter tank
config.read_timeout_ms = 3000;         // Faster reading rate
```

## API Reference

### Initialization Functions

- `ds1603l_init()` - Initialize sensor with configuration
- `ds1603l_deinit()` - Cleanup and deinitialize sensor

### Reading Functions

- `ds1603l_read()` - Read raw sensor data
- `ds1603l_read_filtered()` - Read filtered sensor data
- `ds1603l_get_raw_reading()` - Get last raw reading without new read

### Status Functions

- `ds1603l_get_status()` - Get current sensor status
- `ds1603l_is_sensor_ok()` - Check if sensor is working properly
- `ds1603l_is_new_data_available()` - Check for new data since last read
- `ds1603l_print_status()` - Print status for debugging

### Utility Functions

- `ds1603l_calculate_level()` - Calculate level percentage from distance
- `ds1603l_set_tank_height()` - Update tank height configuration

## Error Handling

All functions return `esp_err_t` codes:

- `ESP_OK` - Operation successful
- `ESP_ERR_INVALID_ARG` - Invalid parameter
- `ESP_ERR_NO_MEM` - Memory allocation failed
- `ESP_ERR_TIMEOUT` - Mutex timeout or sensor timeout
- Other ESP-IDF error codes for UART operations

## Sensor Status Codes

- `DS1603L_NO_SENSOR_DETECTED` - Sensor not responding
- `DS1603L_READING_SUCCESS` - Valid data received
- `DS1603L_READING_CHECKSUM_FAIL` - Data received but checksum invalid

## Performance Characteristics

- **Memory Usage**: ~200 bytes + filter buffer (filter_size \* 2 bytes)
- **CPU Usage**: Minimal, only during UART data processing
- **Response Time**: ~100ms typical reading time
- **Accuracy**: ±1mm (sensor dependent)
- **Thread Safety**: Full mutex protection for concurrent access

## Troubleshooting

### Common Issues

1. **No sensor detected**: Check wiring and power supply
2. **Checksum failures**: Check for electrical interference or baud rate mismatch
3. **Inconsistent readings**: Increase filter size or check sensor mounting
4. **Memory allocation failures**: Reduce filter size or increase available heap

### Debug Logging

Enable debug logging in menuconfig:

- Component config → Log output → Default log verbosity: Debug

Or set log level programmatically:

```c
esp_log_level_set("DS1603L", ESP_LOG_DEBUG);
```

## Contributing

Contributions are welcome! Please feel free to submit a Pull Request. For major changes, please open an issue first to discuss what you would like to change.

### Development Setup

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

### Coding Standards

- Follow ESP-IDF coding conventions
- Add appropriate logging for debugging
- Include error handling for all operations
- Update documentation for API changes

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- Built for ESP-IDF framework by Espressif Systems
- Designed for use with DS1603L ultrasonic sensors
- Inspired by the need for reliable tank level monitoring solutions

## Support

- Create an [issue](https://github.com/stangsdal/sensesp-ds1603l-sensor/issues) for bug reports or feature requests
- Check the [examples](examples/) directory for usage patterns
- Review the API documentation in the header files

---

**Made for the SensESP and ESP32 community**

## License

This component is released under the same license as the parent project.

## Credits

## History

| Year | Milestone | Contributor |
| ---- | --------- | ----------- |
| 2018 | Original DS1603L library created | Wouter van Marle |
| 2025 | ESP-IDF adaptation completed | Peter Kristensen |
| 2026 | PlatformIO/SensESP adaptation and packaging completed | Peter Kristensen |

- Original DS1603L library by Wouter van Marle (wouter@cityhydronics.hk, 2018)
- ESP-IDF adaptation by Peter Kristensen (peter@stangsdal.dk, 2025)
- PlatformIO/SensESP adaptation by Peter Kristensen (peter@stangsdal.dk, 2026)
