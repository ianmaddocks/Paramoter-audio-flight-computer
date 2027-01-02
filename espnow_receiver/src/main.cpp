#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <string.h>
#include "../../src/comms/EspNowPacket.h"

// Must match the channel currently used by the vario's Wi-Fi AP.
// Default ParaVario AP channel is 1; change this if the vario joins a
// maintenance Wi-Fi network that moves its AP to another channel.
#ifndef PV_ESPNOW_CHANNEL
#define PV_ESPNOW_CHANNEL 1
#endif

portMUX_TYPE frameMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool framePending = false;
uint8_t latestFrame[espnowpacket::kSize] = {};
volatile uint32_t received = 0, bad = 0;

void onReceive(const esp_now_recv_info_t*, const uint8_t* data, int len) {
  if (!espnowpacket::valid(data, (size_t)len)) { ++bad; return; }
  portENTER_CRITICAL(&frameMux);
  memcpy(latestFrame, data, espnowpacket::kSize);
  framePending = true;
  ++received;
  portEXIT_CRITICAL(&frameMux);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_err_t e = esp_wifi_set_channel(PV_ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
  if (e != ESP_OK) Serial.printf("set channel failed: %d\\n", (int)e);
  e = esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR);
  if (e != ESP_OK) Serial.printf("enable LR failed: %d\\n", (int)e);
  e = esp_now_init();
  if (e != ESP_OK) { Serial.printf("ESP-NOW init failed: %d\\n", (int)e); return; }
  esp_now_register_recv_cb(onReceive);
  Serial.printf("ESP-NOW LR receiver ready; channel %d; MAC %s\\n", PV_ESPNOW_CHANNEL, WiFi.macAddress().c_str());
  Serial.println("seq,flags,battery_pct,lat,lon,alt_msl_m,agl_m,vario_mps,speed_mps,track_deg,sats");
}

void loop() {
  static uint8_t lastSeq = 0;
  static bool haveSeq = false;
  static uint32_t lastReport = 0;
  uint8_t p[espnowpacket::kSize];
  bool got = false;
  portENTER_CRITICAL(&frameMux);
  if (framePending) {
    memcpy(p, latestFrame, sizeof(p));
    framePending = false;
    got = true;
  }
  portEXIT_CRITICAL(&frameMux);
  if (got) {
    const uint8_t seq = p[1];
    const uint8_t lost = haveSeq ? (uint8_t)(seq - lastSeq - 1) : 0;
    lastSeq = seq;
    haveSeq = true;
    const uint8_t flags = p[2];
    const int32_t lat = (int32_t)espnowpacket::get32(p + 4);
    const int32_t lon = (int32_t)espnowpacket::get32(p + 8);
    const int32_t alt = (int32_t)espnowpacket::get32(p + 12);
    const int16_t agl = (int16_t)espnowpacket::get16(p + 16);
    const int16_t vario = (int16_t)espnowpacket::get16(p + 18);
    const uint16_t speed = espnowpacket::get16(p + 20);
    const uint16_t track = espnowpacket::get16(p + 22);
    Serial.printf("%u,%u,%u,%.7f,%.7f,%.1f,%.1f,%.2f,%.2f,%u,%u,lost=%u\\n",
      seq, flags, p[3], lat / 1e7, lon / 1e7, alt / 10.0, agl / 10.0,
      vario / 100.0, speed / 100.0, track, p[24], lost);
  }
  if (millis() - lastReport >= 5000) {
    lastReport = millis();
    Serial.printf("# packets=%lu bad_crc_or_version=%lu\\n", (unsigned long)received, (unsigned long)bad);
  }
  delay(5);
}
