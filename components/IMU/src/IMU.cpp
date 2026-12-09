#include "IMU.hpp"
#include "esp_log.h"

static const char *TAG = "IMU";

bool IMU::init(i2c_master_bus_handle_t bus) {
  if (bus == nullptr) {
    ESP_LOGE(TAG, "No I2C bus to attach the BNO055 to");
    return false;
  }

  i2c_device_config_t dev_conf{};
  dev_conf.dev_addr_length = I2C_ADDR_BIT_LEN_7;
  dev_conf.device_address = CONFIG_BNO055_I2C_ADDR;
  dev_conf.scl_speed_hz = CONFIG_BNO055_I2C_FREQUENCY * 1000;
  dev_conf.scl_wait_us = 0xffff;
  esp_err_t err = i2c_master_bus_add_device(bus, &dev_conf, &bno055_.config.slave_handle);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "i2c_master_bus_add_device failed: %s", esp_err_to_name(err));
    return false;
  }

  err = bno055_initialize(&bno055_); // checks the chip ID
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "BNO055 not found: %s", esp_err_to_name(err));
    return false;
  }

  err = bno055_configure(&bno055_, NDOF_MODE, ACC_MG | GY_RPS | EUL_DEG);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "bno055_configure failed: %s", esp_err_to_name(err));
    return false;
  }

  ESP_LOGI(TAG, "BNO055 ready (NDOF)");
  ready_ = true;
  return true;
}
