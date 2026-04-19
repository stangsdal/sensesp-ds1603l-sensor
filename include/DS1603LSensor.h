/**
 * @file DS1603LSensor.h
 * @brief SensESP wrapper for DS1603L ultrasonic distance sensor
 *
 * C++ class that integrates the DS1603L sensor driver with SensESP framework
 *
 * Originally written by Wouter van Marle, wouter@cityhydronics.hk, 2018
 * ESP-IDF adaptation by Peter Stangsdal, 2025
 * SensESP adaptation by Peter Stangsdal, 2026
 */

#ifndef DS1603L_SENSOR_CPP_H
#define DS1603L_SENSOR_CPP_H

#include <memory>

#include "sensesp/sensors/sensor.h"

namespace sensesp {

/**
 * @brief DS1603L sensor status enum for SensESP
 */
enum class DS1603LStatus {
  kNoSensor = 0,
  kSuccess = 1,
  kChecksumFail = 2
};

/**
 * @brief Configuration structure for DS1603L sensor
 */
struct DS1603LConfig {
  uint8_t tx_pin = 17;              ///< TX pin (ESP32 TX to sensor RX)
  uint8_t rx_pin = 16;              ///< RX pin (ESP32 RX to sensor TX)
  uint32_t baud_rate = 9600;        ///< UART baud rate
  uint32_t read_timeout_ms = 5000;  ///< Read timeout
  uint32_t sensor_timeout_ms = 10000; ///< Sensor disconnect timeout
  uint8_t filter_size = 10;         ///< Moving average filter size (1-255)
  uint16_t tank_height_mm = 400;    ///< Tank height for percentage calculation
  uint8_t uart_num = 2;             ///< UART port number (0, 1, or 2)
};

/**
 * @brief DS1603L ultrasonic distance sensor for SensESP
 *
 * Provides distance measurements and tank level percentage calculation
 * with configurable moving average filtering.
 *
 * Usage example:
 * ```cpp
 * auto ds1603l = new DS1603LSensor(
 *   std::make_shared<DS1603LConfig>(),
 *   2000  // read interval (ms)
 * );
 * ds1603l->connect_to(new NumericThreshold(100.0, 500.0));
 * ```
 */
class DS1603LSensor : public Sensor<float> {
 public:
  /**
   * @brief Constructor with default configuration
   * @param read_interval Interval between readings in milliseconds
   */
  explicit DS1603LSensor(unsigned long read_interval = 2000);

  /**
   * @brief Constructor with custom configuration
   * @param config Configuration structure
   * @param read_interval Interval between readings in milliseconds
   */
  DS1603LSensor(std::shared_ptr<DS1603LConfig> config,
                unsigned long read_interval = 2000);

  ~DS1603LSensor();

  /**
   * @brief Update sensor reading - called by SensESP framework
   */
  void update();

  /**
   * @brief Get raw (unfiltered) distance in mm
   * @return Distance in mm, or UINT16_MAX on error
   */
  uint16_t get_raw_distance() const { return raw_distance_; }

  /**
   * @brief Get filtered distance in mm
   * @return Distance in mm, or UINT16_MAX on error
   */
  uint16_t get_filtered_distance() const { return filtered_distance_; }

  /**
   * @brief Get tank level percentage (0-100)
   * @return Level percentage, or 0 on error
   */
  uint8_t get_level_percent() const { return level_percent_; }

  /**
   * @brief Get sensor status
   * @return Current sensor status
   */
  DS1603LStatus get_status() const { return status_; }

  /**
   * @brief Check if sensor is healthy and connected
   * @return true if sensor is responding correctly
   */
  bool is_connected() const { return is_connected_; }

  /**
   * @brief Check if new data is available since last update
   * @return true if new data has been received
   */
  bool has_new_data() const { return new_data_available_; }

  /**
   * @brief Reconfigure the sensor
   * @param config New configuration
   */
  void reconfigure(std::shared_ptr<DS1603LConfig> config);

  /**
   * @brief Get current configuration
   * @return Shared pointer to configuration
   */
  std::shared_ptr<DS1603LConfig> get_config() const { return config_; }

  /**
   * @brief Set tank height for level percentage calculation
   * @param tank_height_mm Tank height in millimeters
   */
  void set_tank_height(uint16_t tank_height_mm) {
    config_->tank_height_mm = tank_height_mm;
  }

  /**
   * @brief Get the output value as distance in meters (for SensESP)
   * @return Distance in meters
   */
  float get_output() const {
    // Return filtered distance converted to meters
    return filtered_distance_ == 0xFFFF ? 0.0f : filtered_distance_ / 1000.0f;
  }

 private:
  std::shared_ptr<DS1603LConfig> config_;
  uint16_t raw_distance_ = 0xFFFF;
  uint16_t filtered_distance_ = 0xFFFF;
  uint8_t level_percent_ = 0;
  DS1603LStatus status_ = DS1603LStatus::kNoSensor;
  bool is_connected_ = false;
  bool new_data_available_ = false;
  void *driver_handle_ = nullptr;  ///< Opaque handle to C driver
  reactesp::RepeatEvent* repeat_event_ = nullptr;
  unsigned long read_interval_ = 2000;

  /**
   * @brief Initialize the underlying C driver
   */
  bool init_driver();

  /**
   * @brief Deinitialize the underlying C driver
   */
  void deinit_driver();

  /**
   * @brief Read data from the sensor
   */
  void read_sensor_data();
};

}  // namespace sensesp

#endif  // DS1603L_SENSOR_CPP_H
