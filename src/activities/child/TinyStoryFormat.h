#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace TinyStory {
constexpr uint8_t VERSION = 1;
constexpr uint8_t MAX_PAGES = 16;
constexpr size_t ID_SIZE = 33;
constexpr size_t TITLE_SIZE = 25;
constexpr size_t TEXT_SIZE = 65;
constexpr size_t IMAGE_SIZE = 49;
constexpr size_t MAX_JSON_BYTES = 1024;
constexpr uint16_t MAX_BOOKS = 32;

inline bool validId(const char* value) {
  if (!value || !*value || strlen(value) >= ID_SIZE) return false;
  for (const char* p = value; *p; ++p)
    if (!(*p >= 'a' && *p <= 'z') && !(*p >= '0' && *p <= '9') && *p != '-' && *p != '_') return false;
  return true;
}
inline bool validImage(const char* value) {
  if (!value || strlen(value) >= IMAGE_SIZE) return false;
  if (!*value) return true;
  const size_t length = strlen(value);
  if (length < 5 || strcmp(value + length - 4, ".bmp")) return false;
  for (size_t i = 0; i < length - 4; ++i)
    if (!(value[i] >= 'a' && value[i] <= 'z') && !(value[i] >= '0' && value[i] <= '9') && value[i] != '-' &&
        value[i] != '_')
      return false;
  return true;
}
inline bool validText(const char* value, size_t capacity) {
  if (!value || !*value || strlen(value) >= capacity) return false;
  for (const auto* p = reinterpret_cast<const unsigned char*>(value); *p; ++p)
    if (*p < 32 || *p > 126) return false;
  return true;
}
constexpr const char* ART_NAMES[] = {"gabriel", "unicorn", "puppy", "dragon", "kitten", "prince", "witch", "wolf"};
constexpr const char* SCENE_NAMES[] = {"hello", "ball", "roll",    "box", "friends", "play",
                                       "hat",   "wind", "get-hat", "mat", "nap"};
inline int artIndex(const char* name) {
  for (int i = 0; i < 8; ++i)
    if (name && strcmp(name, ART_NAMES[i]) == 0) return i;
  return -1;
}
inline int sceneIndex(const char* name) {
  for (int i = 0; i < 11; ++i)
    if (name && strcmp(name, SCENE_NAMES[i]) == 0) return i;
  return -1;
}
struct Metadata {
  char title[TITLE_SIZE] = {};
  char cover[IMAGE_SIZE] = {};
  uint32_t revision = 0;
  uint8_t pages = 0;
  uint8_t art = 0;
};
struct Page {
  char text[TEXT_SIZE] = {};
  char image[IMAGE_SIZE] = {};
  uint8_t scene = 0;
};
struct Progress {
  uint32_t sequence = 0;
  uint32_t revision = 0;
  uint8_t page = 0;
  bool completed = false;
};
constexpr size_t PROGRESS_BYTES = 20;
inline uint32_t read32(const uint8_t* p) {
  return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}
inline void write32(uint8_t* p, uint32_t n) {
  for (unsigned i = 0; i < 4; ++i) p[i] = n >> (8 * i);
}
inline uint32_t checksum(const uint8_t* bytes, size_t size) {
  uint32_t hash = 2166136261u;
  for (size_t i = 0; i < size; ++i) hash = (hash ^ bytes[i]) * 16777619u;
  return hash;
}
inline void encodeProgress(uint8_t* bytes, const Progress& p) {
  memcpy(bytes, "JTR1", 4);
  write32(bytes + 4, p.revision);
  write32(bytes + 8, p.sequence);
  bytes[12] = p.page;
  bytes[13] = p.completed;
  bytes[14] = 0;
  bytes[15] = 0;
  write32(bytes + 16, checksum(bytes, 16));
}
inline bool decodeProgress(const uint8_t* bytes, uint32_t revision, uint8_t pages, Progress& p) {
  if (memcmp(bytes, "JTR1", 4) || read32(bytes + 16) != checksum(bytes, 16) || read32(bytes + 4) != revision ||
      bytes[12] > pages + 1 || bytes[13] > 1 || (bytes[13] && bytes[12] != pages + 1))
    return false;
  p = {read32(bytes + 8), revision, bytes[12], bytes[13] != 0};
  return true;
}
inline bool newer(uint32_t a, uint32_t b) { return a != b && uint32_t(a - b) < 0x80000000u; }
}  // namespace TinyStory
