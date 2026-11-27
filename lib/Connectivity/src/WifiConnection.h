#pragma once
#include <Arduino.h>

struct WifiConfig {
  const char* ssid = "";
  const char* password = "";
  const char* hostname = "ledeq";
  uint32_t connectTimeoutMs = 15000;   // used by connectBlocking()
  uint32_t retryIntervalMs = 10000;    // reconnect attempt spacing in loop()
};

// Non-blocking Wi-Fi station. Call loop() every iteration; it reconnects on
// its own so the display keeps running while the network is down.
class WifiConnection {
 public:
  void begin(const WifiConfig& cfg);
  bool connectBlocking();  // optional: wait up to connectTimeoutMs
  void loop();
  bool connected() const;
  String ip() const;
  int rssi() const;

 private:
  WifiConfig cfg_;
  uint32_t lastAttemptMs_ = 0;
  bool wasConnected_ = false;
};
