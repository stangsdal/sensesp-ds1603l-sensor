/**
 * @file DS1603LSensor.cpp
 * @brief SensESP wrapper implementation for DS1603L sensor
 */

#include "DS1603LSensor.h"
#include "ds1603l_sensor.h"
#include <esp_log.h>

static const char *TAG = "DS1603LSensor";

namespace sensesp {

DS1603LSensor::DS1603LSensor(unsigned long read_interval)
    : Sensor<float>(""), read_interval_(read_interval) {
  config_ = std::make_shared<DS1603LConfig>();
  init_driver();
  repeat_event_ = event_loop()->onRepeat(read_interval_, [this]() { update(); });
}

DS1603LSensor::DS1603LSensor(std::shared_ptr<DS1603LConfig> config,
                             unsigned long read_interval)
    : Sensor<float>(""), config_(config), read_interval_(read_interval) {
  if (!config_) {
    config_ = std::make_shared<DS1603LConfig>();
  }
  init_driver();
  repeat_event_ = event_loop()->onRepeat(read_interval_, [this]() { update(); });
}

DS1603LSensor::~DS1603LSensor() {
  if (repeat_event_ != nullptr) {
    repeat_event_->remove(event_loop());
    repeat_event_ = nullptr;
  }
  deinit_driver();
}

bool DS1603LSensor::init_driver() {
  if (driver_handle_ != nullptr) {
    return true;  // Already initialized
  }

  ESP_LOGI(TAG, "Initializing DS1603L sensor");

  // Prepare configuration for C driver
  ds1603l_config_t c_config = {
      .uart_num = static_cast<uart_port_t>(config_->uart_num),
      .tx_pin = static_cast<int>(config_->tx_pin),
      .rx_pin = static_cast<int>(config_->rx_pin),
      .baud_rate = config_->baud_rate,
      .uart_buffer_size = 256,
      .read_timeout_ms = config_->read_timeout_ms,
      .sensor_timeout_ms = config_->sensor_timeout_ms,
      .filter_size = config_->filter_size,
      .tank_height_mm = config_->tank_height_mm,
  };

  // Initialize C driver
  ds1603l_handle_t handle;
  esp_err_t ret = ds1603l_init(&c_config, &handle);
  
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to initialize DS1603L driver: %s",
             esp_err_to_name(ret));
    return false;
  }

  driver_handle_ = handle;
  ESP_LOGI(TAG, "DS1603L driver initialized successfully rx: %d tx: %d", c_config.rx_pin, c_config.tx_pin);
  return true;
}

void DS1603LSensor::deinit_driver() {
  if (driver_handle_ != nullptr) {
    ds1603l_deinit(static_cast<ds1603l_handle_t>(driver_handle_));
    driver_handle_ = nullptr;
    ESP_LOGI(TAG, "DS1603L driver deinitialized");
  }
}

void DS1603LSensor::read_sensor_data() {
  if (driver_handle_ == nullptr) {
    ESP_LOGW(TAG, "Driver not initialized");
    is_connected_ = false;
    status_ = DS1603LStatus::kNoSensor;
    return;
  }

  ds1603l_handle_t handle = static_cast<ds1603l_handle_t>(driver_handle_);

  // Read filtered distance
  uint16_t distance_mm = 0xFFFF;
  esp_err_t ret = ds1603l_read_filtered(handle, &distance_mm);

  if (ret != ESP_OK) {
    ESP_LOGW(TAG, "Failed to read sensor: %s", esp_err_to_name(ret));
    is_connected_ = false;
    status_ = DS1603LStatus::kNoSensor;
    return;
  }

  // Update filtered distance
  filtered_distance_ = distance_mm;

  // Get raw reading
  uint16_t raw_distance = 0xFFFF;
  ret = ds1603l_get_raw_reading(handle, &raw_distance);
  if (ret == ESP_OK) {
    raw_distance_ = raw_distance;
  } else {
    ESP_LOGW(TAG, "Failed to read raw distance: %s", esp_err_to_name(ret));
  }

  // Get sensor status
  ds1603l_status_t c_status;
  ret = ds1603l_get_status(handle, &c_status);
  if (ret == ESP_OK) {
    status_ = static_cast<DS1603LStatus>(c_status);
  } else {
    ESP_LOGW(TAG, "Failed to read sensor status: %s", esp_err_to_name(ret));
  }

  // Check sensor health
  bool sensor_ok = false;
  ret = ds1603l_is_sensor_ok(handle, &sensor_ok);
  is_connected_ = (ret == ESP_OK && sensor_ok);
  if (ret != ESP_OK) {
    ESP_LOGW(TAG, "Failed to check sensor health: %s", esp_err_to_name(ret));
  }

  // Check for new data
  ret = ds1603l_is_new_data_available(handle, &new_data_available_);
  if (ret != ESP_OK) {
    ESP_LOGW(TAG, "Failed to check new-data flag: %s", esp_err_to_name(ret));
  }

  // Calculate level percentage if sensor is healthy
  if (is_connected_ && distance_mm != 0xFFFF) {
    uint8_t percent = 0;
    ret = ds1603l_calculate_level(handle, distance_mm, &percent);
    if (ret == ESP_OK) {
      level_percent_ = percent;
    }
  } else {
    level_percent_ = 0;
  }

  ESP_LOGD(TAG,
           "Read: raw=%u mm filtered=%u mm level=%u%% connected=%s new_data=%s status_code=%d",
           raw_distance_, filtered_distance_, level_percent_,
           is_connected_ ? "true" : "false",
           new_data_available_ ? "true" : "false",
           static_cast<int>(status_));
}

void DS1603LSensor::update() {
  read_sensor_data();

  // Set the output value to the distance in meters
  if (is_connected_ && filtered_distance_ != 0xFFFF) {
    emit(filtered_distance_ / 1000.0f);
  } else {
    emit(0.0f);
  }
}

void DS1603LSensor::reconfigure(std::shared_ptr<DS1603LConfig> config) {
  if (!config) {
    ESP_LOGE(TAG, "Invalid configuration");
    return;
  }

  deinit_driver();
  config_ = config;
  init_driver();
}

}  // namespace sensesp
