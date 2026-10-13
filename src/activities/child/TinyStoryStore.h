#pragma once

#include "TinyStoryFormat.h"
#include "TinyStoryJson.h"

class TinyStoryStore {
 public:
  void initialize();
  void loadShelf(uint16_t start);
  uint16_t count() const { return bookCount; }
  const TinyStory::Metadata& cover(uint16_t slot) const { return covers[slot]; }
  bool preview(uint16_t index) const { return index >= 3 && index < 8; }
  bool open(uint16_t index);
  bool turnTo(uint8_t page, uint32_t now);
  void complete(uint32_t now);
  bool save();
  bool due(uint32_t now) const {
    return dirty && uint32_t(now - changedAt) >= 1000 && uint32_t(now - attemptedAt) >= 3000;
  }
  const TinyStory::Metadata& metadata() const { return active; }
  const TinyStory::Page& page() const { return current; }
  uint8_t position() const { return progress.page; }
  void imagePath(char* out, size_t capacity, const char* name, uint16_t index) const;
  void noteSaveAttempt(uint32_t now) { attemptedAt = now; }

 private:
  char ids[TinyStory::MAX_BOOKS][TinyStory::ID_SIZE] = {};
  TinyStory::Metadata covers[8];
  TinyStory::Metadata active;
  TinyStory::Page current;
  TinyStory::Progress progress;
  TinyStoryJson parser;
  char json[TinyStory::MAX_JSON_BYTES + 1] = {};
  uint16_t bookCount = 8;
  uint16_t activeIndex = 0;
  uint32_t changedAt = 0;
  uint32_t attemptedAt = 0;
  bool dirty = false;
  bool readJson(const char* path, size_t& size);
  bool readMetadata(const char* id, TinyStory::Metadata& out);
  bool readPage(uint8_t number);
  bool readProgress(char slot, TinyStory::Progress& out);
  void upgradePuppy();
  static void installStarters();
};
