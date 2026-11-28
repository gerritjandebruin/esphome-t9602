#include "t9602.h"
#include "esphome/core/log.h"

namespace esphome {
namespace t9602 {

static const char *const TAG = "t9602";

// A measurement cycle takes about 45 ms (datasheet); wait a bit longer.
static const uint32_t MEASUREMENT_DELAY_MS = 60;
static const uint32_t RETRY_DELAY_MS = 20;
static const uint8_t MAX_ATTEMPTS = 3;

// Status bits in the two most significant bits of the first byte.
static const uint8_t STATUS_VALID = 0;
static const uint8_t STATUS_STALE = 1;

void T9602Component::setup() {
  uint8_t data[4];
  if (this->read(data, sizeof(data)) != i2c::ERROR_OK) {
    this->mark_failed();
    return;
  }
}

void T9602Component::dump_config() {
  ESP_LOGCONFIG(TAG, "T9602:");
  LOG_I2C_DEVICE(this);
  if (this->is_failed()) {
    ESP_LOGE(TAG, "Communication with T9602 failed");
  }
  LOG_UPDATE_INTERVAL(this);
  LOG_SENSOR("  ", "Temperature", this->temperature_sensor_);
  LOG_SENSOR("  ", "Humidity", this->humidity_sensor_);
}

void T9602Component::update() {
  // Measurement request: an empty write to the sensor's address.
  if (this->write(nullptr, 0) != i2c::ERROR_OK) {
    ESP_LOGW(TAG, "Measurement request failed");
    this->status_set_warning();
    return;
  }
  this->set_timeout("read", MEASUREMENT_DELAY_MS, [this]() { this->read_data_(1); });
}

void T9602Component::read_data_(uint8_t attempt) {
  uint8_t data[4];
  if (this->read(data, sizeof(data)) != i2c::ERROR_OK) {
    ESP_LOGW(TAG, "Reading data failed");
    this->status_set_warning();
    return;
  }

  const uint8_t status = data[0] >> 6;
  if (status == STATUS_STALE && attempt < MAX_ATTEMPTS) {
    this->set_timeout("read", RETRY_DELAY_MS, [this, attempt]() { this->read_data_(attempt + 1); });
    return;
  }
  if (status != STATUS_VALID) {
    ESP_LOGW(TAG, "No valid measurement (status %u)", status);
    this->status_set_warning();
    return;
  }

  const uint16_t raw_humidity = ((data[0] & 0x3F) << 8) | data[1];
  const uint16_t raw_temperature = (data[2] << 6) | (data[3] >> 2);
  const float humidity = raw_humidity / 16384.0f * 100.0f;
  const float temperature = raw_temperature / 16384.0f * 165.0f - 40.0f;

  ESP_LOGD(TAG, "Temperature=%.2f°C Humidity=%.2f%%", temperature, humidity);
  if (this->temperature_sensor_ != nullptr)
    this->temperature_sensor_->publish_state(temperature);
  if (this->humidity_sensor_ != nullptr)
    this->humidity_sensor_->publish_state(humidity);
  this->status_clear_warning();
}

}  // namespace t9602
}  // namespace esphome
