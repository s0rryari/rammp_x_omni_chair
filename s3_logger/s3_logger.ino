// OmniChair Wi-Fi logger for an ESP32-S3 (Arduino).
//
// The P4 sends one CSV line per control tick (~50 Hz) over UART (see send_telemetry()):
//   t_ms,joy_x,joy_y,joy_z,yaw_deg,vx_cmd,vy_cmd,
//   enc_front,enc_rl,enc_rr,spd_front,spd_rl,spd_rr,vx_meas,vy_meas,omega_meas,speed
// This sketch only relays those lines live to the web page; nothing is stored on
// the S3. The page itself records a debugging session and downloads it as a CSV,
// so rows sent while the Wi-Fi is down are lost.
//
// Join the "OmniChair-Log" Wi-Fi from the laptop and open http://192.168.5.1
// Libraries: "ESP Async WebServer" and "Async TCP" (both by ESP32Async).

#include <Arduino.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>

#include "web_page.h"

// Wi-Fi network the S3 creates (no router needed)
static const char *kSsid = "OmniChair-Log";
static const char *kPassword = "omnichair"; // at least 8 characters
// 192.168.5.x: the P4's Ethernet link to the HMI already uses 192.168.4.x
static const IPAddress kIp(192, 168, 5, 1);
static const IPAddress kNetmask(255, 255, 255, 0);

// UART from the P4: P4 GPIO 19 (TX) -> S3 GPIO 18 (RX), and GND -> GND
static constexpr int kUartRxPin = 18;
static constexpr int kUartTxPin = 17;         // not wired, the link is one-way
static constexpr uint32_t kUartBaud = 230400; // must match kTelemetryBaud on the P4
static constexpr int kFieldsPerRow = 17;

static constexpr uint32_t kPushPeriodMs = 100;   // rows go to the browser in batches
static constexpr uint32_t kStatusPeriodMs = 500; // link status to the browser
static constexpr size_t kMaxPending = 8192;      // batch cap if the browser falls behind

AsyncWebServer server(80);
AsyncEventSource events("/events");

static String g_pending;           // rows not yet pushed, separated by ';'
static uint32_t g_last_row_ms = 0; // millis() of the last good row from the P4
static uint32_t g_bad_rows = 0;    // malformed lines (wiring / baud problems)

static String status_json() {
  const uint32_t age = g_last_row_ms ? millis() - g_last_row_ms : UINT32_MAX;
  return "{\"link_age_ms\":" + String(age) + ",\"bad_rows\":" + String(g_bad_rows) + "}";
}

static bool valid_row(const char *line) {
  int commas = 0;
  for (const char *p = line; *p; ++p) {
    if (*p == ',')
      ++commas;
    else if (!isdigit(static_cast<unsigned char>(*p)) && *p != '-' && *p != '.')
      return false;
  }
  return commas == kFieldsPerRow - 1 && isdigit(static_cast<unsigned char>(line[0]));
}

static void handle_row(const char *line) {
  if (!valid_row(line)) {
    ++g_bad_rows;
    return;
  }
  g_last_row_ms = millis();
  if (g_pending.length() < kMaxPending) {
    if (!g_pending.isEmpty())
      g_pending += ';';
    g_pending += line;
  }
}

void setup() {
  Serial.begin(115200); // USB serial, for messages only

  Serial1.setRxBufferSize(4096);
  Serial1.begin(kUartBaud, SERIAL_8N1, kUartRxPin, kUartTxPin);

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(kIp, kIp, kNetmask);
  WiFi.softAP(kSsid, kPassword);
  Serial.printf("Wi-Fi \"%s\" up, open http://%s\n", kSsid, WiFi.softAPIP().toString().c_str());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r) { r->send(200, "text/html", kWebPage); });
  events.onConnect([](AsyncEventSourceClient *client) {
    client->send(status_json().c_str(), "status", millis());
  });
  server.addHandler(&events);
  server.begin();
}

void loop() {
  static char line[256];
  static size_t len = 0;
  while (Serial1.available()) {
    const char c = static_cast<char>(Serial1.read());
    if (c == '\n') {
      line[len] = '\0';
      if (len > 0)
        handle_row(line);
      len = 0;
    } else if (c != '\r') {
      if (len < sizeof(line) - 1)
        line[len++] = c;
      else
        len = 0; // overlong: drop it, the next newline resyncs
    }
  }

  const uint32_t now = millis();
  static uint32_t last_push = 0, last_status = 0;
  if (now - last_push >= kPushPeriodMs) {
    last_push = now;
    if (!g_pending.isEmpty() && events.count() > 0)
      events.send(g_pending.c_str(), "rows", now);
    g_pending = ""; // no browser connected: the rows are dropped
  }
  if (now - last_status >= kStatusPeriodMs) {
    last_status = now;
    if (events.count() > 0)
      events.send(status_json().c_str(), "status", now);
  }
  delay(2);
}
