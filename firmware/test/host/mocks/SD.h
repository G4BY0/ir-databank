// In-memory microSD card for host tests: same File/SD calls as the ESP32 SD library.
#pragma once

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "Arduino.h"

#define FILE_READ "r"
#define FILE_WRITE "w"
#define FILE_APPEND "a"

struct MockCard {
  std::map<std::string, std::string> files;  // path -> content
  std::set<std::string> folders;
  size_t opens = 0;   // files and folders opened: slow on a real card, it searches the folder each time
  void clear() { files.clear(); folders.clear(); folders.insert("/"); opens = 0; }
};
inline MockCard& card() {
  static MockCard instance{{}, {"/"}, 0};
  return instance;
}

class File {
 public:
  File() = default;
  static File openFile(const std::string& path) { File f; f.path_ = path; f.valid_ = true; return f; }
  static File openFolder(const std::string& path) {
    File f;
    f.path_ = path;
    f.valid_ = true;
    f.folder_ = true;
    const std::string prefix = (path == "/") ? "/" : path + "/";
    auto isChild = [&](const std::string& p) {
      return p.size() > prefix.size() && p.compare(0, prefix.size(), prefix) == 0 &&
             p.find('/', prefix.size()) == std::string::npos;
    };
    for (const auto& item : card().folders) if (isChild(item)) f.children_.push_back(item);
    for (const auto& item : card().files) if (isChild(item.first)) f.children_.push_back(item.first);
    return f;
  }

  explicit operator bool() const { return valid_; }
  int available() { return (valid_ && !folder_) ? static_cast<int>(data().size() - pos_) : 0; }
  int read() { return pos_ < data().size() ? static_cast<unsigned char>(data()[pos_++]) : -1; }
  bool seek(size_t position) { if (position > data().size()) return false; pos_ = position; return true; }
  size_t size() { return data().size(); }
  size_t print(const char* text) { data().append(text); return strlen(text); }
  size_t print(char c) { data().push_back(c); return 1; }
  size_t print(int value) { return print(std::to_string(value).c_str()); }
  size_t print(unsigned value) { return print(std::to_string(value).c_str()); }
  int printf(const char* format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    const int written = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    print(buffer);
    return written;
  }
  int getWriteError() { return 0; }
  void close() { valid_ = false; }
  bool isDirectory() const { return folder_; }
  const char* name() const {
    const size_t slash = path_.find_last_of('/');
    return path_.c_str() + (slash == std::string::npos ? 0 : slash + 1);
  }
  File openNextFile() {
    if (next_ >= children_.size()) return File();
    const std::string child = children_[next_++];
    card().opens++;
    return card().folders.count(child) ? openFolder(child) : openFile(child);
  }
  String getNextFileName(bool* isDir) {
    if (next_ >= children_.size()) return String();
    const std::string child = children_[next_++];
    if (isDir) *isDir = card().folders.count(child) > 0;
    return String(child);
  }

 private:
  std::string& data() { return card().files[path_]; }
  std::string path_;
  size_t pos_ = 0;
  bool valid_ = false;
  bool folder_ = false;
  std::vector<std::string> children_;
  size_t next_ = 0;
};

class SDClass {
 public:
  bool begin(int = 5) { return true; }
  bool exists(const char* path) { return card().files.count(path) || card().folders.count(path); }
  bool mkdir(const char* path) { card().folders.insert(path); return true; }
  bool remove(const char* path) { return card().files.erase(path) > 0; }
  bool rename(const char* from, const char* to) {
    auto it = card().files.find(from);
    if (it == card().files.end()) return false;
    card().files[to] = it->second;
    card().files.erase(from);
    return true;
  }
  File open(const char* path, const char* mode = FILE_READ) {
    card().opens++;
    if (card().folders.count(path)) return File::openFolder(path);
    const std::string m(mode);
    if (m == FILE_READ && !card().files.count(path)) return File();
    if (m == FILE_WRITE) card().files[path].clear();
    if (m == FILE_APPEND) card().files[path];
    return File::openFile(path);
  }
};
inline SDClass SD;
