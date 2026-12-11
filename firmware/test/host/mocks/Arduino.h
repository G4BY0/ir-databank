// Host-side stand-in for the parts of the Arduino core the tested files use.
#pragma once

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#define OUTPUT 1
#define INPUT 0
#define HIGH 1
#define LOW 0
#define F(text) (text)

inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline void delay(unsigned long) {}

// Minimal Arduino String
class String {
 public:
  String() = default;
  String(const char* text) : text_(text ? text : "") {}
  String(const std::string& text) : text_(text) {}
  String(int value) : text_(std::to_string(value)) {}
  String(unsigned value) : text_(std::to_string(value)) {}
  const char* c_str() const { return text_.c_str(); }
  unsigned length() const { return static_cast<unsigned>(text_.size()); }
  String substring(unsigned from) const { return from < text_.size() ? String(text_.substr(from)) : String(); }
  String& operator+=(const String& other) { text_ += other.text_; return *this; }
  bool operator==(const char* other) const { return text_ == other; }
 private:
  std::string text_;
};

struct SerialMock {
  void println(const char* = "") {}
  void print(const char*) {}
  void flush() {}
};
inline SerialMock Serial;
