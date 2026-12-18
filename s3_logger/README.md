# OmniChair Wi-Fi logger (ESP32-S3)

The P4 sends one CSV line per control tick (~50 Hz) over UART. This Arduino sketch
turns it into a web page you open from a laptop: live values, joystick and heading
charts, an estimated trajectory with veer readouts, and debugging sessions that
each download as their own titled CSV. Nothing is stored on the S3: it only relays
the data, and the page in the browser does the recording.

## Wiring

| P4 (ESP32-P4-ETH) | ESP32-S3 |
|---|---|
| GPIO 19 (UART4 TX) | GPIO 18 (RX) |
| GND | GND |

One-way, 230400 baud, 3.3 V on both sides. The pins are `kTelemetryTxPin` in
`components/OmniChairSystem/include/OmniChair_system.hpp` and `kUartRxPin` in
`s3_logger.ino` if you need to move them.

## Flashing the S3 (Arduino IDE)

1. Boards Manager: install **esp32** by Espressif Systems.
2. Library Manager: install **ESP Async WebServer** and **Async TCP** (both by ESP32Async).
3. Open `s3_logger/s3_logger.ino` and select **ESP32S3 Dev Module**.
4. Upload. The USB serial monitor (115200) prints the address.

## Using it

1. Join the Wi-Fi **OmniChair-Log** (password `omnichair`) and open <http://192.168.5.1>.
   The laptop has no internet while it is on this network.
2. The header shows **Chair data live** once rows arrive from the P4.
3. Type a session title and click **Enable debugging**. The page starts collecting
   rows for a new CSV named after the title (`forward test 1` becomes
   `forward_test_1.csv`) and the trajectory resets.
4. Drive the test, then click **Disable & download CSV**. The file downloads to the
   laptop.

The session only exists in that browser tab until it downloads: closing or
reloading the tab loses it (the page asks first), and rows sent while the Wi-Fi is
down are lost. The REC badge counts these as **gaps**.

CSV columns:

| Column | Meaning |
|---|---|
| `t_ms` | ms from the start of the session |
| `joy_x`, `joy_y`, `joy_z` | joystick, -1..1 |
| `yaw_deg` | IMU heading, empty if that tick's read failed |
| `vx_cmd`, `vy_cmd` | commanded strafe / forward, share of full motor power |
| `enc_front`, `enc_rl`, `enc_rr` | raw encoder counts (front, rear left, rear right) |
| `spd_front`, `spd_rl`, `spd_rr` | wheel rim speed in m/s, + = that motor's forward |
| `vx_meas`, `vy_meas` | measured strafe / forward of the chair, m/s |
| `omega_meas` | measured turn rate from the encoders, rad/s |
| `speed` | measured overall travel speed, m/s |

## Trajectory

The path is dead reckoning starting at the origin facing up: velocity integrated
along the IMU heading. **Path from** picks the velocity:

- **Wheel encoders (measured)**, the default: the chair velocity worked out from the
  three wheel speeds, so wheel-speed differences that make the chair veer show up.
- **Commanded speed (estimate)**: what the controller asked for. It only shows veer
  from the chair rotating, and needs **Speed at 100% motor power** set by driving a
  measured distance.

Before trusting it:

- Strafe right: the path should go right, otherwise tick **Flip strafe direction**.
- Turn right: the heading change should be positive, otherwise tick **Flip turn
  direction** (the IMU is mounted the other way up).

The **Veer** row reports the sideways offset over the distance driven (forward
runs) or the forward/back offset over the distance strafed (strafe runs), with the
angle off the straight line.
