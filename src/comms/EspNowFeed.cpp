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
  uint8_t p[espnowpacket::kSize] = {};
  p[0] = espnowpacket::kVersion;
  p[1] = sequence_++;
  if (nav.fix) p[2] |= espnowpacket::GpsFix;
  if (nav.baroOk) p[2] |= espnowpacket::BaroOk;
  if (nav.flying) p[2] |= espnowpacket::Flying;
  if (nav.speedOk) p[2] |= espnowpacket::SpeedOk;
  p[3] = (uint8_t)constrain(batteryPct, 0, 100);
  espnowpacket::put32(p + 4, (uint32_t)espnowpacket::signed32(nav.fix ? nav.lat : 0.0, 1e7));
  espnowpacket::put32(p + 8, (uint32_t)espnowpacket::signed32(nav.fix ? nav.lon : 0.0, 1e7));
  espnowpacket::put32(p + 12, (uint32_t)espnowpacket::signed32(nav.altMslM, 10.0));
  espnowpacket::put16(p + 16, (uint16_t)espnowpacket::signed16(nav.aglM, 10.0f));
  espnowpacket::put16(p + 18, (uint16_t)espnowpacket::signed16(nav.varioMs, 100.0f));
  const float speed = nav.speedMs > 0 ? nav.speedMs : 0;
  const long speedCm = lroundf(speed * 100.0f);
  espnowpacket::put16(p + 20, (uint16_t)(speedCm < 0 ? 0 : speedCm > 65535 ? 65535 : speedCm));
  const long track = nav.trackDeg >= 0 ? lroundf(nav.trackDeg) : 0;
  espnowpacket::put16(p + 22, (uint16_t)(track > 359 ? 359 : track));
  p[24] = nav.sats;
  espnowpacket::seal(p);
  const esp_err_t e = esp_now_send(kBroadcast, p, sizeof(p));
  if (e != ESP_OK) LOGD("ESPNOW", "send queued with error %d", (int)e);
}
