#pragma once
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
class HalFile {
 public:
  std::filesystem::path path;
  std::fstream stream;
  std::vector<std::filesystem::path> entries;
  size_t cursor = 0;
  HalFile() = default;
  explicit HalFile(std::filesystem::path p, bool write = false) : path(p) {
    if (std::filesystem::is_directory(p)) {
      for (auto& e : std::filesystem::directory_iterator(p)) entries.push_back(e.path());
    } else
      stream.open(p, std::ios::binary | (write ? std::ios::out | std::ios::trunc : std::ios::in));
  }
  explicit operator bool() const { return stream.is_open() || isDirectory(); }
  bool isDirectory() const { return !path.empty() && std::filesystem::is_directory(path); }
  HalFile openNextFile() { return cursor < entries.size() ? HalFile(entries[cursor++]) : HalFile(); }
  void getName(char* out, size_t n) { snprintf(out, n, "%s", path.filename().c_str()); }
  size_t size() const { return std::filesystem::file_size(path); }
  int read(void* p, size_t n) {
    stream.read(static_cast<char*>(p), n);
    return stream.gcount();
  }
  size_t write(const void* p, size_t n) {
    stream.write(static_cast<const char*>(p), n);
    return stream ? n : 0;
  }
  void flush() { stream.flush(); }
};
class TestStorage {
 public:
  std::filesystem::path root;
  bool failWrites = false;
  bool exists(const char* p) const { return std::filesystem::exists(root / (p + 1)); }
  bool ensureDirectoryExists(const char* p) {
    if (failWrites) return false;
    std::filesystem::create_directories(root / (p + 1));
    return true;
  }
  bool rename(const char* from, const char* to) {
    if (failWrites) return false;
    std::error_code error;
    std::filesystem::rename(root / (from + 1), root / (to + 1), error);
    return !error;
  }
  HalFile open(const char* p) { return HalFile(root / (p + 1)); }
  bool openFileForRead(const char*, const char* p, HalFile& f) {
    f = HalFile(root / (p + 1));
    return bool(f);
  }
  bool openFileForWrite(const char*, const char* p, HalFile& f) {
    if (failWrites) return false;
    f = HalFile(root / (p + 1), true);
    return bool(f);
  }
};
inline TestStorage Storage;
