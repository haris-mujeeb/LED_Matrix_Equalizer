#pragma once
#include <Arduino.h>

#include <functional>

struct OtaCallbacks {
  std::function<void()> onStart;
  std::function<void(float progress)> onProgress;  // 0..1
  std::function<void(bool success)> onEnd;
};

// Wraps ArduinoOTA. begin() can be called before Wi-Fi is up: the service
// starts itself the first time handle() sees a connection.
class OtaService {
 public:
  void begin(const char* hostname, const char* password, const OtaCallbacks& cb);
  void handle();  // call every loop iteration
  bool running() const { return started_; }
  bool updating() const { return updating_; }

 private:
  void start();
  const char* hostname_ = nullptr;
  const char* password_ = nullptr;
  OtaCallbacks cb_;
  bool configured_ = false;
  bool started_ = false;
  bool updating_ = false;
};
