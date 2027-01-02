#include "EspNowFeed.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <string.h>
#include "Log.h"
#include "comms/EspNowPacket.h"

namespace {
constexpr uint32_t kSendEveryMs = 200;  // 5 Hz
const uint8_t kBroadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
}

bool EspNowFeed::begin() {
  // The vario's AP is already running. ESP-NOW shares that radio and its current channel.
  // LR is enabled alongside 802.11b so normal AP operation remains available.
  esp_err_t e = esp_wifi_set_protocol(WIFI_IF_AP, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR);
  if (e != ESP_OK) {
    LOGW("ESPNOW", "could not enable long-range Wi-Fi mode (%d)", (int)e);
    return false;
  }
  e = esp_now_init();
  if (e != ESP_OK) {
    LOGW("ESPNOW", "init failed (%d)", (int)e);
    return false;
  }
  // Enabling the LR protocol only allows it: without this ESP-NOW still sends at 1 Mbit/s 802.11b.
  e = esp_wifi_config_espnow_rate(WIFI_IF_AP, WIFI_PHY_RATE_LORA_250K);
  if (e != ESP_OK) LOGW("ESPNOW", "could not set the long-range rate (%d): normal range", (int)e);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, kBroadcast, sizeof(kBroadcast));
  peer.channel = 0;  // current AP channel
  peer.ifidx = WIFI_IF_AP;
  peer.encrypt = false;
  e = esp_now_add_peer(&peer);
  if (e != ESP_OK && e != ESP_ERR_ESPNOW_EXIST) {
    LOGW("ESPNOW", "broadcast peer failed (%d)", (int)e);
    esp_now_deinit();
    return false;
  }
  ready_ = true;
  LOGI("ESPNOW", "long-range broadcast ready on AP channel %u", (unsigned)WiFi.channel());
  return true;
}

void EspNowFeed::update(const NavState& nav, int batteryPct) {
  if (!ready_ || !nav.ms || nav.ms - lastSendMs_ < kSendEveryMs) return;
  lastSendMs_ = nav.ms;
  espnowpacket::Telemetry t;
  t.seq = sequence_++;
  t.gpsFix = nav.fix;
  t.baroOk = nav.baroOk;
  t.flying = nav.flying;
  t.speedOk = nav.speedOk;
  t.batteryPct = batteryPct;
  t.lat = nav.lat;
  t.lon = nav.lon;
  t.mslM = nav.altMslM;
  t.aglM = nav.aglM;
  t.varioMs = nav.varioMs;
  t.speedMs = nav.speedMs;
  t.trackDeg = nav.trackDeg;
  t.sats = nav.sats;
  uint8_t p[espnowpacket::kSize];
  espnowpacket::encode(t, p);
  const esp_err_t e = esp_now_send(kBroadcast, p, sizeof(p));
  if (e != ESP_OK) LOGD("ESPNOW", "send queued with error %d", (int)e);
}
