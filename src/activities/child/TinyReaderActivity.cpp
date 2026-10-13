#include "TinyReaderActivity.h"

#include <Arduino.h>
#include <HalDisplay.h>

#include <algorithm>

#include "CrossPointSettings.h"
#include "components/UITheme.h"

namespace {
Rect contentBounds(const GfxRenderer& renderer) {
  int top, right, bottom, left;
  renderer.getOrientedViewableTRBL(&top, &right, &bottom, &left);
  const int padding = UITheme::getInstance().getMetrics().contentSidePadding;
  return Rect(left + padding, top, renderer.getScreenWidth() - left - right - padding * 2,
              renderer.getScreenHeight() - top - bottom);
}
}  // namespace

const char* TinyReaderActivity::bookTitle(uint16_t index) {
  switch (static_cast<TinyReaderArt>(index)) {
    case TinyReaderArt::Gabriel:
      return tr(STR_TINY_GABRIEL);
    case TinyReaderArt::Unicorn:
      return tr(STR_TINY_UNICORN);
    case TinyReaderArt::Puppy:
      return tr(STR_TINY_PUPPY);
    case TinyReaderArt::Dragon:
      return tr(STR_TINY_DRAGON);
    case TinyReaderArt::Kitten:
      return tr(STR_TINY_KITTEN);
    case TinyReaderArt::Prince:
      return tr(STR_TINY_PRINCE);
    case TinyReaderArt::Witch:
      return tr(STR_TINY_WITCH);
    case TinyReaderArt::Wolf:
      return tr(STR_TINY_WOLF);
    case TinyReaderArt::Girl:
      break;
  }
  return tr(STR_TINY_NO_BOOKS);
}

void TinyReaderActivity::onEnter() {
  Activity::onEnter();
  renderer.setOrientation(GfxRenderer::LandscapeCounterClockwise);
  stories.initialize();
  shelf = TinyReaderShelf(stories.count());
  LOG_DBG("CHILD", "Enter shelf: free heap %u", ESP.getFreeHeap());
  requestUpdate();
}

void TinyReaderActivity::onExit() {
  if (!stories.save()) LOG_ERR("CHILD", "Progress remains unsaved on exit");
  renderer.setOrientation(GfxRenderer::Portrait);
  LOG_DBG("CHILD", "Exit: free heap %u", ESP.getFreeHeap());
  Activity::onExit();
}

bool TinyReaderActivity::handleHomeGesture() {
  RenderLock lock;
  if (screen == Screen::Home) return true;
  if (!flushProgress()) return true;
  screen = Screen::Home;
  previewBody = false;
  controls = TinyReaderControls{};
  requestUpdate();
  return true;
}

void TinyReaderActivity::loop() {
  using Button = MappedInputManager::Button;
  using Action = TinyReaderControls::Action;
  // A pending short-power home action must not process the old screen's buttons.
  if (mappedInput.wasReleased(Button::Power)) return;
  const uint8_t held =
      (mappedInput.isPressed(Button::ChildOne) ? 1 : 0) | (mappedInput.isPressed(Button::ChildTwo) ? 2 : 0) |
      (mappedInput.isPressed(Button::ChildThree) ? 4 : 0) | (mappedInput.isPressed(Button::ChildFour) ? 8 : 0);
  if (stories.due(millis())) {
    RenderLock lock;
    flushProgress();
  }
  const auto action = controls.update(held, millis(), screen == Screen::Home);
  if (action == Action::None) return;

  RenderLock lock;
  if (action == Action::Parent) {
    screen = Screen::Parent;
    regularSelected = false;
    status = StrId::STR_TINY_READY;
  } else if (screen == Screen::Parent) {
    if (action == Action::One || action == Action::Four) {
      regularSelected = !regularSelected;
    } else if (!regularSelected) {
      screen = Screen::Home;
      status = StrId::STR_TINY_READY;
    } else {
      SETTINGS.childMode = 0;
      if (!SETTINGS.saveToFile()) {
        SETTINGS.childMode = 1;
        LOG_ERR("CHILD", "Failed to leave child mode: settings write failed");
        status = StrId::STR_TINY_SAVE_FAILED;
      } else {
        lock.unlock();
        onGoHome();
        return;
      }
    }
  } else if (screen == Screen::Home) {
    const auto oldStart = shelf.pageStart();
    status = StrId::STR_TINY_READY;
    if (action == Action::One)
      shelf.next();
    else if (action == Action::Four)
      shelf.previous();
    else if (shelf.size()) {
      realStory = stories.cover(shelf.index() - shelf.pageStart()).pages != 0;
      if (realStory && !stories.open(shelf.index())) {
        status = StrId::STR_TINY_STORY_FAILED;
      } else if (realStory || stories.preview(shelf.index())) {
        screen = Screen::Reading;
        previewBody = false;
      } else {
        status = StrId::STR_TINY_STORY_FAILED;
      }
    }
    if (oldStart != shelf.pageStart()) stories.loadShelf(shelf.pageStart());
  } else {
    const bool next = action == Action::One || action == Action::Two;
    if (realStory) {
      const uint8_t page = stories.position();
      if ((next && page == stories.metadata().pages + 1) || (!next && page == 0)) {
        if (next) stories.complete(millis());
        if (flushProgress()) screen = Screen::Home;
      } else if (!stories.turnTo(next ? page + 1 : page - 1, millis())) {
        status = StrId::STR_TINY_STORY_FAILED;
      } else {
        status = StrId::STR_TINY_READY;
      }
    } else if (next && !previewBody)
      previewBody = true;
    else if (!next && previewBody)
      previewBody = false;
    else
      screen = Screen::Home;
  }
  LOG_DBG("CHILD", "Screen %u, book %u, free heap %u", static_cast<unsigned>(screen), shelf.index(), ESP.getFreeHeap());
  requestUpdate();
}

void TinyReaderActivity::renderShelf() const {
  const Rect safe = contentBounds(renderer);
  const int header = safe.height / 10;
  const int footer = safe.height / 12;
  const int rowHeight = (safe.height - header - footer) / TinyReaderShelf::ROWS;
  const int cellWidth = safe.width / TinyReaderShelf::COLUMNS;
  GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y, safe.width, header), tr(STR_TINY_READER_MODE), true);
  for (uint16_t row = 0; row < TinyReaderShelf::ROWS; ++row) {
    GUI.drawTinyReaderShelf(renderer, Rect(safe.x, safe.y + header + row * rowHeight, safe.width, rowHeight));
  }
  for (uint16_t slot = 0; slot < shelf.visibleCount(); ++slot) {
    const uint16_t index = shelf.pageStart() + slot;
    char path[96] = {};
    if (*stories.cover(slot).cover) stories.imagePath(path, sizeof(path), stories.cover(slot).cover, index);
    GUI.drawTinyReaderBook(
        renderer,
        Rect(safe.x + (slot % TinyReaderShelf::COLUMNS) * cellWidth,
             safe.y + header + (slot / TinyReaderShelf::COLUMNS) * rowHeight, cellWidth, rowHeight - 14),
        stories.cover(slot).pages ? stories.cover(slot).title : bookTitle(index),
        static_cast<TinyReaderArt>(stories.cover(slot).art), index == shelf.index(), path);
  }
  if (!shelf.size()) GUI.drawTinyReaderLabel(renderer, safe, tr(STR_TINY_NO_BOOKS));
  GUI.drawTinyReaderLabel(
      renderer, Rect(safe.x, safe.y + safe.height - footer, safe.width, footer),
      status == StrId::STR_TINY_READY
          ? tr(STR_TINY_SHELF_HINT)
          : (status == StrId::STR_TINY_SAVE_FAILED ? tr(STR_TINY_SAVE_FAILED) : tr(STR_TINY_STORY_FAILED)));
}

void TinyReaderActivity::renderPreview() const {
  const Rect safe = contentBounds(renderer);
  const int band = safe.height / 9;
  GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y, safe.width, band), bookTitle(shelf.index()), true);
  GUI.drawTinyReaderArt(renderer, Rect(safe.x, safe.y + band, safe.width, safe.height - band * 3),
                        static_cast<TinyReaderArt>(shelf.index()));
  GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y + safe.height - band * 2, safe.width, band),
                          previewBody ? tr(STR_TINY_COMING_SOON) : bookTitle(shelf.index()));
  GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y + safe.height - band, safe.width, band),
                          tr(STR_TINY_PREVIEW_HINT));
}

void TinyReaderActivity::renderParent() const {
  const Rect safe = contentBounds(renderer);
  const int row = safe.height / 6;
  GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y, safe.width, row), tr(STR_TINY_PARENT), true);
  GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y + row, safe.width, row),
                          regularSelected ? tr(STR_TINY_SELECTED_REGULAR) : tr(STR_TINY_REGULAR));
  GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y + row * 2, safe.width, row),
                          regularSelected ? tr(STR_TINY_RETURN) : tr(STR_TINY_SELECTED_RETURN));
  if (status == StrId::STR_TINY_SAVE_FAILED)
    GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y + row * 3, safe.width, row), tr(STR_TINY_SAVE_FAILED));
  GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y + row * 4, safe.width, row), tr(STR_TINY_POWER_HELP));
}

void TinyReaderActivity::render(RenderLock&&) {
  renderer.clearScreen();
  switch (screen) {
    case Screen::Home:
      renderShelf();
      break;
    case Screen::Reading:
      if (realStory)
        renderStory();
      else
        renderPreview();
      break;
    case Screen::Parent:
      renderParent();
      break;
  }
  // Periodically clear outlines left by repeated differential selection changes.
  renderer.displayBuffer(refreshCount == 0 ? HalDisplay::FULL_REFRESH : HalDisplay::FAST_REFRESH);
  refreshCount = (refreshCount + 1) % 8;
}

bool TinyReaderActivity::flushProgress() {
  stories.noteSaveAttempt(millis());
  if (stories.save()) {
    if (status == StrId::STR_TINY_SAVE_FAILED) {
      status = StrId::STR_TINY_READY;
      requestUpdate();
    }
    return true;
  }
  if (status != StrId::STR_TINY_SAVE_FAILED) {
    status = StrId::STR_TINY_SAVE_FAILED;
    requestUpdate(true);
  }
  return false;
}

bool TinyReaderActivity::prepareForSleep() {
  RenderLock lock;
  if (screen == Screen::Reading && status == StrId::STR_TINY_SAVE_FAILED && !stories.due(millis())) return false;
  return flushProgress();
}

void TinyReaderActivity::renderStory() const {
  const Rect safe = contentBounds(renderer);
  const int band = safe.height / 10;
  const auto& book = stories.metadata();
  const auto& page = stories.page();
  const bool boundary = stories.position() == 0 || stories.position() == book.pages + 1;
  GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y, safe.width, band), book.title, true);
  const Rect art(safe.x, safe.y + band, safe.width, safe.height - band * 4);
  char path[96];
  const char* asset = boundary ? book.cover : page.image;
  bool drawn = false;
  if (*asset) {
    stories.imagePath(path, sizeof(path), asset, shelf.index());
    drawn = GUI.drawTinyStoryImage(renderer, art, path);
  }
  if (!drawn) GUI.drawTinyStoryScene(renderer, art, static_cast<TinyReaderArt>(book.art), boundary ? 0 : page.scene);
  const char* text = boundary ? (stories.position() == 0 ? book.title : tr(STR_TINY_THE_END)) : page.text;
  if (!GUI.drawTinyStoryText(renderer, Rect(safe.x, safe.y + safe.height - band * 3, safe.width, band * 2), text))
    GUI.drawTinyReaderLabel(renderer, Rect(safe.x, safe.y + safe.height - band * 3, safe.width, band * 2),
                            tr(STR_TINY_TEXT_TOO_LONG));
  if (status != StrId::STR_TINY_READY)
    GUI.drawTinyReaderLabel(
        renderer, Rect(safe.x, safe.y + safe.height - band, safe.width, band),
        (status == StrId::STR_TINY_SAVE_FAILED ? tr(STR_TINY_SAVE_FAILED) : tr(STR_TINY_STORY_FAILED)));
}
