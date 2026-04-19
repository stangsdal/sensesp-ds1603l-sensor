# SensESP DS1603L Sensor Example

This example demonstrates basic DS1603L sensor integration with SensESP framework.

## Setup

1. Configure your pins in `basic_sensesp_example.cpp`:
   - `tx_pin = 27` (ESP32 TX → Sensor RX)
   - `rx_pin = 22` (ESP32 RX → Sensor TX)

2. Adjust sensor configuration:
   - `tank_height_mm`: Set to your actual tank height
   - `filter_size`: Increase for more stable readings, decrease for faster response
   - `baud_rate`: Default 9600 (typical for DS1603L)

## Features

- Real-time distance measurement in meters
- Automatic moving average filtering
- JSON data output for network integration
- Thread-safe sensor operation
- Sensor health monitoring

## Usage

The sensor reading is automatically updated at the configured interval (default 2000ms)
and published to `/sensors/distance` endpoint.

See main SensESP documentation for network configuration and advanced features.
