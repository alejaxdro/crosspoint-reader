#pragma once

#include <ArduinoJson.h>

#include <cstddef>
#include <cstring>

#include "TinyStoryFormat.h"

// A reusable arena bounds parser memory without heap churn on page turns.
class TinyStoryArena final : public ArduinoJson::Allocator {
 public:
  void reset() { used = 0; }
  void* allocate(size_t size) override {
    constexpr size_t alignment = alignof(std::max_align_t);
    if (size > sizeof(bytes) - sizeof(Header)) return nullptr;
    const size_t total = (sizeof(Header) + size + alignment - 1) / alignment * alignment;
    if (total > sizeof(bytes) - used) return nullptr;
    auto* header = reinterpret_cast<Header*>(bytes + used);
    header->size = size;
    used += total;
    return header + 1;
  }
  void deallocate(void*) override {}
  void* reallocate(void* ptr, size_t size) override {
    if (!ptr) return allocate(size);
    auto* header = static_cast<Header*>(ptr) - 1;
    if (size <= header->size) return ptr;
    void* result = allocate(size);
    if (result) memcpy(result, ptr, header->size);
    return result;
  }

 private:
  struct alignas(std::max_align_t) Header {
    size_t size;
  };
  alignas(std::max_align_t) uint8_t bytes[6144] = {};
  size_t used = 0;
};

class TinyStoryJson {
 public:
  TinyStoryJson() : doc(&arena) {}
  bool parseMetadata(char* input, size_t size, const char* id, TinyStory::Metadata& out) {
    if (!parse(input, size) || !TinyStory::validId(id) || !doc["version"].is<unsigned>() ||
        doc["version"].as<unsigned>() != TinyStory::VERSION || !doc["id"].is<const char*>() ||
        strcmp(doc["id"].as<const char*>(), id) || !doc["revision"].is<uint32_t>() ||
        doc["revision"].as<uint32_t>() == 0 || !doc["pages"].is<unsigned>() || doc["pages"].as<unsigned>() < 1 ||
        doc["pages"].as<unsigned>() > TinyStory::MAX_PAGES)
      return false;
    const char* title = doc["title"] | "";
    if (!doc["cover"].isNull() && !doc["cover"].is<const char*>()) return false;
    const char* cover = doc["cover"] | "";
    const int art = TinyStory::artIndex(doc["art"] | "");
    if (!TinyStory::validText(title, TinyStory::TITLE_SIZE) || !TinyStory::validImage(cover) || art < 0) return false;
    out = {};
    strcpy(out.title, title);
    strcpy(out.cover, cover);
    out.revision = doc["revision"].as<uint32_t>();
    out.pages = doc["pages"].as<uint8_t>();
    out.art = art;
    return true;
  }
  bool parsePage(char* input, size_t size, TinyStory::Page& out) {
    if (!parse(input, size) || (!doc["image"].isNull() && !doc["image"].is<const char*>()) ||
        (!doc["scene"].isNull() && !doc["scene"].is<const char*>()))
      return false;
    const char* text = doc["text"] | "";
    const char* image = doc["image"] | "";
    const int scene = TinyStory::sceneIndex(doc["scene"] | "hello");
    if (!TinyStory::validText(text, TinyStory::TEXT_SIZE) || !TinyStory::validImage(image) || scene < 0) return false;
    out = {};
    strcpy(out.text, text);
    strcpy(out.image, image);
    out.scene = scene;
    return true;
  }

 private:
  TinyStoryArena arena;
  JsonDocument doc;
  bool parse(char* input, size_t size) {
    doc.clear();
    arena.reset();
    return size && size <= TinyStory::MAX_JSON_BYTES &&
           !deserializeJson(doc, input, size, DeserializationOption::NestingLimit(4)) && doc.is<JsonObject>();
  }
};
