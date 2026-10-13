#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

#include "src/activities/child/TinyReaderShelf.h"

int main() {
  TinyReaderShelf shelf;
  assert(shelf.index() == 0 && shelf.visibleCount() == 8);
  for (unsigned i = 1; i < 8; ++i) {
    shelf.next();
    assert(shelf.index() == i && shelf.pageStart() == 0);
  }
  shelf.next();
  assert(shelf.index() == 0);
  shelf.previous();
  assert(shelf.index() == 7);
  for (unsigned i = 7; i > 0; --i) {
    shelf.previous();
    assert(shelf.index() == i - 1);
  }
  TinyReaderShelf empty(0);
  empty.next();
  empty.previous();
  assert(empty.index() == 0 && empty.visibleCount() == 0);
  TinyReaderShelf one(1);
  one.next();
  one.previous();
  assert(one.index() == 0 && one.visibleCount() == 1);
  TinyReaderShelf partial(5);
  partial.previous();
  assert(partial.index() == 4 && partial.visibleCount() == 5);
  partial.next();
  assert(partial.index() == 0);
  TinyReaderShelf multiple(10);
  for (unsigned i = 0; i < 8; ++i) multiple.next();
  assert(multiple.index() == 8 && multiple.pageStart() == 8 && multiple.visibleCount() == 2);
  multiple.previous();
  assert(multiple.index() == 7 && multiple.pageStart() == 0);
  multiple.next();
  multiple.next();
  multiple.next();
  assert(multiple.index() == 0 && multiple.pageStart() == 0);
  multiple.previous();
  assert(multiple.index() == 9 && multiple.visibleCount() == 2);
}
