#include "OtaService.h"

#include <ArduinoOTA.h>
#include <WiFi.h>

void OtaService::begin(const char* hostname, const char* password, const OtaCallbacks& cb) {
  hostname_ = hostname;
  password_ = password;
  cb_ = cb;
  configured_ = true;
}

void OtaService::start() {
  ArduinoOTA.setHostname(hostname_);
  if (password_ && password_[0]) ArduinoOTA.setPassword(password_);

  ArduinoOTA.onStart([this]() {
    updating_ = true;
    Serial.println("[ota] update started");
    if (cb_.onStart) cb_.onStart();
  });
  ArduinoOTA.onProgress([this](unsigned int done, unsigned int total) {
    if (cb_.onProgress && total) cb_.onProgress(static_cast<float>(done) / total);
  });
  ArduinoOTA.onEnd([this]() {
    updating_ = false;
    Serial.println("[ota] update finished, rebooting");
    if (cb_.onEnd) cb_.onEnd(true);
  });
  ArduinoOTA.onError([this](ota_error_t err) {
    updating_ = false;
    Serial.printf("[ota] error %u\n", static_cast<unsigned>(err));
    if (cb_.onEnd) cb_.onEnd(false);
  });

  ArduinoOTA.begin();
  started_ = true;
  Serial.printf("[ota] ready: %s.local (%s)\n", hostname_, WiFi.localIP().toString().c_str());
}

void OtaService::handle() {
  if (!configured_) return;
  if (!started_) {
    if (WiFi.status() == WL_CONNECTED) start();
    return;
  }
  ArduinoOTA.handle();
}
