#pragma once
#include <stddef.h>

#include <string>

#include "ModeManager.h"

// Text command interface shared by USB serial and the web API, so both
// control the device in exactly the same way. Replies start with "OK" or
// "ERR". No hardware access (host-testable).
//
//   help                    list commands
//   status                  current mode, effect, brightness, speed
//   list                    all effects per mode
//   mode <music|animation|off|next>
//   effect <name|number>    number is 1-based; a name from another mode
//                           switches to that mode
//   next | prev             next / previous effect
//   brightness <0-255>      (alias: b)
//   speed <1-10>            (alias: s)
//   on | off                off = blank; on = back to the last mode
//   json                    status as JSON (used by the web page)
class CommandProcessor {
 public:
  explicit CommandProcessor(ModeManager& modes, Mode defaultOnMode = Mode::Animation)
      : modes_(modes), lastOnMode_(defaultOnMode) {}

  std::string execute(const std::string& line);
  std::string statusText() const;
  std::string statusJson() const;
  std::string listText() const;
  static const char* helpText();

 private:
  std::string ok() const { return "OK " + statusText(); }
  ModeManager& modes_;
  Mode lastOnMode_;
};

// Collects characters from a byte stream into lines (\n, \r or \r\n).
class LineReader {
 public:
  static constexpr size_t kMaxLine = 128;

  // Returns true when `c` completed a non-empty line; read it with line().
  bool feed(char c);
  const std::string& line() const { return line_; }

 private:
  std::string buf_, line_;
  bool overflow_ = false;
};
