#pragma once

#include <cstdint>

// X3's ADC ladder reports only one front button at a time.
class TinyReaderControls {
 public:
  static constexpr uint32_t PARENT_HOLD_MS = 10000;
  enum class Action { None, One, Two, Three, Four, Parent };

  Action update(uint8_t held, uint32_t now, bool allowParent) {
    if (!armed) {
      previous = held;
      if (held == 0) armed = true;
      return Action::None;
    }
    const uint8_t released = previous & ~held;
    if (held == 0x02 && previous != 0x02) {
      started = now;
      trackingParent = allowParent;
    }
    previous = held;
    if (trackingParent && held == 0x02 && allowParent && now - started >= PARENT_HOLD_MS) {
      trackingParent = false;
      consumeRelease = true;
      return Action::Parent;
    }
    if (consumeRelease) {
      if (held == 0) consumeRelease = false;
      return Action::None;
    }
    if (held != 0x02) trackingParent = false;
    // Invalid/multiple front-key states are never interpreted as selections.
    if (held != 0 || released == 0 || (released & (released - 1)) != 0) return Action::None;
    if (released & 0x01) return Action::One;
    if (released & 0x02) return Action::Two;
    if (released & 0x04) return Action::Three;
    if (released & 0x08) return Action::Four;
    return Action::None;
  }

 private:
  uint32_t started = 0;
  uint8_t previous = 0;
  bool armed = false;
  bool trackingParent = false;
  bool consumeRelease = false;
};
