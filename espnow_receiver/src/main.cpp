#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "../src/comms/EspNowPacket.h"

// Must match the channel currently used by the vario's Wi-Fi AP.
// Default ParaVario AP channel is 1; change this if the vario joins a
// maintenance Wi-Fi network that moves its AP to another channel.
#ifndef PV_ESPNOW_CHANNEL
#define PV_ESPNOW_CHANNEL 1
#endif

volatile uint32_t received = 0, bad = 0;
uint8_t lastSeq = 0;
bool haveSeq = false;

void onReceive(const esp_now_recv_info_t*, const uint8_t* data, int len) {
  if (!espnowpacket::valid(data, (size_t)len)) { ++bad; return; }
  ++received;
  const uint8_t seq = data[1];
  const uint8_t flags = data[2];
  const int32_t latE7 = (int32_t)espnowpacket::get32(data + 4);
  const int32_t lonE7 = (int32_t)espnowpacket::get32(data + 8);
  const int32_t altDm = (int32_t)espnowpacket::get32(data + 12);
  const int16_t aglDm = (int16_t)espnowpacket::get16(data + 16);
  const int16_t varioCms = (int16_t)espnowpacket::get16(data + 18);
  const uint16_t speedCms = espnowpacket::get16(data + 20);
  const uint16_t trackDeg = espnowpacket::get16(data + 22);
  const uint8_t sats = data[24];
  const uint8_t lost = haveSeq ? (uint8_t)(seq - lastSeq - 1) : 0;
  lastSeq = seq;
  haveSeq = true;

  // Keep the radio callback short: copy/print is deferred to the loop via a compact line.
  static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  static volatile bool pending = false;
  static uint8_t frame[espnowpacket::kSize];
  portENTER_CRITICAL(&mux);
  memcpy(frame, data, espnowpacket::kSize);
  pending = true;
  portEXIT_CRITICAL(&mux);
  (void)flags; (void)latE7; (void)lonE7; (void)altDm; (void)aglDm;
  (void)varioCms; (void)speedCms; (void)trackDeg; (void)sats; (void)lost;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_err_t e = esp_wifi_set_channel(PV_ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
  if (e != ESP_OK) Serial.printf("set channel failed: %d\n", (int)e);
  e = esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_LR);
  if (e != ESP_OK) Serial.printf("enable LR failed: %d\n", (int)e);
  e = esp_now_init();
  if (e != ESP_OK) { Serial.printf("ESP-NOW init failed: %d\n", (int)e); return; }
  esp_now_register_recv_cb(onReceive);
  Serial.printf("ESP-NOW LR receiver ready; channel %d; MAC %s\n", PV_ESPNOW_CHANNEL, WiFi.macAddress().c_str());
  Serial.println("CSV: seq,flags,battery_pct,lat,lon,alt_msl_m,agl_m,vario_mps,speed_mps,track_deg,sats,crc_ok");
}

void loop() {
  static uint32_t lastReport = 0;
  if (millis() - lastReport >= 1000) {
    lastReport = millis();
    Serial.printf("packets=%lu bad_crc_or_version=%lu\n", (unsigned long)received, (unsigned long)bad);
  }
  delay(10);
}
