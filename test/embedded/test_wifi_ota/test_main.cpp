// On-device Wi-Fi + OTA test. Needs include/secrets.h.
// The last test keeps the OTA service open for 60 s: run
//   pio run -e esp32c3_ota -t upload
// from another terminal during that window to prove OTA works end-to-end.
#include <Arduino.h>
#include <unity.h>

#include "OtaService.h"
#include "WifiConnection.h"
#include "config.h"
#include "secrets_loader.h"

static WifiConnection wifi;
static OtaService ota;
static bool otaStarted = false;

void setUp() {}
void tearDown() {}

void test_wifi_connects() {
  WifiConfig c;
  c.ssid = WIFI_SSID;
  c.password = WIFI_PASSWORD;
  c.hostname = cfg::HOSTNAME;
  c.connectTimeoutMs = cfg::WIFI_CONNECT_TIMEOUT_MS;
  wifi.begin(c);
  TEST_ASSERT_TRUE_MESSAGE(wifi.connectBlocking(), "Wi-Fi did not connect - check secrets.h");
  Serial.printf("IP %s RSSI %d dBm\n", wifi.ip().c_str(), wifi.rssi());
}

void test_signal_strength_ok() {
  TEST_ASSERT_GREATER_THAN_INT_MESSAGE(-80, wifi.rssi(), "weak signal, OTA may be unreliable");
}

void test_ota_service_starts() {
  OtaCallbacks cb;
  cb.onStart = []() { otaStarted = true; };
  cb.onProgress = [](float p) { Serial.printf("OTA %3d%%\r", (int)(p * 100)); };
  ota.begin(cfg::HOSTNAME, OTA_PASSWORD, cb);
  ota.handle();
  TEST_ASSERT_TRUE(ota.running());
}

void test_ota_window() {
  Serial.printf("OTA open for 60 s at %s.local - upload now if you want to test it\n", cfg::HOSTNAME);
  const uint32_t t0 = millis();
  while (millis() - t0 < 60000) {
    wifi.loop();
    ota.handle();
    delay(5);
  }
  if (!otaStarted) TEST_IGNORE_MESSAGE("no OTA upload attempted in the window");
}

void setup() {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_wifi_connects);
  RUN_TEST(test_signal_strength_ok);
  RUN_TEST(test_ota_service_starts);
  RUN_TEST(test_ota_window);
  UNITY_END();
}

void loop() {}
