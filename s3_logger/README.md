# OmniChair data logger and web page

The chair's ESP32-P4 sends one line of data per control tick over a UART wire to
an ESP32-S3. The S3 creates its own Wi-Fi network and serves a web page. On a
laptop joined to that network, the page shows the data live (charts, wheel
speeds, IMU yaw, an estimated trajectory) and records **debugging sessions**
that download as titled CSV files.

```
 ESP32-P4 (chair)                ESP32-S3 (logger)                 Laptop browser
 ┌──────────────────┐  UART     ┌──────────────────────┐  Wi-Fi   ┌───────────────────┐
 │ control loop     │ 230400 Bd │ reads lines          │  HTTP +  │ live charts       │
 │ ~50 Hz:          ├──────────►│ checks them          ├─────────►│ trajectory, veer  │
 │ joystick, IMU,   │ GPIO19 →  │ relays them in       │  Server- │ records sessions  │
 │ encoders, speeds │ GPIO18    │ batches every 100 ms │  Sent    │ downloads CSVs    │
 └──────────────────┘           └──────────────────────┘  Events  └───────────────────┘
```
**Nothing is stored on the S3.** It only relays. The browser tab does the
recording, so data from a session exists only in that tab until you download it.
Rows sent while the Wi-Fi is down are lost.

---

## Contents

1. [Files](#1-files)
2. [Hardware and wiring](#2-hardware-and-wiring)
3. [Setup](#3-setup)
4. [Recording a session](#4-recording-a-session)
5. [The web page, section by section](#5-the-web-page-section-by-section)
6. [CSV file format](#6-csv-file-format)
7. [How the values are calculated](#7-how-the-values-are-calculated)
8. [Calibration and sign checks](#8-calibration-and-sign-checks)
9. [How the data moves (protocol details)](#9-how-the-data-moves-protocol-details)
10. [Limits and behaviour](#10-limits-and-behaviour)
11. [Troubleshooting](#11-troubleshooting)
12. [Changing things](#12-changing-things)
13. [Analysing a CSV in Python](#13-analysing-a-csv-in-python)

---

## 1. Files

| File | Runs on | What it does |
|---|---|---|
| `components/OmniChairSystem/src/OmniChair_system.cpp` | P4 | `init_telemetry()` sets up the UART. Each control tick, `read_encoders()` and `read_speeds()` read the RoboClaws and `send_telemetry()` sends the line. |
| `components/OmniChairSystem/include/OmniChair_system.hpp` | P4 | Pins, baud rate, wheel constants, and the members holding encoder and speed values. |
| `s3_logger/s3_logger.ino` | S3 | Arduino sketch: Wi-Fi network, web server, UART reader, relay to the browser. |
| `s3_logger/web_page.h` | browser | The whole web page (HTML, CSS, JavaScript), embedded in the sketch. |
| `s3_logger/README.md` | | This document. |

---

## 2. Hardware and wiring

All three wires to the S3 come from the **enc6 connector on the MIB**:

| Signal | MIB enc6 pin | ESP32-S3 pin | Notes |
|---|---|---|---|
| Data | **CS** (P4 GPIO 19, UART4 TX) | GPIO 18 (UART1 RX) | P4 → S3 only |
| Power | **3V3** | 3V3 | Powers the S3 |
| Ground | **GND** | GND | Shared ground; required for the data line to work |

- **The data line is enc6's CS pin.** On the MIB, P4 GPIO 19 is wired to the CS
  pin of the enc6 connector, so that's where the telemetry comes out. Nothing
  else should be plugged into enc6 while the logger uses it.
- **The S3 is powered from the MIB's 3.3 V**, through its 3V3 pin, not USB. The
  same connector's GND gives the shared ground the data line needs.
- **Don't connect the S3's USB while it's on the MIB's 3V3.** The S3 board's own
  USB regulator would then also drive the 3.3 V rail, fighting the MIB's.
  Disconnect the 3V3 wire first (keep GND) when plugging the S3 into a laptop,
  for example to re-upload the sketch.
- **If the S3 keeps resetting or its Wi-Fi drops out,** the enc6 3V3 supply may
  not cope with the S3's Wi-Fi current spikes (a few hundred mA). Power the S3
  from USB instead and keep the GND wire to the MIB.
- **3.3 V logic on both sides**, so no level shifter is needed.
- **One-way link.** The S3 never sends anything back; GPIO 17 on the S3 is
  configured as TX but isn't wired.
- **115200 baud is not enough.** Rows are about 150 bytes at up to 50 Hz,
  roughly 7.5 KB/s. The link runs at **230400 baud** (about 23 KB/s), so it's
  about one-third used.
- **Checking the line with a multimeter.** An idle UART TX line sits at 3.3 V.
  If the P4's TX pin reads 0 V while the P4 is running, it's the wrong pin, or
  the P4 isn't running this firmware.

The P4 also needs the **HMI joystick connected over Ethernet**: telemetry only
starts once the control loop starts (see [Troubleshooting](#11-troubleshooting)).

---

## 3. Setup

### P4 firmware

The telemetry code is part of the normal firmware. Build and flash as usual:

```
idf.py build
idf.py -p COM24 flash monitor
```

At boot, the monitor should show:

```
Telemetry on UART4 TX GPIO 19 at 230400 baud
...
OmniChair running          <- the control loop has started; rows are now being sent
```

### S3 (Arduino IDE)

1. **Boards Manager:** install **esp32** by Espressif Systems.
2. **Library Manager:** install **ESP Async WebServer** and **Async TCP**, both
   by **ESP32Async**. Other forks with the same names may not compile.
3. Open `s3_logger/s3_logger.ino` and select the board **ESP32S3 Dev Module**.
4. Upload.
5. Optional: open the Serial Monitor at **115200**. It prints
   `Wi-Fi "OmniChair-Log" up, open http://192.168.5.1`.

The page is compiled into the sketch, so **any change to `web_page.h` needs a
re-upload to the S3**.

---

## 4. Recording a session

1. Power the chair and the S3, and connect the HMI so the P4's control loop runs.
2. On the laptop, join the Wi-Fi **OmniChair-Log** (password `omnichair`).
   The laptop has no internet while it's on this network.
3. Open **http://192.168.5.1**. The top-right pill should turn to
   **● Chair data live**.
4. Type a **session title**, e.g. `forward test 1`. A title is required.
5. Click **Enable debugging** (or press Enter in the title box).
   - A red **● REC** badge appears with a row count.
   - The trajectory resets, so the path starts at the origin.
6. Drive the test.
7. Click **Disable & download CSV**. The browser saves `forward_test_1.csv` to
   your Downloads folder, and the page confirms how many rows were saved and
   whether any rows were lost.

**Keep the tab open while recording.** Closing or reloading it loses the session.
The page asks for confirmation before it lets you do that.

### File names

The title becomes the file name:
- spaces become `_`
- any character that isn't a letter, digit, `-` or `_` is removed
- leading and trailing `_` are trimmed
- the name is cut to 32 characters, then `.csv` is added

For example, `Forward test #1 (slow)` becomes `Forward_test_1_slow.csv`. If the
browser already has a file with that name, it adds its own suffix, such as
`(1)`.

---

## 5. The web page, section by section

The sections from top to bottom:

### Status pill (top right)

| Shows | Meaning |
|---|---|
| ○ Connecting… | Page just loaded |
| **● Chair data live** (green) | A valid row arrived from the P4 in the last second |
| **▲ No data from the chair** (amber) | The S3 is reachable, but no valid row for over 1 s |
| **▲ Logger not reachable, retrying** (red) | The browser lost the connection to the S3. It reconnects automatically. |

If the S3 receives lines it can't parse, a note under the debugging buttons says
**"N malformed lines from the P4 (check wiring / baud)"**.

### Debugging session

- the title box, **Enable debugging**, and **Disable & download CSV**
- the **REC** badge: `REC <file> · <rows> rows · <n> gaps`
  - The gap count only appears once there's at least one.
- a message line with the result of the last action. After a download it
  repeats the count: `Downloaded forward_test_1.csv (1,234 rows, 2 gaps where
  rows were lost).`

**What a gap is.** A stretch of time where rows that should have reached the page
are missing. The P4 sends a row about every 20 ms, each stamped with its own
clock (`t_ms`). While recording, the page compares each new row's `t_ms` with the
previous row's. If they're more than **200 ms** apart (roughly 9 or more rows
missing), it counts **one gap**. The check is `rec.lastT > 200` in `handleRow()`
in `web_page.h`.

Common causes:
- **The Wi-Fi between the S3 and the laptop dropped** or reconnected. Rows sent
  during the dropout are discarded.
- **The laptop or browser fell behind,** for example the tab was in the
  background or the laptop went to sleep.
- **The P4's control loop stalled.** This isn't data loss on the link, but it
  counts the same: if a RoboClaw doesn't answer, each read waits up to 100 ms,
  so a single tick can take longer than 200 ms.

Gaps are shown **only** in the REC badge and the download message, and only
counted while recording. **They are not marked in the CSV file:** no row or
column flags them. In the CSV, a gap is only visible as a jump in `t_ms`
(e.g. `4520` followed by `5210`); [section 13](#13-analysing-a-csv-in-python)
shows how to find them. The charts simply draw straight across the missing
stretch, and the trajectory skips any step longer than 0.25 s.

### IMU yaw

The card titled **IMU yaw**, directly under the debugging session: a compass on
the left, the current heading as a large number in the middle, and a small table
on the right.

| Item | Meaning |
|---|---|
| Yaw readout (large number) | The big number next to the compass, under the label "Current heading (clockwise +)", e.g. **26.1°**. It's the current IMU yaw straight from the newest row's `yaw_deg` (BNO055 heading, 0–360°), the same value as "IMU yaw" under Live values. It's the raw sensor value: the trajectory reset and the **Flip turn direction** setting don't change it. When that tick's IMU read failed, it shows "–" and a line underneath says **"No IMU reading this tick"** with a warning icon. "Clockwise +" assumes the BNO055's default mounting; check 4 in [section 8](#8-calibration-and-sign-checks) confirms it. |
| Compass | **Needle:** current yaw. **Dashed line:** the heading at the last trajectory reset. The angle between them is the drift since the reset. |
| Change since reset (right +) | Yaw now minus yaw at reset, wrapped to ±180°. The **Flip turn direction** setting applies here. |
| Turn rate (IMU) | Yaw change over the last ≥0.5 s, in °/s |
| Turn rate (encoders) | `omega_meas` from the wheel speeds, in °/s |

Comparing the two turn rates: if the **IMU says turning but the encoders don't**,
the chair is rotating without the wheels commanding it (slip or scrub). If
**both agree**, the wheels really are turning the chair.

### Trajectory

A top-down map of where the chair went since the last reset, in metres:
- **Origin (hollow circle):** the position at reset. **Up** is the direction the
  chair faced at reset.
- **Blue line:** the path. The **dot and short line** at its end show the
  current position and heading.
- **Dashed lines through the origin:** the straight-ahead and straight-sideways
  directions at reset. A perfect forward run follows the vertical line; a
  perfect strafe follows the horizontal line.
- **Scale:** the axes are equal (1 m is the same length both ways) and grow to
  fit the path, with at least a 2 m span.
- **Hover** (rest the mouse pointer near the blue path, no click needed). A dot
  marks the nearest recorded point and a box shows its values:
  ```
  t = 4.2 s          seconds since the trajectory was reset
  forward 1.85 m     distance ahead of the start
  right 0.07 m       distance right of the start (negative = left)
  heading 1.3°       how much the chair had turned at that moment
  ```
  Move along the path to read any point, e.g. exactly where a forward run
  started drifting. The box disappears when the pointer leaves the map. Hover
  needs a mouse or trackpad, so it may not work on a phone or tablet.

See [7.3](#73-trajectory-dead-reckoning) for how it's computed.

### Veer

The card to the right of the trajectory map.

| Row | Meaning |
|---|---|
| Heading change since reset | Same as "Change since reset" in the **IMU yaw** card |
| Distance travelled | Length of the path driven since the reset, m |
| Veer, pure forward/back | How much the heading turned during the latest **pure forward/back** movement |
| Veer, pure strafe | How much the heading turned during the latest **pure strafe** |

**Veer is the yaw offset during a pure movement:** how far the chair's heading
turned while it was supposed to be going straight, e.g.

```
Veer, pure forward/back    2.3° right over 3.40 m (now)
Veer, pure strafe          1.6° left over 1.59 m
```

- **2.3° right:** the heading changed by 2.3° clockwise from where it was when the
  movement started ("left" = anticlockwise). The **Flip turn direction** setting
  applies.
- **over 3.40 m:** how far the chair travelled during that movement, from the
  encoder speed.
- **(now):** the movement is still going and the value updates live. Without
  "(now)", it's the result of the last one, held until the next pure movement of
  that kind starts.
- **"–":** there hasn't been a pure movement of that kind since the reset.

**What counts as "pure".** It uses the same test as the P4's heading hold, based
on the logged joystick and the firmware's deadbands (x 0.20, y 0.20, twist 0.40):
- **pure forward/back:** only the forward/back axis (y) is pushed; x and twist are
  inside their deadbands
- **pure strafe:** only the strafe axis is pushed, and there's a strafe command.
  That's twist in wheelchair mode or x in omni mode; the other axis (turn) must be
  inside its deadband, and y too.

Anything else (turning, diagonal driving, stopped) isn't counted, so a deliberate
turn never shows up as veer. A movement **ends** as soon as it stops being pure
(for example the stick is released or a turn is added), or if rows stop arriving
for more than 250 ms. The next pure movement starts a fresh measurement.

**Reset trajectory** clears both veer rows and the distance, without starting a
new CSV. Enabling debugging also resets them.

If the deadbands in `OmniChair_system.hpp` (`kStickXDeadband`, `kStickYDeadband`,
`kStickZDeadband`) are changed, update `DB_X`, `DB_Y`, `DB_Z` in `web_page.h` to
match. Webpage has its own copy of the joystick deadbands. 

### Trajectory settings

These are saved in the browser, so they persist across reloads on that laptop.
Changing one **redraws the whole path since the last reset** with the new
setting.

| Setting | What it does |
|---|---|
| Path from | **Wheel encoders (measured)**, the default: uses the chair velocity from the wheel speeds. **Commanded speed (estimate)**: uses what the controller asked for. |
| Speed at 100% motor power | Only for the commanded path: turns the "share of power" commands into m/s. |
| Flip strafe direction | Mirrors sideways motion, if strafing right draws to the left |
| Flip turn direction | Reverses the IMU yaw sense, if the IMU is mounted upside down |

### Live values

The latest row: P4 clock (`t_ms`), joystick x/y/z, IMU yaw, and commanded strafe
and forward (as % of full motor power).

### Measured chair velocity (wheel encoders)

| Row | Meaning |
|---|---|
| Overall speed | √(vx² + vy²), m/s |
| Forward (vy) | m/s, + = forward |
| Strafe (vx, right +) | m/s, with **Flip strafe** applied |
| Direction of travel | Angle off straight ahead, e.g. `1.2° right of straight ahead`. Shows `stopped` below 0.02 m/s. |
| Turn rate (encoders) | `omega_meas` in °/s |

### Wheels

Each drive wheel's **encoder count** and **rim speed (m/s)**, exactly as the
RoboClaws report them: + = that motor's own forward direction. These are raw
values, before any sign flip for the kinematics.

| Wheel | Controller |
|---|---|
| Front | MCP1 M2 |
| Rear left | MCP2 M1 |
| Rear right | MCP1 M1 |

### IMU yaw vs joystick

Two panels on **the same time axis** (last 10 s):
- **Top: IMU yaw.** The axis zooms to the data (at least a 4° window), so small
  drift is visible. When yaw passes 359° → 0°, the line stays continuous and the
  labels keep reading 0–360°. Missing readings leave a gap.
- **Bottom: joystick** x (right +), y (forward +), z (twist, clockwise +), from −1 to 1.

**Hovering either panel** draws a crosshair in both and shows the yaw and all
three joystick values at that moment. The plot uses the raw IMU yaw, so it
works whether or not heading hold is active.

### Measured velocity (m/s) and Overall speed (m/s)

Two charts side by side, both from the encoders over the last 10 s:
- **Measured velocity (left):** forward and strafe (right +). The axis grows to
  fit, with at least ±0.5 m/s.
- **Overall speed (right):** √(forward² + strafe²). The axis starts at 0 and grows
  to fit, with at least 0.5 m/s. It has its own chart because when driving
  straight it equals the forward speed and would be hidden under that line.

They share the time axis: hovering either one shows the crosshair in both, and
the tooltip lists forward, strafe and overall speed.

### Heading change since reset (°, right +)

The same value as "Change since reset" in the **IMU yaw** card, over the last 10 s, with
at least a ±5° range.

### Latest rows

The 12 newest rows exactly as received, newest at the top. Scroll sideways to
see all 17 columns.

**Note:** here `t_ms` is the **P4 clock** (milliseconds since the P4 booted). In
the downloaded CSV it's **time since the session started**.

---

## 6. CSV file format

- comma-separated, one header row, one row per P4 control tick
- plain numbers with `.` as the decimal point and no quotes

| # | Column | Unit | Meaning |
|---|---|---|---|
| 1 | `t_ms` | ms | Time since the **first row of the session** (0 on the first row) |
| 2 | `joy_x` | −1..1 | Joystick x, + = right |
| 3 | `joy_y` | −1..1 | Joystick y, + = forward |
| 4 | `joy_z` | −1..1 | Joystick twist, + = clockwise |
| 5 | `yaw_deg` | ° | IMU heading 0–360. **Empty** if that tick's IMU read failed. |
| 6 | `vx_cmd` | share of full power | Commanded strafe, after filters, acceleration limits and the drive profile |
| 7 | `vy_cmd` | share of full power | Commanded forward, same processing |
| 8 | `enc_front` | counts | Front wheel encoder, raw (MCP1 M2) |
| 9 | `enc_rl` | counts | Rear-left encoder, raw (MCP2 M1) |
| 10 | `enc_rr` | counts | Rear-right encoder, raw (MCP1 M1) |
| 11 | `spd_front` | m/s | Front wheel rim speed, + = motor forward |
| 12 | `spd_rl` | m/s | Rear-left wheel rim speed, + = motor forward |
| 13 | `spd_rr` | m/s | Rear-right wheel rim speed, + = motor forward |
| 14 | `vx_meas` | m/s | Measured chair strafe, same sign convention as `vx_cmd` |
| 15 | `vy_meas` | m/s | Measured chair forward, + = forward |
| 16 | `omega_meas` | rad/s | Measured turn rate, same sign convention as the controller's ω |
| 17 | `speed` | m/s | Measured overall travel speed, √(vx² + vy²) |

Example:

```
t_ms,joy_x,joy_y,joy_z,yaw_deg,vx_cmd,vy_cmd,enc_front,enc_rl,enc_rr,spd_front,spd_rl,spd_rr,vx_meas,vy_meas,omega_meas,speed
0,0.000,0.800,0.000,103.81,0.0000,0.4500,-394956,-345924,-678240,-0.0170,-0.4307,-0.4267,0.0100,0.4950,0.0200,0.4951
20,0.000,0.800,0.000,103.82,0.0000,0.4500,-394895,-344384,-676714,-0.0170,-0.4307,-0.4267,0.0100,0.4950,0.0200,0.4951
```

Things to know when analysing:
- **Use `t_ms` for timing, not the row count.** Ticks are nominally 20 ms, but
  the RoboClaw reads take time and rows can be lost.
- **Gaps are not marked in the file.** There's no gap column or flag; a gap only
  shows as a jump in `t_ms` of more than 200 ms between consecutive rows (see
  [Debugging session](#debugging-session) for what causes them).
- **`yaw_deg` wraps** at 360 → 0. Unwrap it before differentiating or averaging
  (see [section 13](#13-analysing-a-csv-in-python)).
- **`vx_cmd`/`vy_cmd` and `vx_meas`/`vy_meas` use different units.** The commands
  are a share of motor power; the measured values are m/s. Compare their shape
  and timing, or scale the commands first.
- **Encoder counts are absolute.** They carry on from wherever they were when the
  session started, so subtract the first row to get distance per wheel.

---

## 7. How the values are calculated

### 7.1 Wheel speed (P4, `read_speeds()`)

Each control tick, the P4 asks each RoboClaw for its wheel's encoder speed
(`espp::Basicmicro::read_speed()`, commands 18/19) in **counts per second**,
signed. It converts to rim speed:

```
metres per count = π × wheel_diameter / counts_per_wheel_rev
                 = π × 0.254 m / 142,700 ≈ 5.59 µm

rim speed (m/s)  = counts_per_second × metres_per_count
```

| Constant (`OmniChair_system.hpp`) | Value | Source |
|---|---|---|
| `kWheelDiameterM` | 0.254 m | 10 in wheels |
| `kCountsPerWheelRev` | 142,700 | Measured by manually turning each wheel one revolution by hand (average used) |
| `R` | 0.35 m | Centre-to-wheel distance from the drive code |

### 7.2 Chair velocity (forward kinematics)

The three wheels face different directions, so each wheel's speed is a mix of
forward, sideways and turning motion. The drive code (`apply_stick()`) turns a
wanted velocity into wheel speeds:

```
w_front = −vx               − R·ω
w_rl    = 0.5·vx − 0.866·vy − R·ω
w_rr    = 0.5·vx + 0.866·vy − R·ω
```

`read_speeds()` inverts this to get the measured velocity back from the
measured wheel speeds. Rear right is driven with a negated duty, so its reading
is negated first: `w_rr = −spd_rr`.

```
vx_meas    = (w_rl + w_rr − 2·w_front) / 3          strafe
vy_meas    = (w_rr − w_rl) / √3                     forward
omega_meas = −(w_front + w_rl + w_rr) / (3·R)       turn rate
speed      = √(vx_meas² + vy_meas²)
```

Why these combinations work:
- **Adding all three wheels** cancels straight-line motion, because the wheels
  are spaced 120° apart. Only rotation is left.
- **Rear right minus rear left** cancels strafe and rotation. The two rear wheels
  turn opposite ways when the chair drives forward, so only forward motion is left.
- **Both rears minus twice the front** cancels forward motion and rotation. The
  front wheel counts double because the two rears together carry twice the
  rotation it does.

These are the exact inverse of the drive math, so `vx_meas`, `vy_meas` and
`omega_meas` use the same sign conventions as the commanded values.

### 7.3 Trajectory (dead reckoning)

The page integrates the chair's velocity, rotated by the IMU heading:

```
heading h  = yaw − yaw_at_reset            (wrapped to ±180°, × −1 if "Flip turn")
fwd, right = vy_meas, vx_meas              ("Path from: encoders"; right × −1 if "Flip strafe")
           = vy_cmd × S, vx_cmd × S        ("Path from: commanded", S = speed at 100% power)

x (right)   += (fwd·sin h + right·cos h) · Δt
y (forward) += (fwd·cos h − right·sin h) · Δt
```

- **Δt** is the time between rows from `t_ms`. Steps longer than 0.25 s or
  backwards in time (lost rows, P4 restart) are skipped, so the path doesn't
  jump.
- **When an IMU reading is missing,** the last known heading is used.
- **A new point is drawn** each time the position moves more than 5 mm.

**Limits:** the encoders measure what the wheels did, so wheel slip on the floor
still isn't captured. Errors also add up over long runs, so reset before each
test. The **Veer** rows don't depend on the trajectory: they only use the IMU yaw.

### 7.4 Veer, direction of travel and turn rates

- **Veer** = yaw at the latest row of a pure movement minus yaw at its first row,
  wrapped to ±180° (× −1 if "Flip turn"). The distance is the encoder `speed` × Δt
  summed over the movement. See [Veer](#veer) for what counts as pure.
- **Direction of travel** = atan2(strafe, forward) of the current measured velocity.
- **IMU turn rate** = change in yaw over at least 0.5 s, divided by the time.

---

## 8. Calibration and sign checks

Do these once on the real chair before trusting the numbers. Each one takes a
minute.

1. **Encoder polarity.** Drive slowly straight forward.
   - The two rear wheels' `spd_*` should be about the same size with the **same sign**.
   - The front should be about 0.
   - If the rears have opposite signs, one encoder counts backwards relative to
     its motor. Fix it in `read_speeds()` by negating that wheel's reading.
2. **Forward is positive.** While driving forward, **Forward (vy)** should be
   positive and **Direction of travel** near 0°.
3. **Strafe direction.** Strafe right. The trajectory should go right and
   "Strafe (right +)" should be positive. If not, tick **Flip strafe direction**.
4. **Turn direction.** Turn right. "Change since reset" should go positive and
   the compass needle should move clockwise. If not, tick **Flip turn direction**.
5. **Distance.** Drive a measured straight distance, for example 5 m on a tape.
   "Distance travelled" should match.
   - If it's consistently off by a percentage, adjust `kCountsPerWheelRev`. More
     counts per revolution gives a shorter reported distance.
   - For a more accurate count, turn each wheel 10 revolutions by hand and divide by 10.
6. **R (centre to wheel).** Spin in place one full turn (360° on the **IMU yaw** card).
   The encoder turn rate should match the IMU turn rate. If the encoders read
   consistently high or low, adjust `R` by the same ratio.

---

## 9. How the data moves (protocol details)

### P4 → S3 (UART)

- **UART4**, TX on **GPIO 19**, **230400 baud**, 8N1, no flow control.
- **One ASCII line per control tick,** ending in `\n`, with the **17 fields**
  from section 6. The only difference is that `t_ms` is the P4 clock
  (milliseconds since boot).
- **Sent by `send_telemetry()`** at the end of each `control_loop()` tick, after
  `read_encoders()` and `read_speeds()`.
- **It never blocks the control loop.** The UART driver has a 2 KB send buffer,
  so `uart_write_bytes()` only copies the line.
- **Nothing is sent until the control loop starts,** which needs the HMI
  joystick connected.

### On the S3

- **Each line is checked.** It must start with a digit, contain only digits,
  `-`, `.` and `,`, and have exactly 16 commas (17 fields). Anything else counts
  as **malformed** and is dropped.
- **Good lines are batched** and pushed to every open browser every **100 ms**.
- **A status message is pushed every 500 ms.** It holds the time since the last
  good row and the malformed count.
- **With no browser connected,** rows are discarded.

### S3 → browser (HTTP)
Wi-Fi details:
- network **OmniChair-Log**, password `omnichair`
- the S3 is at **192.168.5.1/24**. This is deliberately not 192.168.4.x, which
  is the P4's Ethernet link to the HMI.
- there's no internet access, so the page uses no outside libraries; the charts
  are drawn directly on `<canvas>`

---

## 10. Limits and behaviour

| Topic | Behaviour |
|---|---|
| Wi-Fi drop | Rows during the drop are lost. The REC badge counts them as **gaps**; in the CSV they appear only as a jump in `t_ms`, not as a marked row. The page reconnects by itself and recording continues. |
| Closing or reloading the tab while recording | The session is lost (the page asks first). |
| Session length | Limited by the laptop's memory. An hour at 50 Hz is about 27 MB. The trajectory keeps up to 180,000 rows (about 1 h) for redrawing after a settings change. |
| Two laptops | Both get the live data. Each records its own sessions independently. |
| Row rate | Up to 50 per second. RoboClaw read time makes the actual rate a little lower, so use `t_ms`. |
| P4 restart | `t_ms` jumps back, and the trajectory skips that step. Start a new session for clean data. |
| IMU missing | Yaw is empty in the CSV, the yaw plot shows gaps, and the trajectory keeps the last heading. |

---

## 11. Troubleshooting

| Symptom | Likely cause | What to check |
|---|---|---|
| Page won't load | Laptop not on OmniChair-Log, or wrong address | Join the network; open `http://192.168.5.1` (http, not https) |
| **Logger not reachable** | S3 off, rebooting, or out of Wi-Fi range | S3 power; Serial Monitor shows the Wi-Fi line |
| **No data from the chair**, no malformed note | The S3 receives nothing | See below |
| **Malformed lines** note | Bytes arrive but are garbled | Baud must be 230400 on both; firmware versions must match (17 columns); GND wire present |
| Data arrives but the trajectory goes the wrong way | Signs | Section 8: Flip strafe / Flip turn |
| Distances off by a constant % | Calibration | `kCountsPerWheelRev`, wheel diameter |
| Many **gaps** | Weak Wi-Fi, the laptop sleeping, or slow RoboClaw replies on the P4 | Stay close to the S3; keep the tab in the foreground; check the P4 monitor for RoboClaw read errors |

**"No data from the chair": check in this order.**
1. **Is the P4 control loop running?** The P4 monitor should show
   `OmniChair running`. If it shows `No joystick from the HMI after 20 s,
   restarting`, the HMI isn't connected, and no telemetry is sent.
2. **Is the telemetry UART up?** Look for `Telemetry on UART4 TX GPIO 19 at 230400 baud`.
3. **Wiring:** P4 **GPIO 19** → S3 **GPIO 18**, not TX to TX, plus a **GND** wire.
4. **Both boards flashed with matching versions** (230400 baud, 17 columns).
5. **Multimeter:** about 3.3 V on P4 GPIO 19 while it's running.

---

## 12. Changing things

**Adding or removing a column.** All four places must match, or every row is
rejected as malformed:
1. P4 `send_telemetry()`: the `snprintf` format and its arguments.
2. S3 `s3_logger.ino`: `kFieldsPerRow`.
3. Page `web_page.h`: `CSV_HEADER`, and the field count and parsing in `handleRow()`.
4. This README, section 6.

| To change | Where |
|---|---|
| P4 TX pin | `kTelemetryTxPin` in `OmniChair_system.hpp` |
| S3 RX pin | `kUartRxPin` in `s3_logger.ino` |
| Baud rate (both!) | `kTelemetryBaud` (P4) and `kUartBaud` (S3) |
| Wi-Fi name, password, address | `kSsid`, `kPassword`, `kIp` in `s3_logger.ino` (password at least 8 characters) |
| Wheel constants | `kCountsPerWheelRev`, `kWheelDiameterM`, `R` in `OmniChair_system.hpp` |
| Chart time window | `WINDOW_MS` in `web_page.h` (default 10 s) |
| Gap threshold | `rec.lastT > 200` in `handleRow()` in `web_page.h` |

After changing `web_page.h` or `s3_logger.ino`, re-upload the S3. After changing
the P4 files, rebuild and flash the P4.

---

## 13. Analysing a CSV in Python

An optional **example script for looking at a downloaded session file on your
laptop**, after the test is over. It isn't part of the logger and doesn't run on
the chair, the S3 or the web page; you don't need it to record or download
sessions. It's a starting point for looking at a whole session in more detail
than the live page, which only shows the last 10 s.

**To run it:**
1. Install Python with `numpy`, `pandas` and `matplotlib`:
   `pip install numpy pandas matplotlib`
2. Change `"forward_test_1.csv"` in the script to the path of your file.
3. Run it.

```python
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("forward_test_1.csv")       # empty yaw cells become NaN
t = df["t_ms"] / 1000.0                        # seconds since session start

# Unwrap yaw so 359 -> 0 doesn't look like a 359 deg jump
yaw = np.degrees(np.unwrap(np.radians(df["yaw_deg"].interpolate())))
heading_change = yaw - yaw[0]

# Gaps (lost rows)
gaps = df.loc[df["t_ms"].diff() > 200, "t_ms"]
print(f"{len(gaps)} gaps")

# Distance per wheel from the encoders
mpc = np.pi * 0.254 / 142700                   # metres per count
for col in ["enc_front", "enc_rl", "enc_rr"]:
    print(col, f"{(df[col].iloc[-1] - df[col].iloc[0]) * mpc:+.3f} m")

fig, ax = plt.subplots(3, 1, sharex=True, figsize=(9, 7))
ax[0].plot(t, heading_change); ax[0].set_ylabel("heading change (deg)")
ax[1].plot(t, df["joy_x"], label="x"); ax[1].plot(t, df["joy_y"], label="y")
ax[1].plot(t, df["joy_z"], label="z"); ax[1].set_ylabel("joystick"); ax[1].legend()
ax[2].plot(t, df["vy_meas"], label="forward"); ax[2].plot(t, df["vx_meas"], label="strafe")
ax[2].set_ylabel("m/s"); ax[2].set_xlabel("s"); ax[2].legend()
plt.tight_layout(); plt.show()
```

**What each part does:**

| Lines | What they do |
|---|---|
| `pd.read_csv(...)` | Loads the CSV into a table. Empty `yaw_deg` cells (missing IMU readings) become "no value" (NaN). |
| `t = df["t_ms"] / 1000.0` | Converts the time column to seconds since the session started, for the x-axis. |
| `np.unwrap(...)`, `heading_change` | **Fixes the yaw wrap-around.** A heading going 359° → 0° is really a 1° change, but subtracting the raw numbers gives −359°. Unwrapping removes those jumps, so you can compute how much the chair turned over the session. Missing readings are filled in from their neighbours first (`interpolate()`). |
| `gaps = ...diff() > 200` | **Finds the gaps** (lost rows): places where consecutive rows are more than 200 ms apart, and prints how many. This is the only way to see gaps in a CSV, since the file doesn't mark them. |
| `mpc = ...`, the `for` loop | **Distance each wheel rolled** during the session: the change in its encoder count times the metres per count. Useful for checking whether one wheel travelled more than the others. |
| `plt.subplots(...)` and the `plot` lines | Draws **three stacked charts** on a shared time axis: heading change, joystick x/y/z, and measured forward and strafe speed. It's like the live page's charts, but over the **whole session** instead of only the last 10 s. |
