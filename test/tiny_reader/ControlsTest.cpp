#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <cstdint>

#include "src/activities/child/TinyReaderControls.h"

using Action = TinyReaderControls::Action;
int main() {
  TinyReaderControls input;
  // A held button from the preceding screen must be released before arming.
  assert(input.update(2, 0, true) == Action::None);
  assert(input.update(0, 1, true) == Action::None);
  for (uint8_t i = 0; i < 4; ++i) {
    assert(input.update(1 << i, 10, true) == Action::None);
    assert(input.update(0, 20, true) == static_cast<Action>(i + 1));
    assert(input.update(0, 21, true) == Action::None);
  }
  assert(input.update(2, 200, true) == Action::None);
  assert(input.update(2, 3200, true) == Action::None);
  assert(input.update(2, 10199, true) == Action::None);
  assert(input.update(2, 10200, true) == Action::Parent);
  assert(input.update(2, 10300, false) == Action::None);
  assert(input.update(0, 10500, false) == Action::None);
  // An early release is still a normal select, without a delayed parent event.
  assert(input.update(2, 11000, true) == Action::None);
  assert(input.update(0, 14000, true) == Action::Two);
  assert(input.update(0, 22000, true) == Action::None);
  // A reader hold must not enter the parent menu; it advances on release once.
  assert(input.update(2, 23000, false) == Action::None);
  assert(input.update(2, 34000, false) == Action::None);
  assert(input.update(0, 34100, false) == Action::Two);
  // Never dispatch a select while another front key is reported held.
  assert(input.update(2, 35000, true) == Action::None);
  assert(input.update(4, 35100, true) == Action::None);
  assert(input.update(0, 35200, true) == Action::Three);
  assert(input.update(6, 36000, true) == Action::None);
  assert(input.update(0, 47000, true) == Action::None);
  // Unsigned elapsed time supports millis() rollover.
  constexpr uint32_t start = UINT32_MAX - 1000;
  assert(input.update(2, start, true) == Action::None);
  assert(input.update(2, start + uint32_t{10000}, true) == Action::Parent);
  assert(input.update(0, 9100, false) == Action::None);
}
