#include "CommandProcessor.h"

#include <ctype.h>
#include <stdlib.h>

namespace {

std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && isspace(static_cast<unsigned char>(s[a]))) ++a;
  while (b > a && isspace(static_cast<unsigned char>(s[b - 1]))) --b;
  return s.substr(a, b - a);
}

std::string lower(std::string s) {
  for (auto& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
  return s;
}

// Whole-string integer parse; false on empty/garbage.
bool parseInt(const std::string& s, long& out) {
  if (s.empty()) return false;
  char* end = nullptr;
  out = strtol(s.c_str(), &end, 10);
  return end && *end == '\0';
}

}  // namespace

const char* CommandProcessor::helpText() {
  return "Commands:\n"
         "  status | list | help | json\n"
         "  mode <music|animation|off|next>\n"
         "  effect <name|number>   (e.g. effect fire, effect 2)\n"
         "  next | prev            next/previous effect\n"
         "  brightness <0-255>     (alias b)\n"
         "  speed <1-10>           (alias s)\n"
         "  on | off";
}

std::string CommandProcessor::statusText() const {
  std::string s = "mode=";
  s += ModeManager::name(modes_.mode());
  if (modes_.effectCount() > 0) {
    s += " effect=";
    s += modes_.effectName();
  }
  s += " brightness=" + std::to_string(modes_.brightness());
  s += " speed=" + std::to_string(modes_.speed());
  return s;
}

std::string CommandProcessor::listText() const {
  std::string s;
  for (uint8_t mi = 0; mi < static_cast<uint8_t>(Mode::Count); ++mi) {
    const Mode m = static_cast<Mode>(mi);
    if (!s.empty()) s += "\n";
    s += ModeManager::name(m);
    s += ":";
    for (uint8_t i = 0; i < modes_.effectCount(m); ++i) {
      s += " " + std::to_string(i + 1) + "." + modes_.effectName(m, i);
    }
  }
  return s;
}

std::string CommandProcessor::statusJson() const {
  std::string s = "{\"mode\":\"";
  s += ModeManager::name(modes_.mode());
  s += "\",\"effect\":\"";
  s += modes_.effectName();
  s += "\",\"brightness\":" + std::to_string(modes_.brightness());
  s += ",\"speed\":" + std::to_string(modes_.speed());
  s += ",\"modes\":{";
  for (uint8_t mi = 0; mi < static_cast<uint8_t>(Mode::Count); ++mi) {
    const Mode m = static_cast<Mode>(mi);
    if (mi) s += ",";
    s += "\"";
    s += ModeManager::name(m);
    s += "\":[";
    for (uint8_t i = 0; i < modes_.effectCount(m); ++i) {
      if (i) s += ",";
      s += "\"";
      s += modes_.effectName(m, i);  // effect names are plain identifiers
      s += "\"";
    }
    s += "]";
  }
  s += "}}";
  return s;
}

std::string CommandProcessor::execute(const std::string& rawLine) {
  if (modes_.mode() != Mode::Off) lastOnMode_ = modes_.mode();

  const std::string line = trim(rawLine);
  const size_t sp = line.find_first_of(" \t");
  const std::string cmd = lower(line.substr(0, sp));
  const std::string arg = sp == std::string::npos ? "" : trim(line.substr(sp + 1));

  if (cmd.empty()) return "ERR empty command (try: help)";
  if (cmd == "help" || cmd == "?") return std::string("OK\n") + helpText();
  if (cmd == "status") return ok();
  if (cmd == "list") return "OK\n" + listText();
  if (cmd == "json") return statusJson();

  if (cmd == "mode") {
    if (lower(arg) == "next") {
      modes_.next();
      return ok();
    }
    Mode m;
    if (!ModeManager::parse(arg.c_str(), m)) return "ERR unknown mode '" + arg + "' (music, animation, off)";
    modes_.set(m);
    return ok();
  }

  if (cmd == "off") {
    modes_.set(Mode::Off);
    return ok();
  }
  if (cmd == "on") {
    if (modes_.mode() == Mode::Off) modes_.set(lastOnMode_);
    return ok();
  }

  if (cmd == "next" || cmd == "prev") {
    if (modes_.effectCount() == 0) return "ERR mode '" + std::string(ModeManager::name(modes_.mode())) + "' has no effects";
    if (cmd == "next") modes_.nextEffect(); else modes_.prevEffect();
    return ok();
  }

  if (cmd == "effect" || cmd == "e") {
    long n;
    if (parseInt(arg, n)) {
      if (modes_.effectCount() == 0) return "ERR mode '" + std::string(ModeManager::name(modes_.mode())) + "' has no effects";
      if (n < 1 || n > modes_.effectCount())
        return "ERR effect number must be 1-" + std::to_string(modes_.effectCount());
      modes_.setEffect(static_cast<uint8_t>(n - 1));
      return ok();
    }
    // Name: current mode first, then any other mode (switching to it).
    int i = modes_.findEffect(modes_.mode(), arg.c_str());
    if (i >= 0) {
      modes_.setEffect(static_cast<uint8_t>(i));
      return ok();
    }
    for (uint8_t mi = 0; mi < static_cast<uint8_t>(Mode::Count); ++mi) {
      const Mode m = static_cast<Mode>(mi);
      i = modes_.findEffect(m, arg.c_str());
      if (i >= 0) {
        modes_.setEffect(m, static_cast<uint8_t>(i));
        return ok();
      }
    }
    return "ERR unknown effect '" + arg + "' (try: list)";
  }

  if (cmd == "brightness" || cmd == "b") {
    long n;
    if (!parseInt(arg, n) || n < 0 || n > 255) return "ERR brightness must be 0-255";
    modes_.setBrightness(static_cast<uint8_t>(n));
    return ok();
  }

  if (cmd == "speed" || cmd == "s") {
    long n;
    if (!parseInt(arg, n) || n < ModeManager::kMinSpeed || n > ModeManager::kMaxSpeed)
      return "ERR speed must be " + std::to_string(ModeManager::kMinSpeed) + "-" +
             std::to_string(ModeManager::kMaxSpeed);
    modes_.setSpeed(static_cast<int>(n));
    return ok();
  }

  return "ERR unknown command '" + cmd + "' (try: help)";
}

bool LineReader::feed(char c) {
  if (c == '\n' || c == '\r') {
    const bool had = !buf_.empty() && !overflow_;
    if (had) line_ = buf_;
    buf_.clear();
    overflow_ = false;
    return had;
  }
  if (buf_.size() >= kMaxLine) {
    overflow_ = true;  // drop the whole over-long line
    return false;
  }
  buf_ += c;
  return false;
}
