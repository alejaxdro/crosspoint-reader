#ifdef NDEBUG
#undef NDEBUG
#endif
#include <HalStorage.h>

#include <cassert>

#include "src/activities/child/TinyStoryStore.h"
int main(int argc, char** argv) {
  assert(argc == 2);
  const auto base = std::filesystem::path(argv[1]);
  for (const bool customized : {false, true}) {
    Storage.root = base / (customized ? "custom" : "upgrade");
    const auto folder = Storage.root / "stories/puppy";
    std::filesystem::create_directories(folder);
    for (const auto& file : std::filesystem::directory_iterator("test/tiny_reader/fixtures/puppy-v1"))
      std::filesystem::copy_file(file.path(), folder / file.path().filename());
    if (customized) std::ofstream(folder / "01.json") << R"({"text":"My own puppy.","scene":"hello"})";
    TinyStoryStore migration;
    Storage.failWrites = true;
    migration.initialize();
    assert(std::filesystem::exists(folder / "manifest.json"));
    Storage.failWrites = false;
    migration.initialize();
    assert(migration.open(2));
    assert(migration.metadata().revision == (customized ? 1 : 2));
    assert(std::string(migration.metadata().title) == (customized ? "Puppy" : "Scout"));
    assert(Storage.exists("/.crosspoint/story-backups/puppy-v1/manifest.json") == !customized);
    assert(migration.turnTo(1, 100));
    assert(std::string(migration.page().text) == (customized ? "My own puppy." : "This is Scout."));
  }
  Storage.root = base / "normal";
  TinyStoryStore store;
  store.initialize();
  assert(store.count() == 8 && store.cover(0).pages == 6 && store.open(0) && store.position() == 0);
  for (unsigned i = 0; i < 8; ++i) {
    assert(store.cover(i).pages == 6);
    assert(store.open(i));
    assert(store.metadata().pages == 6);
  }
  assert(store.open(0));
  assert(store.turnTo(3, 100));
  assert(!store.due(500));
  assert(store.due(4000));
  assert(store.save());
  TinyStoryStore reboot;
  reboot.initialize();
  assert(reboot.open(0) && reboot.position() == 3);
  assert(reboot.turnTo(4, 5000));
  Storage.failWrites = true;
  assert(!reboot.save());
  Storage.failWrites = false;
  assert(reboot.save());
  // Damage the newest slot: the previous complete record remains usable.
  std::ofstream(Storage.root / ".crosspoint/stories/gabriel.b", std::ios::trunc) << "bad";
  TinyStoryStore recovery;
  recovery.initialize();
  assert(recovery.open(0) && recovery.position() == 3);
  assert(recovery.turnTo(7, 9000));
  recovery.complete(9000);
  assert(recovery.save());
  assert(recovery.open(0) && recovery.position() == 0);
  assert(recovery.turnTo(2, 10000));
  assert(recovery.save());
  // A malformed next page does not replace the visible page or position.
  std::ofstream(Storage.root / "stories/gabriel/03.json", std::ios::trunc) << "bad";
  assert(!recovery.turnTo(3, 11000) && recovery.position() == 2);
  assert(std::string(recovery.page().text) == "Gabriel has a ball.");
  // Existing packs survive starter installation.
  recovery.initialize();
  std::ifstream damaged(Storage.root / "stories/gabriel/03.json");
  std::string body;
  damaged >> body;
  assert(body == "bad");
}
