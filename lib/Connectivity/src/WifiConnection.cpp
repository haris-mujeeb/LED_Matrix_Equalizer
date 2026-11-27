#include "WifiConnection.h"

#include <WiFi.h>

void WifiConnection::begin(const WifiConfig& cfg) {
  cfg_ = cfg;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(cfg_.hostname);
  WiFi.setSleep(false);  // lower latency for OTA
  WiFi.begin(cfg_.ssid, cfg_.password);
  lastAttemptMs_ = millis();
}

bool WifiConnection::connectBlocking() {
  const uint32_t start = millis();
  while (!connected() && millis() - start < cfg_.connectTimeoutMs) delay(100);
  return connected();
}

void WifiConnection::loop() {
  const bool now = connected();
  if (now && !wasConnected_) {
    Serial.printf("[wifi] connected, IP %s, RSSI %d dBm\n", ip().c_str(), rssi());
  } else if (!now && wasConnected_) {
    Serial.println("[wifi] connection lost");
  }
  wasConnected_ = now;

  if (!now && millis() - lastAttemptMs_ >= cfg_.retryIntervalMs) {
    Serial.println("[wifi] reconnecting...");
    WiFi.disconnect();
    WiFi.begin(cfg_.ssid, cfg_.password);
    lastAttemptMs_ = millis();
  }
}

bool WifiConnection::connected() const { return WiFi.status() == WL_CONNECTED; }
String WifiConnection::ip() const { return WiFi.localIP().toString(); }
int WifiConnection::rssi() const { return WiFi.RSSI(); }
