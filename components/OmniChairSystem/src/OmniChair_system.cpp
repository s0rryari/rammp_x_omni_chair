#include "OmniChair_system.hpp"

#include "esp_system.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <thread>

using namespace std::chrono_literals;

OmniChairSystem::OmniChairSystem()
    : BaseComponent("OmniChair", espp::Logger::Verbosity::INFO) {}

bool OmniChairSystem::start() {
  if (!init_io_power())
    return false;

  config_gpio(brk1);
  config_gpio(brk2);
  config_gpio(brk3);
  config_gpio(brk4);

  // live data to the S3 Wi-Fi logger; optional, the chair drives without it
  init_telemetry();

  // RoboClaws take a while to boot after power-on; give them time before talking to them
  std::this_thread::sleep_for(3s);

  if (!init_mcps())
    return false;
  if (!imu_.init(espp::Esp32P4Eth::get().internal_i2c().native_bus_handle()))
    logger_.info("IMU not available, continuing without it");
  if (!init_ethernet())
    return false;

  logger_.info("Waiting for the Ethernet link (is the joystick plugged in?)");
  while (!espp::Esp32P4Eth::get().is_ethernet_connected())
    std::this_thread::sleep_for(100ms);

  if (!init_rtps() || !init_pubsub())
    return false;

  // After a power-on the HMI can finish discovery without ever reaching our
  // subscribers; no joystick means it never did, so start over (as flashing does).
  const auto stick_deadline = std::chrono::steady_clock::now() + 20s;
  while (true) {
    {
      std::lock_guard<std::mutex> lock(joystick_mutex_);
      if (last_joystick_time_ != std::chrono::steady_clock::time_point{})
        break;
    }
    if (std::chrono::steady_clock::now() > stick_deadline) {
      logger_.error("No joystick from the HMI after 20 s, restarting");
      esp_restart();
    }
    std::this_thread::sleep_for(100ms);
  }

  control_task_ = espp::Task::make_unique({
      .callback = [this](std::mutex &m, std::condition_variable &cv) -> bool {
        return control_loop(m, cv);
      },
      .task_config = {.name = "OmniChair Control", .stack_size_bytes = 6144, .priority = 10},
  });
  control_task_->start();
  return true;
}

std::unique_ptr<espp::Basicmicro> OmniChairSystem::make_mcp(uart_port_t port, int tx_pin,
                                                            int rx_pin) {
  uart_config_t uart_config = {};
  uart_config.baud_rate = kUartBaud;
  uart_config.data_bits = UART_DATA_8_BITS;
  uart_config.parity = UART_PARITY_DISABLE;
  uart_config.stop_bits = UART_STOP_BITS_1;
  uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  uart_config.source_clk = UART_SCLK_DEFAULT;
  ESP_ERROR_CHECK(uart_driver_install(port, 256, 0, 0, nullptr, 0));
  ESP_ERROR_CHECK(uart_param_config(port, &uart_config));
  ESP_ERROR_CHECK(uart_set_pin(port, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

  return std::make_unique<espp::Basicmicro>(espp::Basicmicro::Config{
      .address = 0x80, // default packet serial address (0x80 - 0x87)
      .write =
          [port](std::span<const uint8_t> data) {
            uart_flush_input(port); // drop any late / leftover reply bytes
            const int written =
                uart_write_bytes(port, reinterpret_cast<const char *>(data.data()), data.size());
            return written == static_cast<int>(data.size());
          },
      .read = [port](std::span<uint8_t> data, std::chrono::milliseconds timeout) -> size_t {
        const int read =
            uart_read_bytes(port, data.data(), data.size(), pdMS_TO_TICKS(timeout.count()));
        return read < 0 ? 0 : static_cast<size_t>(read);
      },
      // must be >= 10 ms: a 10 ms quiet gap is also what clears the
      // controller's packet buffer after a communication error
      .timeout = 100ms,
      .log_level = espp::Logger::Verbosity::INFO,
  });
}

bool OmniChairSystem::init_mcps() {
  mcp1_ = make_mcp(kMcp1Port, kMcp1TxPin, kMcp1RxPin);
  mcp2_ = make_mcp(kMcp2Port, kMcp2TxPin, kMcp2RxPin);
  mcp3_ = make_mcp(kMcp3Port, kMcp3TxPin, kMcp3RxPin);
  std::error_code ec;
  std::string version;
  if (!mcp1_->read_firmware_version(version, ec)) {
    logger_.error("MCP1: could not read firmware version: {}", ec.message());
    return false;
  }
  logger_.info("MCP1 firmware: '{}'", version);

  if (!mcp2_->read_firmware_version(version, ec)) {
    logger_.error("MCP2: could not read firmware version: {}", ec.message());
    return false;
  }
  logger_.info("MCP2 firmware: '{}'", version);

  if (!mcp3_->read_firmware_version(version, ec)) {
    logger_.error("MCP3: could not read firmware version: {}", ec.message());
    return false;
  }
  logger_.info("MCP3 firmware: '{}'", version);

  return true;
}

void OmniChairSystem::set_targets(float target1, float target2, float target3) {
  target1_ = std::clamp(target1, -1.0f, 1.0f);
  target2_ = std::clamp(target2, -1.0f, 1.0f);
  target3_ = std::clamp(target3, -1.0f, 1.0f);
}

float OmniChairSystem::max_duty() const {
  switch (profile_.load()) {
  case rammp::DriveProfile::LOW:
    return kMaxLowDuty;
  case rammp::DriveProfile::HIGH:
    return kMaxHighDuty;
  default:
    return kMaxNormalDuty;
  }
}

int16_t OmniChairSystem::to_duty(float target) const {
  return static_cast<int16_t>(target * max_duty() * 32767.0f);
}

void OmniChairSystem::update_motors() {
  using Axis = espp::Basicmicro::Axis;
  std::error_code ec;
  // wheel 1 = front      = MCP1 M2  target1
  // wheel 2 = rear left  = MCP2 M1  target2
  // wheel 3 = rear right = MCP1 M1  target3
  // seat elevation       = MCP2 M2
  // footrest             = MCP3 M1
  const auto seat_duty = static_cast<int16_t>(target4_ * kSeatMaxDuty * 32767.0f);
  const auto foot_duty = static_cast<int16_t>(target5_ * kSeatMaxDuty * 32767.0f);

  if (!mcp1_->drive_both_duty(to_duty(-target3_), to_duty(target1_), ec))
    logger_.error("MCP1 drive failed: {}", ec.message());
  if (!mcp2_->drive_both_duty(to_duty(target2_), -seat_duty, ec)) // seat joystick y reversed
    logger_.error("MCP2 drive failed: {}", ec.message());
  if (!mcp3_->drive_duty(Axis::M1, foot_duty, ec))
    logger_.error("MCP3 drive failed: {}", ec.message());
}

void OmniChairSystem::stop_motors() {
  set_targets(0.0f, 0.0f, 0.0f);
  vxfilter = vyfilter = omegafilter = 0.0;
  pre_vxfilter = pre_vyfilter = pre_omegafilter = 0.0;
  wheel1 = wheel2 = wheel3 = 0.0f;
  prevWheel1 = prevWheel2 = prevWheel3 = 0.0f;
  heading_hold_ = false;
}

void OmniChairSystem::config_gpio(gpio_num_t gpio_num) {
  gpio_config_t io_conf = {}; // zero every field, including chip-specific ones
  io_conf.pin_bit_mask = (1ULL << gpio_num);
  io_conf.mode = GPIO_MODE_OUTPUT;
  io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
  io_conf.pull_down_en = GPIO_PULLDOWN_ENABLE;
  io_conf.intr_type = GPIO_INTR_DISABLE;
  ESP_ERROR_CHECK(gpio_config(&io_conf));
  gpio_set_level(gpio_num, 0); // start LOW (brakes engaged)
}

// Power the VDD_IO_5 domain (GPIO 39-48) so the brake pins can drive their relays.
bool OmniChairSystem::init_io_power() {
  esp_ldo_channel_config_t cfg = {}; // zero the flags too
  cfg.chan_id = kIoLdoChannel;
  cfg.voltage_mv = kIoLdoVoltageMv;
  const esp_err_t err = esp_ldo_acquire_channel(&cfg, &io_ldo_);
  if (err != ESP_OK) {
    logger_.error("Failed to enable IO LDO channel {}: {}", kIoLdoChannel, esp_err_to_name(err));
    return false;
  }
  return true;
}

void OmniChairSystem::read_encoders() {
  using Axis = espp::Basicmicro::Axis;
  std::error_code ec;

  // front wheel on m2 port, right wheel on m1 port
  uint32_t m1 = 0, m2 = 0;
  if (mcp1_->read_encoders(m1, m2, ec)) {
    enc1_ = static_cast<int>(m2); // enc reading for front
    enc3_ = static_cast<int>(m1); // enc reading for right
  } else {
    logger_.error_rate_limited("MCP1 encoder read failed: {}", ec.message());
  }

  // left wheel on m1 port
  int32_t c = 0;
  if (mcp2_->read_encoder(Axis::M1, c, ec))
    enc2_ = static_cast<int>(c); // enc reading for left
  else
    logger_.error_rate_limited("MCP2 encoder read failed: {}", ec.message());
}

void OmniChairSystem::read_speeds() {
  using Axis = espp::Basicmicro::Axis;
  std::error_code ec;

  int32_t q_front = 0, q_rl = 0, q_rr = 0;       // counts per second, signed
  if (!mcp1_->read_speed(Axis::M2, q_front, ec)) // front)
    logger_.error_rate_limited("MCP1 M2 speed read failed: {}", ec.message());
  if (!mcp2_->read_speed(Axis::M1, q_rl, ec)) // rear left);
    logger_.error_rate_limited("MCP2 M1 speed read failed: {}", ec.message());
  if (!mcp1_->read_speed(Axis::M1, q_rr, ec)) // rear right);
    logger_.error_rate_limited("MCP1 M1 speed read failed: {}", ec.message());

  speed1_ = static_cast<int>(q_front);
  speed2_ = static_cast<int>(q_rl);
  speed3_ = static_cast<int>(q_rr);

  // convert to m/s
  const float w_front = q_front * kMetresPerCount;
  const float w_rl = q_rl * kMetresPerCount;
  const float w_rr = -q_rr * kMetresPerCount;

  vx_meas_ = (w_rl + w_rr - 2.0f * w_front) / 3.0f;
  vy_meas_ = (w_rr - w_rl) / std::sqrt(3.0f);
  omega_meas_ = -(w_front + w_rl + w_rr) / (3.0f * R);

  speed_ = std::sqrt(vx_meas_ * vx_meas_ + vy_meas_ * vy_meas_);

  logger_.info_rate_limited("Overall: {:.3f} m/s, Front: {}, Right: {}, Left: {}", speed_, speed1_,
                            speed3_, speed2_);
}

float OmniChairSystem::filter(float rawValue, float w, float prevValue) {
  return w * rawValue + (1.0 - w) * prevValue;
}

float OmniChairSystem::selectFilter(float target, float previous) {
  return (std::fabs(target) < std::fabs(previous)) ? Kfvel_decel : Kfvel_accel;
}

float OmniChairSystem::chooseComp(float pos, float neg, float value) {
  return (value >= 0.0f) ? pos : neg;
}

float OmniChairSystem::limitAcceleration(float previous, float target, float accelLimit,
                                         float decelLimit) {
  float delta = target - previous;
  bool decelerating = (std::fabs(target) < std::fabs(previous));
  bool reversing = (previous * target < -0.001);
  float limit;
  if (reversing)
    limit = max_reversal;
  else if (decelerating)
    limit = decelLimit;
  else
    limit = accelLimit;
  if (delta > limit)
    delta = limit;
  if (delta < -limit)
    delta = -limit;
  return previous + delta;
}

float OmniChairSystem::applyDeadband(float w, float minDuty) {
  if (minDuty < 0.001)
    return w;
  if (w > 0.001)
    return minDuty + w * (1.0 - minDuty);
  if (w < -0.001)
    return -minDuty + w * (1.0 - minDuty);
  return 0.0;
}

// One-way UART to the ESP32-S3, which serves the data over Wi-Fi. Only TX is wired.
bool OmniChairSystem::init_telemetry() {
  uart_config_t uart_config = {};
  uart_config.baud_rate = kTelemetryBaud;
  uart_config.data_bits = UART_DATA_8_BITS;
  uart_config.parity = UART_PARITY_DISABLE;
  uart_config.stop_bits = UART_STOP_BITS_1;
  uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  uart_config.source_clk = UART_SCLK_DEFAULT;
  // A TX buffer makes uart_write_bytes() a copy, so the control loop never waits on the wire
  esp_err_t err = uart_driver_install(kTelemetryPort, 256, 2048, 0, nullptr, 0);
  if (err == ESP_OK)
    err = uart_param_config(kTelemetryPort, &uart_config);
  if (err == ESP_OK)
    err = uart_set_pin(kTelemetryPort, kTelemetryTxPin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE,
                       UART_PIN_NO_CHANGE);
  if (err != ESP_OK) {
    logger_.warn("Telemetry UART not started: {}", esp_err_to_name(err));
    return false;
  }
  telemetry_ok_ = true;
  logger_.info("Telemetry on UART{} TX GPIO {} at {} baud", static_cast<int>(kTelemetryPort),
               kTelemetryTxPin, kTelemetryBaud);
  return true;
}

// One line per tick (17 fields, must match kFieldsPerRow in s3_logger.ino):
//   t_ms,joy_x,joy_y,joy_z,yaw_deg,vx_cmd,vy_cmd,
//   enc_front,enc_rl,enc_rr,spd_front,spd_rl,spd_rr,vx_meas,vy_meas,omega_meas,speed
// yaw_deg is empty when this tick's IMU read failed. vx_cmd / vy_cmd are the commanded
// strafe / forward velocities as a share of full motor power. enc_* are raw encoder counts
// and spd_* each wheel's rim speed in m/s, both as the RoboClaw reports them (+ = motor
// forward). vx/vy_meas (m/s) and omega_meas (rad/s) are the chair velocity from the wheel
// speeds; speed is the overall travel speed.
void OmniChairSystem::send_telemetry(std::chrono::steady_clock::time_point now,
                                     const rammp::XYTwist &stick) {
  if (!telemetry_ok_)
    return;
  const long long t_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
  char yaw[16] = "";
  if (yaw_ok_)
    snprintf(yaw, sizeof(yaw), "%.2f", yaw_);
  const double duty = max_duty();
  char line[256];
  const int n =
      snprintf(line, sizeof(line),
               "%lld,%.3f,%.3f,%.3f,%s,%.4f,%.4f,%ld,%ld,%ld,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
               t_ms, stick.x, stick.y, stick.twist, yaw, vxfilter * duty, vyfilter * duty,
               static_cast<long>(enc1_), static_cast<long>(enc2_), static_cast<long>(enc3_),
               speed1_ * kMetresPerCount, speed2_ * kMetresPerCount, speed3_ * kMetresPerCount,
               vx_meas_, vy_meas_, omega_meas_, speed_);
  if (n > 0 && n < static_cast<int>(sizeof(line)))
    uart_write_bytes(kTelemetryPort, line, n);
}

bool OmniChairSystem::init_ethernet() {
  espp::Esp32P4Eth::EthernetConfig config{};
  config.mode = espp::Esp32P4Eth::DhcpMode::SERVER; // the joystick is a DHCP client
  config.server_config.ip_info.ip.addr = ESP_IP4TOADDR(192, 168, 4, 1);
  config.server_config.ip_info.netmask.addr = ESP_IP4TOADDR(255, 255, 255, 0);
  config.server_config.ip_info.gw.addr = ESP_IP4TOADDR(0, 0, 0, 0); // no router on this link
  if (!espp::Esp32P4Eth::get().initialize_ethernet(config)) {
    logger_.error("Failed to initialize Ethernet");
    return false;
  }
  return true;
}

bool OmniChairSystem::init_rtps() {
  rtps_participant_ = std::make_unique<espp::RtpsParticipant>(espp::RtpsParticipant::Config{
      .interface_address = kIpAddress,
      .log_level = espp::Logger::Verbosity::INFO,
  });
  if (!rtps_participant_->start()) {
    logger_.error("Failed to start the RTPS participant");
    rtps_participant_.reset();
    return false;
  }
  return true;
}

bool OmniChairSystem::init_pubsub() {
  using Reliability = espp::RtpsParticipant::Reliability;
  joystick_subscriber_ = std::make_unique<espp::Subscriber<rammp::XYTwist>>(
      *rtps_participant_,
      espp::Subscriber<rammp::XYTwist>::Config{
          .topic = rammp::kJoystickXYTwist.name,
          .type_name = rammp::kJoystickXYTwist.type,
          .reliability = Reliability::BEST_EFFORT,
          .on_message = [this](const rammp::XYTwist &sample) { handle_joystick_message(sample); },
      });
  if (!joystick_subscriber_->is_valid()) {
    logger_.error("Failed to create the joystick subscriber");
    return false;
  }

  seat_subscriber_ = std::make_unique<espp::Subscriber<rammp::XYTwist>>(
      *rtps_participant_,
      espp::Subscriber<rammp::XYTwist>::Config{.topic = "rammp/joystick/seat/xy_twist",
                                               .type_name = rammp::kJoystickXYTwist.type,
                                               .reliability = Reliability::BEST_EFFORT,
                                               .on_message = [this](const rammp::XYTwist &s) {
                                                 std::lock_guard<std::mutex> lock(joystick_mutex_);
                                                 latest_seat_ = s;
                                                 last_seat_time_ = std::chrono::steady_clock::now();
                                               }});
  if (!seat_subscriber_->is_valid()) {
    logger_.error("Failed to create the seat subscriber");
    return false;
  }

  swivel_subscriber_ = std::make_unique<espp::Subscriber<rammp::XYTwist>>(
      *rtps_participant_,
      espp::Subscriber<rammp::XYTwist>::Config{.topic = "rammp/joystick/swivel/xy_twist",
                                               .type_name = rammp::kJoystickXYTwist.type,
                                               .reliability = Reliability::BEST_EFFORT,
                                               .on_message = [this](const rammp::XYTwist &s) {
                                                 std::lock_guard<std::mutex> lock(joystick_mutex_);
                                                 latest_footrest_ = s;
                                                 last_footrest_time_ =
                                                     std::chrono::steady_clock::now();
                                               }});
  if (!swivel_subscriber_->is_valid()) {
    logger_.error("Failed to create the swivel subscriber");
    return false;
  }

  status_pub_ = std::make_unique<espp::Publisher<rammp::MibStatus>>(
      *rtps_participant_,
      espp::Publisher<rammp::MibStatus>::Config{.topic = rammp::kMibStatus.name,
                                                .type_name = rammp::kMibStatus.type});
  if (!status_pub_->is_valid()) {
    logger_.error("Failed to create the status publisher");
    return false;
  }

  drive_sub_ = std::make_unique<espp::Subscriber<rammp::DriveCommand>>(
      *rtps_participant_,
      espp::Subscriber<rammp::DriveCommand>::Config{
          .topic = rammp::kDriveCommand.name,
          .type_name = rammp::kDriveCommand.type,
          .reliability = Reliability::BEST_EFFORT,
          .on_message = [this](const rammp::DriveCommand &c) {
            if (c.request == rammp::DriveRequest::ENABLE) {
              profile_ = c.profile; // LOW / NORMAL / HIGH; also a profile change while driving
              state_ = State::ENABLED;
            } else if (c.request == rammp::DriveRequest::DISABLE) {
              state_ = State::IDLE;
            }
          }});

  if (!drive_sub_->is_valid()) {
    logger_.error("Failed to create the drive command subscriber");
    return false;
  }

  return true;
}

// RTPS receive task: just record the sample, never block here.
void OmniChairSystem::handle_joystick_message(const rammp::XYTwist &sample) {
  std::lock_guard<std::mutex> lock(joystick_mutex_);
  latest_joystick_ = sample;
  last_joystick_time_ = std::chrono::steady_clock::now();
}

// Control task, ~50 Hz: drive on the latest sample, or stop if the joystick went quiet.
bool OmniChairSystem::control_loop(std::mutex &m, std::condition_variable &cv) {
  // IMU heading, read every tick; apply_stick uses it for heading hold
  yaw_ok_ = false;
  if (imu_.ready()) {
    bno055_t &dev = imu_.device();
    const esp_err_t ret = bno055_get_readings(&dev, EULER_ANGLE);
    if (ret == ESP_OK) {
      yaw_ = dev.euler_angle.yaw;
      yaw_ok_ = true;
    } else {
      logger_.error_rate_limited("IMU read failed: {}", esp_err_to_name(ret));
    }
  }

  rammp::XYTwist stick{}, seat{}, foot{};
  std::chrono::steady_clock::time_point stamp{}, seat_stamp{}, foot_stamp{};
  {
    std::lock_guard<std::mutex> lock(joystick_mutex_);
    stick = latest_joystick_;
    stamp = last_joystick_time_;
    seat = latest_seat_;
    seat_stamp = last_seat_time_;
    foot = latest_footrest_;
    foot_stamp = last_footrest_time_;
  }

  const auto now = std::chrono::steady_clock::now();
  const auto since_stick = now - stamp;
  if (since_stick > kJoystickLostTimeout)
    state_ = State::IDLE;

  const bool enabled = state_ == State::ENABLED;
  const bool drive_ok = enabled && since_stick <= kJoystickTimeout;

  // Drive mode, from the HMI's Wheelchair/Omni buttons. Taken only with the stick
  // centred, so a tap mid-drive cannot remap a stick that is being held.
  if (since_stick <= kJoystickTimeout) {
    const int wanted = (static_cast<uint32_t>(stick.buttons) & kOmniModeBit) ? 1 : 0;
    const bool centred = apply_stick_deadband(stick.x, kStickXDeadband) == 0.0f &&
                         apply_stick_deadband(stick.y, kStickYDeadband) == 0.0f &&
                         apply_stick_deadband(stick.twist, kStickZDeadband) == 0.0f;
    if (wanted != mode_ && (centred || !enabled)) {
      mode_ = wanted;
      logger_.info("Drive mode: {}", mode_ == 0 ? "wheelchair" : "omni");
    }
  }

  // Wheels: only while ENABLED and the drive stick is fresh
  if (!drive_ok)
    stop_motors();
  else
    apply_stick(stick);

  // Seat motors: only while IDLE and their own stream is fresh; 0 otherwise
  const bool seat_ok = !enabled && now - seat_stamp < kJoystickTimeout;
  const bool foot_ok = !enabled && now - foot_stamp < kJoystickTimeout;
  target4_ =
      seat_ok ? std::clamp(apply_stick_deadband(seat.y, kStickYDeadband), -1.0f, 1.0f) : 0.0f;
  target5_ =
      foot_ok ? std::clamp(apply_stick_deadband(foot.y, kStickYDeadband), -1.0f, 1.0f) : 0.0f;

  // Elevation brake (brk4): released only while the seat is being moved
  gpio_set_level(brk4, target4_ != 0.0f ? 1 : 0);

  update_brakes();
  update_motors();

  // Status: at once when the state changes (the HMI waits only ~750 ms for an
  // answer), otherwise every 500 ms by the clock, not by loop count.
  static State last_sent = State::IDLE;
  static auto last_status = std::chrono::steady_clock::time_point{};
  const State now_state = state_;
  if (now_state != last_sent || now - last_status >= 500ms) {
    last_sent = now_state;
    last_status = now;
    rammp::MibStatus s{};
    s.system_state =
        now_state == State::ENABLED ? rammp::MibSystemState::ENABLED : rammp::MibSystemState::IDLE;
    s.active_profile = profile_;
    s.seq = ++status_seq_;
    if (!status_pub_->publish(s))
      logger_.warn("Failed to publish MibStatus");
  }
  read_encoders();
  read_speeds();
  send_telemetry(now, stick);

  std::unique_lock<std::mutex> lock(m);
  cv.wait_for(lock, 20ms);
  return false;
}

void OmniChairSystem::apply_stick(const rammp::XYTwist &sample) {
  // logger_.info("Joystick x={:.2f} y={:.2f} twist={:.2f} buttons={}", sample.x, sample.y,
  //              sample.twist, static_cast<uint32_t>(sample.buttons));

  const float joyx = apply_stick_deadband(sample.x, kStickXDeadband);
  const float joyy = apply_stick_deadband(sample.y, kStickYDeadband);
  const float joyz = apply_stick_deadband(sample.twist, kStickZDeadband);

  // map joystick axes to chair velocities based on drive mode (mode_, set from the HMI)
  float cmd_vx, cmd_vy, cmd_omega;
  float mode_accel_omega, mode_decel_omega;

  if (mode_ == 0) {
    // wheelchair: Y=drive, X=turn, Z=strafe
    cmd_vy = joyy * max_vy;
    cmd_vx = joyz * max_vx_wc;
    cmd_omega = joyx * max_turn;

    mode_accel_omega = max_accel * OMEGA_ACCEL_BOOST;
    mode_decel_omega = max_decel * OMEGA_ACCEL_BOOST;
  } else {
    cmd_vy = joyy * max_vy;
    cmd_vx = joyx * max_vx_omni;
    cmd_omega = joyz * max_omega;

    mode_accel_omega = max_accel * OMEGA_ACCEL_BOOST * 0.8;
    mode_decel_omega = max_decel * OMEGA_ACCEL_BOOST * 0.8;
  }

  // velocity filtering
  double kvx = selectFilter(cmd_vx, pre_vxfilter);
  double kvy = selectFilter(cmd_vy, pre_vyfilter);
  double kw = selectFilter(cmd_omega, pre_omegafilter);
  vxfilter = filter(cmd_vx, kvx, pre_vxfilter);
  vyfilter = filter(cmd_vy, kvy, pre_vyfilter);
  omegafilter = filter(cmd_omega, kw, pre_omegafilter);

  bool joy_neutral = (joyx == 0.0f) && (joyy == 0.0f) && (joyz == 0.0f);

  float vx_decel = max_decel;
  float vy_decel = max_decel;
  float w_decel = mode_decel_omega;
  if (joy_neutral) {
    vx_decel = hard_decel;
    vy_decel = hard_decel;
    w_decel = hard_decel * (mode_decel_omega / max_decel);
  }

  // start accel boost
  float cur_speed = std::sqrt(pre_vxfilter * pre_vxfilter + pre_vyfilter * pre_vyfilter);
  float vx_accel = max_accel;
  float vy_accel = max_accel;
  if (cur_speed < START_ACCEL_RAMP_VEL) {
    float blend_a = cur_speed / START_ACCEL_RAMP_VEL;
    vx_accel = start_accel + blend_a * (max_accel - start_accel);
    vy_accel = start_accel + blend_a * (max_accel - start_accel);
  }

  vxfilter = limitAcceleration(pre_vxfilter, vxfilter, vx_accel, vx_decel);
  vyfilter = limitAcceleration(pre_vyfilter, vyfilter, vy_accel, vy_decel);
  omegafilter = limitAcceleration(pre_omegafilter, omegafilter, mode_accel_omega, w_decel);

  // combined accel/decel cap for linear motion
  float dvx = vxfilter - pre_vxfilter;
  float dvy = vyfilter - pre_vyfilter;
  float accel_mag = std::sqrt(dvx * dvx + dvy * dvy);

  float linear_delta_cap = joy_neutral ? hard_decel : max_decel;

  if (accel_mag > linear_delta_cap) {
    float accel_scale = linear_delta_cap / accel_mag;
    vxfilter = pre_vxfilter + dvx * accel_scale;
    vyfilter = pre_vyfilter + dvy * accel_scale;
  }

  // total xy velocity magnitude cap
  float v_mag = std::sqrt(vxfilter * vxfilter + vyfilter * vyfilter);
  if (v_mag > max_v_mag) {
    float v_scale = max_v_mag / v_mag;
    vxfilter *= v_scale;
    vyfilter *= v_scale;
  }

  pre_vxfilter = vxfilter;
  pre_vyfilter = vyfilter;
  pre_omegafilter = omegafilter;

  // Heading hold: pure forward/back (no sideways or turn input) keeps the heading it
  // started with. Added to the turn rate only, so it never feeds back into the filters.
  const bool pure_y = cmd_vy != 0.0f && cmd_vx == 0.0f && cmd_omega == 0.0f; // forward/back
  const bool pure_x = cmd_vx != 0.0f && cmd_vy == 0.0f && cmd_omega == 0.0f; // strafe

  float omega_out = omegafilter;
  if (yaw_ok_ && (pure_y || pure_x) && std::fabs(omegafilter) < 0.02) {
    if (!heading_hold_) {
      heading_hold_ = true;
      heading_target_ = yaw_;
      // logger_.info("Heading hold: target {:.1f} deg", heading_target_);
    }
    const float err = wrap180(heading_target_ - yaw_);
    if (std::fabs(err) > kYawDeadband)
      omega_out += kHeadingSign * std::clamp(kHeadingKp * err, -kHeadingMaxCorr, kHeadingMaxCorr);
    // logger_.info_rate_limited("hold: target={:.1f} yaw={:.1f} err={:.1f}", heading_target_, yaw_,
    // err);
  } else {
    heading_hold_ = false;
  }

  // Inverse kinematics: (x, y, twist) -> each wheel's speed along its drive direction.
  raw_w1 = -vxfilter * std::cos(alpha1) + vyfilter * std::sin(alpha1) - R * omega_out;
  raw_w2 = -vxfilter * std::cos(alpha2) + vyfilter * std::sin(alpha2) - R * omega_out;
  raw_w3 = -vxfilter * std::cos(alpha3) + vyfilter * std::sin(alpha3) - R * omega_out;

  // strafe blend factor
  float totalV = std::fabs(vxfilter) + std::fabs(vyfilter);
  float blend = 0.0;
  if (totalV > 0.01) {
    blend = std::fabs(vxfilter) / totalV;
    blend = std::pow(blend, 1.8);
  }

  // per-wheel direction-specific compensation
  float comp_w1_strafe;
  if (vxfilter < 0)
    comp_w1_strafe = COMP_W1_STRAFE_RIGHT;
  else
    comp_w1_strafe = COMP_W1_STRAFE_LEFT;
  float comp_w1 = COMP_W1_FWD + blend * (comp_w1_strafe - COMP_W1_FWD);

  float comp_w2_strafe;
  float comp_w3_strafe;
  if (vxfilter < 0) {
    comp_w2_strafe = COMP_W2_STRAFE_RIGHT;
    comp_w3_strafe = COMP_W3_STRAFE_RIGHT;
  } else {
    comp_w2_strafe = COMP_W2_STRAFE_LEFT;
    comp_w3_strafe = COMP_W3_STRAFE_LEFT;
  }

  float base_w2 = chooseComp(COMP_W2_POS, COMP_W2_NEG, raw_w2);
  float comp_w2 = base_w2 + blend * (comp_w2_strafe - base_w2);

  float base_w3 = chooseComp(COMP_W3_POS, COMP_W3_NEG, raw_w3);
  float comp_w3 = base_w3 + blend * (comp_w3_strafe - base_w3);

  wheel1 = raw_w1 * comp_w1;
  wheel2 = raw_w2 * comp_w2;
  wheel3 = raw_w3 * comp_w3;

  // wheel-level accel limiting
  float w1_accel = max_accel * (1.0 + blend * 0.8);
  float w1_decel = max_decel * (1.0 + blend * 3.0);
  wheel1 = limitAcceleration(prevWheel1, wheel1, w1_accel, w1_decel);
  wheel2 = limitAcceleration(prevWheel2, wheel2, max_accel, max_decel);
  wheel3 = limitAcceleration(prevWheel3, wheel3, max_accel, max_decel);
  prevWheel1 = wheel1;
  prevWheel2 = wheel2;
  prevWheel3 = wheel3;

  // normalize so no wheel clips
  float maxWheel = std::max(std::max(std::fabs(wheel1), std::fabs(wheel2)), std::fabs(wheel3));
  if (maxWheel > 1.0) {
    wheel1 /= maxWheel;
    wheel2 /= maxWheel;
    wheel3 /= maxWheel;
  }

  // per-wheel deadband
  wheel1 = applyDeadband(wheel1, W1_MIN_DUTY);
  wheel2 = applyDeadband(wheel2, W2_MIN_DUTY);
  wheel3 = applyDeadband(wheel3, W3_MIN_DUTY);

  set_targets(wheel1, wheel2, wheel3);
}

// Fail-safe brakes: HIGH releases, LOW engages. Release as soon as any wheel is
// commanded; engage only after the wheels have been at zero for ~500 ms.
void OmniChairSystem::update_brakes() {
  constexpr float kMoving = 0.01f;
  const bool moving = std::fabs(target1_) > kMoving || std::fabs(target2_) > kMoving ||
                      std::fabs(target3_) > kMoving;
  if (moving) {
    brake_hold_ticks_ = 0;
    set_brakes(true);
  } else if (brake_hold_ticks_ < kBrakeEngageTicks) {
    ++brake_hold_ticks_;
  } else {
    set_brakes(false);
  }
}

void OmniChairSystem::set_brakes(bool release) {
  const uint32_t level = release ? 1 : 0;
  gpio_set_level(brk1, level);
  gpio_set_level(brk2, level);
  gpio_set_level(brk3, level);
}
