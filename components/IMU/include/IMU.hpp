#pragma once
#include "bno055.h"
#include "driver/i2c_master.h"

class IMU {
public:
  // Adds the BNO055 to an existing I2C bus and configures NDOF. Returns false on failure.
  bool init(i2c_master_bus_handle_t bus);
  bool ready() const { return ready_; }

  bno055_t &device() { return bno055_; }

private:
  bno055_t bno055_{};
  bool ready_{false};
};
