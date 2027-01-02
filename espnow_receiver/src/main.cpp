#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <string.h>
#include "../../src/comms/EspNowPacket.h"
#include "ReceiverPage.h"

// Set this to the current channel used by the vario's Wi-Fi AP.
#ifndef PV_ESPNOW_CHANNEL
#define PV_ESPNOW_CHANNEL 1
#endif
#ifndef PV_RECEIVER_AP_PASSWORD
#define PV_RECEIVER_AP_PASSWORD "paravario"
#endif

namespace {
const char* const kApSsid = "ParaVario-RX";

WebServer server(80);
// Written by the ESP-NOW callback (Wi-Fi task), read by the loop: all under frameMux.
portMUX_TYPE frameMux = portMUX_INITIALIZER_UNLOCKED;
uint8_t latestFrame[espnowpacket::kSize] = {};
espnowpacket::LossCounter loss;
uint32_t received = 0, bad = 0, lastRxMs = 0;

// Arduino core 2.x (espressif32@7.0.1) callback: the first argument is the sender's MAC address.
void onReceive(const uint8_t*, const uint8_t* data, int len) {
  const bool ok = len > 0 && espnowpacket::valid(data, (size_t)len);
  const uint32_t now = millis();
  portENTER_CRITICAL(&frameMux);
  if (ok) {
    memcpy(latestFrame, data, espnowpacket::kSize);
    loss.add(data[1]);  // here, not when the page asks: every frame has to be counted
    ++received;
    lastRxMs = now;
  } else {
    ++bad;
  }
  portEXIT_CRITICAL(&frameMux);
}

const char* jsonBool(bool v) { return v ? "true" : "false"; }

void handleTelemetry() {
  uint8_t p[espnowpacket::kSize];
  portENTER_CRITICAL(&frameMux);
  memcpy(p, latestFrame, sizeof(p));
  const uint32_t rx = received, invalid = bad, lost = loss.lost;
  const long age = rx ? (long)(millis() - lastRxMs) : -1L;
  portEXIT_CRITICAL(&frameMux);

  const espnowpacket::Telemetry t = espnowpacket::decode(p);
  char json[640];
  snprintf(json, sizeof(json),
    "{\"valid\":%s,\"ageMs\":%ld,\"seq\":%u,\"received\":%lu,\"bad\":%lu,\"lost\":%lu,"
    "\"gpsFix\":%s,\"baro\":%s,\"flying\":%s,\"speedOk\":%s,\"battery\":%d,"
    "\"lat\":%.7f,\"lon\":%.7f,\"msl\":%.1f,\"agl\":%.1f,\"vario\":%.2f,"
    "\"speed\":%.2f,\"track\":%.0f,\"sats\":%u,\"channel\":%d}",
    jsonBool(rx > 0), age, t.seq, (unsigned long)rx, (unsigned long)invalid, (unsigned long)lost,
    jsonBool(t.gpsFix), jsonBool(t.baroOk), jsonBool(t.flying), jsonBool(t.speedOk), t.batteryPct,
    t.lat, t.lon, t.mslM, t.aglM, t.varioMs, t.speedMs, t.trackDeg, t.sats, PV_ESPNOW_CHANNEL);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  WiFi.mode(WIFI_AP_STA);
  WiFi.disconnect();
  const uint8_t protocols = WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR;
  esp_err_t e = esp_wifi_set_protocol(WIFI_IF_AP, protocols);
  if (e != ESP_OK) Serial.printf("enable LR failed: %d\n", (int)e);
  e = esp_wifi_set_protocol(WIFI_IF_STA, protocols);
  if (e != ESP_OK) Serial.printf("enable LR on STA failed: %d\n", (int)e);
  if (!WiFi.softAP(kApSsid, PV_RECEIVER_AP_PASSWORD, PV_ESPNOW_CHANNEL, false, 4)) {
    Serial.println("Receiver access point failed");
  }
  e = esp_now_init();
  if (e != ESP_OK) {
    Serial.printf("ESP-NOW init failed: %d\n", (int)e);
    return;
  }
  esp_now_register_recv_cb(onReceive);

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", kReceiverHtml); });
  server.on("/api/telemetry", HTTP_GET, handleTelemetry);
  server.begin();
  Serial.printf("ParaVario receiver ready; channel %d; AP %s; password %s; IP %s\n",
    PV_ESPNOW_CHANNEL, kApSsid, PV_RECEIVER_AP_PASSWORD, WiFi.softAPIP().toString().c_str());
}

// The dashboard, and once a second a line of counters on the serial port.
void loop() {
  server.handleClient();
  static uint32_t lastPrintMs = 0;
  if (millis() - lastPrintMs >= 1000) {
    lastPrintMs = millis();
    portENTER_CRITICAL(&frameMux);
    const uint32_t rx = received, invalid = bad, lost = loss.lost;
    portEXIT_CRITICAL(&frameMux);
    Serial.printf("received %lu, lost %lu, invalid %lu\n", (unsigned long)rx, (unsigned long)lost, (unsigned long)invalid);
  }
  delay(2);
}
