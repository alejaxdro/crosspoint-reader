#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>

#include "src/activities/child/TinyStoryFormat.h"
int main() {
  using namespace TinyStory;
  assert(validId("gabriel-2") && !validId("../bad") && !validId(""));
  assert(validImage("cover.bmp") && !validImage("../cover.bmp") && !validImage("cover.png"));
  assert(validText("Pip can sit.", TEXT_SIZE) && !validText("Pip\n", TEXT_SIZE));
  Progress original{42, 7, 3, false}, decoded;
  uint8_t bytes[PROGRESS_BYTES];
  encodeProgress(bytes, original);
  assert(decodeProgress(bytes, 7, 6, decoded) && decoded.page == 3 && decoded.sequence == 42);
  assert(!decodeProgress(bytes, 8, 6, decoded));
  assert(!decodeProgress(bytes, 7, 1, decoded));
  for (size_t i = 0; i < PROGRESS_BYTES; ++i) {
    bytes[i] ^= 1;
    assert(!decodeProgress(bytes, 7, 6, decoded));
    bytes[i] ^= 1;
  }
  original.completed = true;
  encodeProgress(bytes, original);
  assert(!decodeProgress(bytes, 7, 6, decoded));
  original.page = 7;
  encodeProgress(bytes, original);
  assert(decodeProgress(bytes, 7, 6, decoded) && decoded.completed);
  assert(newer(0, 0xffffffffu) && !newer(0xffffffffu, 0) && !newer(42, 42));
}
