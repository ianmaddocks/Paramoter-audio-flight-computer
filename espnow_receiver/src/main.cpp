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

WebServer server(80);
portMUX_TYPE frameMux = portMUX_INITIALIZER_UNLOCKED;
uint8_t latestFrame[espnowpacket::kSize] = {};
volatile bool framePending = false;
volatile uint32_t received = 0, bad = 0, lastRxMs = 0;
uint32_t lostPackets = 0;
uint8_t lastSeq = 0;
bool haveSeq = false;

void onReceive(const esp_now_recv_info_t*, const uint8_t* data, int len) {
  if (!espnowpacket::valid(data, (size_t)len)) {
    portENTER_CRITICAL(&frameMux); ++bad; portEXIT_CRITICAL(&frameMux);
    return;
  }
  portENTER_CRITICAL(&frameMux);
  memcpy(latestFrame, data, espnowpacket::kSize);
  framePending = true;
  ++received;
  lastRxMs = millis();
  portEXIT_CRITICAL(&frameMux);
}

void handleTelemetry() {
  uint8_t p[espnowpacket::kSize] = {};
  uint32_t rx = 0, invalid = 0, age = UINT32_MAX;\n  bool newFrame = false;
  portENTER_CRITICAL(&frameMux);
  memcpy(p, latestFrame, sizeof(p));
  rx = received;
  invalid = bad;
  if (lastRxMs) age = millis() - lastRxMs;
  portEXIT_CRITICAL(&frameMux);

  const bool valid = rx > 0 && age != UINT32_MAX;
  const uint8_t flags = p[2], seq = p[1];
  if (framePending) {
    if (haveSeq) lostPackets += (uint8_t)(seq - lastSeq - 1);
    lastSeq = seq;
    haveSeq = true;
    framePending = false;
  }
  const int32_t lat = (int32_t)espnowpacket::get32(p + 4);
  const int32_t lon = (int32_t)espnowpacket::get32(p + 8);
  const int32_t msl = (int32_t)espnowpacket::get32(p + 12);
  const int16_t agl = (int16_t)espnowpacket::get16(p + 16);
  const int16_t vario = (int16_t)espnowpacket::get16(p + 18);
  const uint16_t speed = espnowpacket::get16(p + 20);
  const uint16_t track = espnowpacket::get16(p + 22);

  char json[640];
  snprintf(json, sizeof(json),
    "{\\"valid\\":%s,\\"ageMs\\":%ld,\\"seq\\":%u,\\"received\\":%lu,\\"bad\\":%lu,\\"lost\\":%lu,"
    "\\"gpsFix\\":%s,\\"baro\\":%s,\\"flying\\":%s,\\"speedOk\\":%s,\\"battery\\":%u,"
    "\\"lat\\":%.7f,\\"lon\\":%.7f,\\"msl\\":%.1f,\\"agl\\":%.1f,\\"vario\\":%.2f,"
    "\\"speed\\":%.2f,\\"track\\":%u,\\"sats\\":%u,\\"channel\\":%u}",
    valid ? "true" : "false", age == UINT32_MAX ? -1L : (long)age, seq,
    (unsigned long)rx, (unsigned long)invalid, (unsigned long)lostPackets,
    (flags & espnowpacket::GpsFix) ? "true" : "false",
    (flags & espnowpacket::BaroOk) ? "true" : "false",
    (flags & espnowpacket::Flying) ? "true" : "false",
    (flags & espnowpacket::SpeedOk) ? "true" : "false",
    p[3], lat / 1e7, lon / 1e7, msl / 10.0, agl / 10.0,
    vario / 100.0, speed / 100.0, track, p[24], PV_ESPNOW_CHANNEL);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  WiFi.mode(WIFI_AP_STA);
  WiFi.disconnect();
  esp_err_t e = esp_wifi_set_protocol(WIFI_IF_AP, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR);
  if (e != ESP_OK) Serial.printf("enable LR failed: %d\\n", (int)e);
  e = esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR);\n  if (e != ESP_OK) Serial.printf("enable LR on STA failed: %d\\n", (int)e);\n  if (!WiFi.softAP("ParaVario-RX", PV_RECEIVER_AP_PASSWORD, PV_ESPNOW_CHANNEL, false, 4)) {
    Serial.println("Receiver access point failed");
  }
  e = esp_now_init();
  if (e != ESP_OK) { Serial.printf("ESP-NOW init failed: %d\\n", (int)e); return; }
  esp_now_register_recv_cb(onReceive);

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", kReceiverHtml); });
  server.on("/api/telemetry", HTTP_GET, handleTelemetry);
  server.begin();
  Serial.printf("ParaVario receiver ready; channel %d; AP %s; password %s; IP %s\\n",
    PV_ESPNOW_CHANNEL, "ParaVario-RX", PV_RECEIVER_AP_PASSWORD, WiFi.softAPIP().toString().c_str());
  Serial.println("Connect to ParaVario-RX and open http://192.168.4.1/");
}

void loop() {
  server.handleClient();
  delay(2);
}
