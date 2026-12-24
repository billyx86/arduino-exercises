#ifndef ARDUINO_EXERCISES_SERIAL_READ_SHIM_HPP
#define ARDUINO_EXERCISES_SERIAL_READ_SHIM_HPP

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <deque>
#include <ostream>
#include <string>
#include <vector>

// Minimal host-side Arduino API shim for testing bounded serial-read logic
// in stringRead/stringRead.ino and serialMonitorInput/serialMonitorInput.ino.
// Sketch-level globals (such as String myColour {} and int myNumber {}) are
// provided directly by the included .ino files themselves.

constexpr int INPUT = 0;
constexpr int OUTPUT = 1;
constexpr int INPUT_PULLUP = 2;
constexpr int LOW = 0;
constexpr int HIGH = 1;

class String {
 public:
  String() = default;
  String(const char* s) : data_(s ? s : "") {}
  String(const std::string& s) : data_(s) {}
  explicit String(char c) : data_(1, c) {}

  std::size_t length() const { return data_.size(); }

  void trim() {
    std::size_t start = 0;
    while (start < data_.size() &&
           std::isspace(static_cast<unsigned char>(data_[start]))) {
      ++start;
    }
    std::size_t end = data_.size();
    while (end > start &&
           std::isspace(static_cast<unsigned char>(data_[end - 1]))) {
      --end;
    }
    data_ = data_.substr(start, end - start);
  }

  bool endsWith(const String& suffix) const {
    if (suffix.data_.size() > data_.size()) {
      return false;
    }
    return std::equal(suffix.data_.rbegin(), suffix.data_.rend(),
                      data_.rbegin());
  }

  bool endsWith(const char* suffix) const {
    return endsWith(String(suffix));
  }

  void remove(std::size_t index) {
    if (index < data_.size()) {
      data_.erase(index);
    }
  }

  void remove(std::size_t index, std::size_t count) {
    if (index < data_.size()) {
      data_.erase(index, count);
    }
  }

  void toLowerCase() {
    for (char& c : data_) {
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
  }

  long toInt() const {
    if (data_.empty()) {
      return 0;
    }
    return std::strtol(data_.c_str(), nullptr, 10);
  }

  String& operator+=(char c) {
    data_.push_back(c);
    return *this;
  }

  String& operator+=(const String& rhs) {
    data_ += rhs.data_;
    return *this;
  }

  String& operator+=(const char* rhs) {
    if (rhs) {
      data_ += rhs;
    }
    return *this;
  }

  String operator+(const String& rhs) const {
    return String(data_ + rhs.data_);
  }

  String operator+(const char* rhs) const {
    return String(data_ + (rhs ? rhs : ""));
  }

  String operator+(char c) const {
    std::string out = data_;
    out.push_back(c);
    return String(out);
  }

  bool operator==(const String& rhs) const { return data_ == rhs.data_; }
  bool operator==(const char* rhs) const {
    return data_ == (rhs ? rhs : "");
  }
  bool operator!=(const String& rhs) const { return data_ != rhs.data_; }
  bool operator!=(const char* rhs) const {
    return data_ != (rhs ? rhs : "");
  }

  const char* c_str() const { return data_.c_str(); }
  const std::string& str() const { return data_; }

  friend std::ostream& operator<<(std::ostream& os, const String& s) {
    return os << s.data_;
  }

 private:
  std::string data_;
};

inline String operator+(const char* lhs, const String& rhs) {
  return String(lhs) + rhs;
}

inline bool operator==(const char* lhs, const String& rhs) {
  return rhs == lhs;
}

inline bool operator!=(const char* lhs, const String& rhs) {
  return rhs != lhs;
}

namespace arduino_shim {

inline unsigned long g_now_ms = 0;

inline void setMillis(unsigned long ms) { g_now_ms = ms; }
inline void advanceMillis(unsigned long delta_ms) { g_now_ms += delta_ms; }

}  // namespace arduino_shim

inline unsigned long millis() { return arduino_shim::g_now_ms; }

inline void delay(unsigned long ms) { arduino_shim::advanceMillis(ms); }

inline void pinMode(int /*pin*/, int /*mode*/) {}

inline void digitalWrite(int /*pin*/, int /*value*/) {}

class MockSerial {
 public:
  struct Event {
    unsigned long arrival_ms;
    char byte;
  };

  void reset() {
    events_.clear();
    log_.clear();
  }

  // Schedule a single byte to arrive at arrival_ms (preserves FIFO order
  // among events with the same arrival timestamp).
  void scheduleByte(unsigned long arrival_ms, char byte) {
    auto it = events_.begin();
    while (it != events_.end() && it->arrival_ms <= arrival_ms) {
      ++it;
    }
    events_.insert(it, Event{arrival_ms, byte});
  }

  // Schedule all bytes of text starting at start_ms, spaced by step_ms.
  void scheduleBytes(unsigned long start_ms, const std::string& text,
                     unsigned long step_ms = 0) {
    unsigned long t = start_ms;
    for (char c : text) {
      scheduleByte(t, c);
      t += step_ms;
    }
  }

  void begin(unsigned long /*baud*/) {}

  int available() const {
    if (!events_.empty() && events_.front().arrival_ms <= millis()) {
      return 1;
    }
    return 0;
  }

  int read() {
    if (!available()) {
      return -1;
    }
    unsigned char b = static_cast<unsigned char>(events_.front().byte);
    events_.pop_front();
    return static_cast<int>(b);
  }

  void print(const char* s) {
    if (s) {
      log_ += s;
    }
  }
  void print(const String& s) { log_ += s.str(); }
  void print(char c) { log_.push_back(c); }
  void print(int v) { log_ += std::to_string(v); }
  void print(unsigned int v) { log_ += std::to_string(v); }
  void print(long v) { log_ += std::to_string(v); }
  void print(unsigned long v) { log_ += std::to_string(v); }

  void println() { log_.push_back('\n'); }
  void println(const char* s) {
    print(s);
    log_.push_back('\n');
  }
  void println(const String& s) {
    print(s);
    log_.push_back('\n');
  }
  void println(char c) {
    print(c);
    log_.push_back('\n');
  }
  void println(int v) {
    print(v);
    log_.push_back('\n');
  }
  void println(unsigned int v) {
    print(v);
    log_.push_back('\n');
  }
  void println(long v) {
    print(v);
    log_.push_back('\n');
  }
  void println(unsigned long v) {
    print(v);
    log_.push_back('\n');
  }

  const std::string& log() const { return log_; }

  bool logContains(const std::string& needle) const {
    return log_.find(needle) != std::string::npos;
  }

  std::vector<std::string> logLines() const {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start < log_.size()) {
      std::size_t nl = log_.find('\n', start);
      if (nl == std::string::npos) {
        lines.push_back(log_.substr(start));
        break;
      }
      lines.push_back(log_.substr(start, nl - start));
      start = nl + 1;
    }
    return lines;
  }

  std::size_t pendingCount() const { return events_.size(); }

 private:
  std::deque<Event> events_;
  std::string log_;
};

inline MockSerial Serial;

namespace arduino_shim {

inline void reset() {
  setMillis(0);
  Serial.reset();
}

}  // namespace arduino_shim

#endif  // ARDUINO_EXERCISES_SERIAL_READ_SHIM_HPP
