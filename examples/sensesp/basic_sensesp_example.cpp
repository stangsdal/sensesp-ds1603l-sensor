/**
 * @file basic_sensesp_example.cpp
 * @brief Basic SensESP example for DS1603L ultrasonic distance sensor
 *
 * This example demonstrates how to integrate the DS1603L sensor with SensESP
 * framework for IoT applications using PlatformIO.
 */

#include "sensesp_app.h"
#include "DS1603LSensor.h"

using namespace sensesp;

void setup() {
  // Create the SensESP app
  SensESPApp *app = new SensESPApp();

  // Create DS1603L sensor configuration
  auto ds1603l_config = std::make_shared<DS1603LConfig>();
  ds1603l_config->tx_pin = 27;              // TX pin
  ds1603l_config->rx_pin = 22;              // RX pin
  ds1603l_config->uart_num = 2;             // UART port 2
  ds1603l_config->baud_rate = 9600;         // Sensor baud rate
  ds1603l_config->tank_height_mm = 1000;    // 1 meter tank
  ds1603l_config->filter_size = 15;         // Moving average filter size

  // Create DS1603L sensor with 2 second read interval
  auto ds1603l_sensor = new DS1603LSensor(ds1603l_config, 2000);
  ds1603l_sensor->set_display_name("Tank Distance");

  // Create a JSON consumer to push data to the network (example)
  // This will output the sensor reading in meters
  ds1603l_sensor->connect_to(
      new JsonConsumer("/sensors/distance", "GET", "PUT"));

  // Optional: Create a numeric threshold to trigger on specific conditions
  // Example: Alert when distance is between 100mm (0.1m) and 500mm (0.5m)
  // ds1603l_sensor->connect_to(
  //     new NumericThreshold(0.1, 0.5, "Distance threshold"));

  // Start the SensESP app
  app->start();
}

void loop() {
  // SensESP handles the main loop
  delay(1);
}
