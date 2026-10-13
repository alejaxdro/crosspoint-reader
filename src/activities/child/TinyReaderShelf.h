#pragma once

#include <cstdint>

class TinyReaderShelf {
 public:
  static constexpr uint16_t COLUMNS = 4;
  static constexpr uint16_t ROWS = 2;
  static constexpr uint16_t PAGE_SIZE = COLUMNS * ROWS;

  explicit TinyReaderShelf(uint16_t count = PAGE_SIZE) : count(count) {}
  void next() {
    if (count) selected = (selected + 1) % count;
  }
  void previous() {
    if (count) selected = selected == 0 ? count - 1 : selected - 1;
  }
  uint16_t index() const { return selected; }
  uint16_t pageStart() const { return selected / PAGE_SIZE * PAGE_SIZE; }
  uint16_t size() const { return count; }
  uint16_t visibleCount() const {
    const uint16_t remaining = count - pageStart();
    return remaining < PAGE_SIZE ? remaining : PAGE_SIZE;
  }

 private:
  uint16_t count;
  uint16_t selected = 0;
};
