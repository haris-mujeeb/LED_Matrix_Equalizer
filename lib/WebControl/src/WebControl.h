#pragma once
#include <Arduino.h>

#include <functional>

class WebServer;

// Tiny HTTP control panel. It knows nothing about modes or effects: every
// request is handed to the same text-command callback that USB serial uses.
//
//   GET /                 control page (mode/effect buttons, sliders)
//   GET /api/cmd?c=next   run one command, plain-text reply ("OK ..."/"ERR ...")
//   GET /api/status       current state as JSON
class WebControl {
 public:
  using CommandFn = std::function<String(const String& line)>;
  using StatusFn = std::function<String()>;

  ~WebControl();
  // Can be called before Wi-Fi is up; the server starts on the first
  // handle() call that sees a connection.
  void begin(uint16_t port, CommandFn onCommand, StatusFn onStatus);
  void handle(bool networkUp);  // call every loop iteration
  bool running() const { return server_ != nullptr; }

 private:
  void start();
  uint16_t port_ = 80;
  CommandFn onCommand_;
  StatusFn onStatus_;
  bool configured_ = false;
  WebServer* server_ = nullptr;
};
