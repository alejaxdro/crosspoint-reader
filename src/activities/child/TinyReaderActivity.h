#pragma once

#include <I18n.h>

#include "TinyReaderControls.h"
#include "TinyReaderShelf.h"
#include "TinyStoryStore.h"
#include "activities/Activity.h"

// Story packs and parser storage share the checked activity allocation.
class TinyReaderActivity final : public Activity {
 public:
  TinyReaderActivity(GfxRenderer& renderer, MappedInputManager& input) : Activity("TinyReader", renderer, input) {}
  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&& lock) override;
  bool handleHomeGesture() override;
  bool prepareForSleep() override;
  bool isHomeActivity() const override { return screen == Screen::Home; }

 private:
  enum class Screen { Home, Reading, Parent };
  TinyReaderControls controls;
  TinyReaderShelf shelf;
  TinyStoryStore stories;
  bool realStory = false;
  bool flushProgress();
  void renderStory() const;
  Screen screen = Screen::Home;
  bool previewBody = false;
  uint8_t refreshCount = 0;
  bool regularSelected = false;
  StrId status = StrId::STR_TINY_READY;
  static const char* bookTitle(uint16_t index);
  void renderShelf() const;
  void renderPreview() const;
  void renderParent() const;
};
