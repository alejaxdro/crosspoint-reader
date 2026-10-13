#include "TinyStoryStore.h"

#include <HalStorage.h>
#include <Logging.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "TinyStarterStories.generated.h"

// Upgrade only the unchanged bundled Pip story; retain its complete folder for rollback.
void TinyStoryStore::upgradePuppy() {
  static constexpr struct {
    const char* name;
    uint32_t hash;
  } original[] = {
      {"01.json", 0x51e35be9u}, {"02.json", 0x183938c8u}, {"03.json", 0xa0a6037bu},       {"04.json", 0xe101eb54u},
      {"05.json", 0xeabd17d8u}, {"06.json", 0x69405a0du}, {"manifest.json", 0xe61732c0u},
  };
  static constexpr const char* backup = "/.crosspoint/story-backups/puppy-v1";
  if (!Storage.exists("/stories/puppy/manifest.json") || Storage.exists(backup)) return;
  char path[96];
  size_t size;
  for (const auto& file : original) {
    snprintf(path, sizeof(path), "/stories/puppy/%s", file.name);
    if (!readJson(path, size) || TinyStory::checksum(reinterpret_cast<const uint8_t*>(json), size) != file.hash) return;
  }
  if (!Storage.ensureDirectoryExists("/.crosspoint/story-backups") || !Storage.rename("/stories/puppy", backup)) {
    LOG_ERR("STORY", "Could not back up original puppy story; keeping it unchanged");
  }
}

void TinyStoryStore::installStarters() {
  char directory[64] = {};
  char manifest[96] = {};
  bool published = false;
  bool failed = false;
  for (const auto& asset : TINY_STARTER_FILES) {
    const char* slash = strrchr(asset.path, '/');
    const size_t length = slash - asset.path;
    if (strncmp(directory, asset.path, length) != 0 || directory[length] != '\0') {
      memcpy(directory, asset.path, length);
      directory[length] = '\0';
      snprintf(manifest, sizeof(manifest), "%s/manifest.json", directory);
      published = Storage.exists(manifest);
      failed = !published && !Storage.ensureDirectoryExists(directory);
    }
    if (published || failed) continue;
    HalFile file;
    if (!Storage.openFileForWrite("STORY", asset.path, file) ||
        file.write(asset.json, strlen(asset.json)) != strlen(asset.json)) {
      LOG_ERR("STORY", "Failed to install %s", asset.path);
      failed = true;
    } else {
      file.flush();
    }
  }
}

bool TinyStoryStore::readJson(const char* path, size_t& size) {
  HalFile file;
  if (!Storage.openFileForRead("STORY", path, file)) return false;
  size = file.size();
  if (!size || size > TinyStory::MAX_JSON_BYTES || file.read(json, size) != static_cast<int>(size)) {
    LOG_ERR("STORY", "Invalid or incomplete JSON: %s", path);
    return false;
  }
  json[size] = '\0';
  return true;
}

bool TinyStoryStore::readMetadata(const char* id, TinyStory::Metadata& out) {
  char path[96];
  size_t size;
  snprintf(path, sizeof(path), "/stories/%s/manifest.json", id);
  if (!Storage.exists(path)) return false;
  if (!readJson(path, size) || !parser.parseMetadata(json, size, id, out)) {
    LOG_ERR("STORY", "Invalid manifest: %s", path);
    return false;
  }
  TinyStory::Page checked;
  for (uint8_t i = 1; i <= out.pages; ++i) {
    snprintf(path, sizeof(path), "/stories/%s/%02u.json", id, i);
    if (!readJson(path, size) || !parser.parsePage(json, size, checked)) {
      LOG_ERR("STORY", "Invalid or missing page: %s", path);
      return false;
    }
  }
  return true;
}

void TinyStoryStore::initialize() {
  upgradePuppy();
  installStarters();
  for (uint16_t i = 0; i < 8; ++i) strcpy(ids[i], TinyStory::ART_NAMES[i]);
  auto directory = Storage.open("/stories");
  if (directory && directory.isDirectory()) {
    while (bookCount < TinyStory::MAX_BOOKS) {
      auto entry = directory.openNextFile();
      if (!entry) break;
      if (!entry.isDirectory()) continue;
      char id[TinyStory::ID_SIZE] = {};
      entry.getName(id, sizeof(id));
      if (!TinyStory::validId(id)) continue;
      bool duplicate = false;
      for (uint16_t i = 0; i < bookCount; ++i)
        if (!strcmp(id, ids[i])) duplicate = true;
      // Reuse the active metadata as scan scratch before a book is opened.
      if (!duplicate && readMetadata(id, active)) strcpy(ids[bookCount++], id);
    }
  }
  // SD directory iteration order is stable neither across uploads nor deletions.
  for (uint16_t i = 8; i < bookCount; ++i)
    for (uint16_t j = i + 1; j < bookCount; ++j)
      if (strcmp(ids[j], ids[i]) < 0) {
        char temp[TinyStory::ID_SIZE];
        strcpy(temp, ids[i]);
        strcpy(ids[i], ids[j]);
        strcpy(ids[j], temp);
      }
  active = {};
  loadShelf(0);
}

void TinyStoryStore::loadShelf(uint16_t start) {
  for (uint16_t slot = 0; slot < 8; ++slot) {
    covers[slot] = {};
    const uint16_t index = start + slot;
    if (index >= bookCount) continue;
    if (!readMetadata(ids[index], covers[slot])) {
      covers[slot] = {};
      covers[slot].art = index < 8 ? index : 0;
      snprintf(covers[slot].title, sizeof(covers[slot].title), "%.24s", ids[index]);
    }
  }
}

bool TinyStoryStore::readPage(uint8_t number) {
  if (number == 0 || number == active.pages + 1) {
    current = {};
    return true;
  }
  TinyStory::Page candidate;
  char path[96];
  size_t size;
  snprintf(path, sizeof(path), "/stories/%s/%02u.json", ids[activeIndex], number);
  if (!readJson(path, size) || !parser.parsePage(json, size, candidate)) {
    LOG_ERR("STORY", "Invalid page: %s", path);
    return false;
  }
  current = candidate;
  return true;
}

bool TinyStoryStore::readProgress(char slot, TinyStory::Progress& out) {
  char path[96];
  uint8_t bytes[TinyStory::PROGRESS_BYTES];
  snprintf(path, sizeof(path), "/.crosspoint/stories/%s.%c", ids[activeIndex], slot);
  if (!Storage.exists(path)) return false;
  HalFile file;
  if (!Storage.openFileForRead("STORY", path, file) || file.size() != sizeof(bytes) ||
      file.read(bytes, sizeof(bytes)) != sizeof(bytes) ||
      !TinyStory::decodeProgress(bytes, active.revision, active.pages, out)) {
    LOG_ERR("STORY", "Ignoring invalid/stale progress: %s", path);
    return false;
  }
  return true;
}

bool TinyStoryStore::open(uint16_t index) {
  if (index >= bookCount || !save()) return false;
  if (!readMetadata(ids[index], active)) return false;
  activeIndex = index;
  TinyStory::Progress a, b;
  const bool haveA = readProgress('a', a), haveB = readProgress('b', b);
  progress = haveA && (!haveB || !TinyStory::newer(b.sequence, a.sequence)) ? a : haveB ? b : TinyStory::Progress{};
  progress.revision = active.revision;
  if (progress.completed) progress.page = 0;
  progress.completed = false;
  return readPage(progress.page);
}

bool TinyStoryStore::turnTo(uint8_t number, uint32_t now) {
  if (number > active.pages + 1 || !readPage(number)) return false;
  progress.page = number;
  progress.completed = false;
  changedAt = now;
  dirty = true;
  return true;
}

void TinyStoryStore::complete(uint32_t now) {
  progress.completed = true;
  changedAt = now;
  dirty = true;
}

bool TinyStoryStore::save() {
  if (!dirty) return true;
  char path[96];
  uint8_t bytes[TinyStory::PROGRESS_BYTES];
  auto next = progress;
  ++next.sequence;
  const char slot = next.sequence & 1 ? 'a' : 'b';
  snprintf(path, sizeof(path), "/.crosspoint/stories/%s.%c", ids[activeIndex], slot);
  TinyStory::encodeProgress(bytes, next);
  if (!Storage.ensureDirectoryExists("/.crosspoint/stories")) {
    LOG_ERR("STORY", "Cannot create progress directory");
    return false;
  }
  {
    HalFile file;
    if (!Storage.openFileForWrite("STORY", path, file) || file.write(bytes, sizeof(bytes)) != sizeof(bytes)) {
      LOG_ERR("STORY", "Progress write failed: %s", path);
      return false;
    }
    file.flush();
  }
  TinyStory::Progress verify;
  if (!readProgress(slot, verify) || verify.sequence != next.sequence || verify.page != next.page ||
      verify.completed != next.completed) {
    LOG_ERR("STORY", "Progress verification failed: %s", path);
    return false;
  }
  progress = next;
  dirty = false;
  return true;
}

void TinyStoryStore::imagePath(char* out, size_t capacity, const char* name, uint16_t index) const {
  snprintf(out, capacity, "/stories/%s/%s", ids[index], name);
}
