#include <GfxRenderer.h>
#include <HalStorage.h>
#include <Logging.h>

#include <algorithm>
#include <cstring>

#include "BaseTheme.h"
#include "components/UIScale.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
// Coordinates describe a 100-unit square, scaled into the cover's art area.
class Cartoon {
 public:
  Cartoon(const GfxRenderer& renderer, Rect bounds) : renderer(renderer), bounds(bounds) {}
  void line(int x1, int y1, int x2, int y2) const { renderer.drawLine(x(x1), y(y1), x(x2), y(y2), stroke(), true); }
  void oval(int left, int top, int width, int height) const {
    renderer.drawRoundedRect(x(left), y(top), scale(width), scale(height), stroke(), scale(std::min(width, height) / 2),
                             true);
  }
  void dot(int left, int top, int size = 4) const {
    renderer.fillRoundedRect(x(left), y(top), scale(size), scale(size), scale(size / 2), Color::Black);
  }
  void smile() const {
    line(43, 66, 49, 70);
    line(49, 70, 56, 65);
  }
  void eyes() const {
    dot(37, 49);
    dot(59, 49);
  }
  void star(int left, int top) const {
    line(left, top - 5, left, top + 5);
    line(left - 5, top, left + 5, top);
  }

 private:
  const GfxRenderer& renderer;
  Rect bounds;
  int scale(int value) const { return std::max(1, value * bounds.width / 100); }
  int x(int value) const { return bounds.x + value * bounds.width / 100; }
  int y(int value) const { return bounds.y + value * bounds.height / 100; }
  int stroke() const { return std::max(2, bounds.width / 50); }
};
}  // namespace

void BaseTheme::drawTinyReaderArt(const GfxRenderer& renderer, Rect bounds, TinyReaderArt art) const {
  const int size = std::min(bounds.width, bounds.height);
  Cartoon p(renderer, Rect(bounds.x + (bounds.width - size) / 2, bounds.y + (bounds.height - size) / 2, size, size));
  switch (art) {
    case TinyReaderArt::Girl:
      p.oval(23, 23, 54, 56);
      p.oval(9, 38, 16, 38);
      p.oval(75, 38, 16, 38);
      p.line(28, 38, 42, 26);
      p.line(42, 26, 54, 38);
      p.line(54, 38, 68, 28);
      p.eyes();
      p.smile();
      p.line(35, 79, 23, 97);
      p.line(23, 97, 77, 97);
      p.line(77, 97, 65, 79);
      p.line(35, 79, 50, 88);
      p.line(50, 88, 65, 79);
      break;
    case TinyReaderArt::Gabriel:
    case TinyReaderArt::Prince:
      p.oval(23, 25, 54, 51);
      p.oval(16, 44, 8, 15);
      p.oval(76, 44, 8, 15);
      p.eyes();
      p.smile();
      p.line(34, 77, 22, 89);
      p.line(22, 89, 22, 97);
      p.line(66, 77, 78, 89);
      p.line(78, 89, 78, 97);
      p.line(34, 77, 50, 89);
      p.line(50, 89, 66, 77);
      if (art == TinyReaderArt::Prince) {
        p.line(28, 31, 23, 9);
        p.line(23, 9, 40, 20);
        p.line(40, 20, 50, 3);
        p.line(50, 3, 60, 20);
        p.line(60, 20, 77, 9);
        p.line(77, 9, 72, 31);
        p.line(28, 31, 72, 31);
        p.dot(47, 22, 6);
      } else {
        p.line(28, 35, 38, 23);
        p.line(38, 23, 47, 33);
        p.line(47, 33, 54, 23);
        p.line(54, 23, 68, 35);
        p.oval(40, 90, 20, 8);
      }
      break;
    case TinyReaderArt::Unicorn:
      p.line(43, 28, 54, 3);
      p.line(54, 3, 56, 28);
      p.line(47, 19, 55, 20);
      p.line(30, 34, 20, 17);
      p.line(20, 17, 40, 25);
      p.oval(27, 28, 49, 60);
      p.oval(24, 61, 52, 27);
      p.dot(40, 45);
      p.dot(61, 45);
      p.dot(36, 69, 3);
      p.dot(59, 69, 3);
      p.line(43, 79, 54, 79);
      p.line(73, 31, 86, 44);
      p.line(86, 44, 77, 48);
      p.line(77, 48, 90, 65);
      p.line(90, 65, 79, 72);
      p.star(12, 49);
      p.star(85, 17);
      break;
    case TinyReaderArt::Puppy:
      p.oval(24, 29, 52, 54);
      p.oval(10, 24, 19, 49);
      p.oval(71, 24, 19, 49);
      p.oval(31, 43, 14, 19);
      p.eyes();
      p.oval(35, 59, 30, 22);
      p.dot(46, 60, 7);
      p.line(49, 67, 49, 72);
      p.line(42, 72, 56, 72);
      p.oval(45, 72, 10, 15);
      p.line(30, 85, 70, 85);
      p.oval(45, 86, 10, 9);
      break;
    case TinyReaderArt::Dragon:
      p.line(27, 50, 8, 32);
      p.line(8, 32, 5, 68);
      p.line(5, 68, 28, 58);
      p.line(73, 50, 92, 32);
      p.line(92, 32, 95, 68);
      p.line(95, 68, 72, 58);
      p.line(31, 33, 25, 13);
      p.line(25, 13, 44, 29);
      p.line(57, 29, 75, 13);
      p.line(75, 13, 69, 33);
      p.oval(25, 30, 50, 56);
      p.eyes();
      p.oval(27, 61, 46, 27);
      p.dot(37, 67, 3);
      p.dot(61, 67, 3);
      p.line(40, 79, 60, 79);
      p.line(48, 32, 50, 20);
      p.line(50, 20, 56, 33);
      break;
    case TinyReaderArt::Kitten:
    case TinyReaderArt::Wolf:
      p.line(24, 42, 21, 15);
      p.line(21, 15, 41, 31);
      p.line(59, 31, 79, 15);
      p.line(79, 15, 76, 42);
      p.oval(22, 32, 56, 51);
      p.eyes();
      if (art == TinyReaderArt::Wolf) {
        p.line(22, 53, 10, 67);
        p.line(10, 67, 25, 64);
        p.line(78, 53, 90, 67);
        p.line(90, 67, 75, 64);
        p.oval(35, 59, 30, 23);
        p.dot(46, 59, 7);
        p.smile();
      } else {
        p.dot(47, 60, 5);
        p.smile();
        p.line(9, 57, 32, 62);
        p.line(8, 69, 31, 67);
        p.line(68, 62, 91, 57);
        p.line(69, 67, 92, 69);
        p.line(45, 33, 47, 41);
        p.line(54, 33, 52, 41);
      }
      break;
    case TinyReaderArt::Witch:
      p.line(25, 47, 13, 80);
      p.line(13, 80, 31, 74);
      p.line(75, 47, 87, 80);
      p.line(87, 80, 69, 74);
      p.oval(26, 35, 48, 48);
      p.eyes();
      p.smile();
      p.line(17, 38, 84, 38);
      p.line(27, 37, 48, 3);
      p.line(48, 3, 63, 9);
      p.line(63, 9, 56, 12);
      p.line(56, 12, 74, 37);
      p.line(35, 25, 64, 25);
      p.star(87, 13);
      p.star(12, 26);
      break;
  }
}

void BaseTheme::drawTinyReaderLabel(const GfxRenderer& renderer, Rect bounds, const char* text, bool title) const {
  const auto fonts = uiScaleSpec();
  const int font = title ? fonts.titleFontId : fonts.bodyFontId;
  UITheme::drawCenteredText(renderer, bounds, font, bounds.y + (bounds.height - renderer.getLineHeight(font)) / 2, text,
                            true, title ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
}

void BaseTheme::drawTinyReaderShelf(const GfxRenderer& renderer, Rect bounds) const {
  const int thickness = std::max(3, bounds.height / 45);
  const int bottom = bounds.y + bounds.height - thickness * 2;
  renderer.fillRect(bounds.x, bottom, bounds.width, thickness);
  renderer.drawLine(bounds.x + thickness, bottom + thickness * 2, bounds.x + bounds.width - thickness,
                    bottom + thickness * 2, 2, true);
}

void BaseTheme::drawTinyReaderBook(const GfxRenderer& renderer, Rect bounds, const char* title, TinyReaderArt art,
                                   bool selected, const char* imagePath) const {
  const int margin = std::max(6, bounds.width / 18);
  const int width = bounds.width - margin * 2;
  const int height = bounds.height - margin;
  const int left = bounds.x + margin;
  const int top = bounds.y + margin / 2;
  const int titleHeight = renderer.getLineHeight(uiScaleSpec().bodyFontId) + margin;
  if (selected) renderer.drawRoundedRect(left - 5, top - 5, width + 10, height + 10, 4, 7, true);
  renderer.drawRoundedRect(left, top, width, height, 2, 4, true);
  renderer.drawLine(left + 8, top + 4, left + 8, top + height - 4, 2, true);
  renderer.drawLine(left + 8, top + height - 5, left + width - 4, top + height - 5);
  const Rect picture(left + 12, top + 7, width - 20, height - titleHeight - 12);
  if (!imagePath || !*imagePath || !drawTinyStoryImage(renderer, picture, imagePath))
    drawTinyReaderArt(renderer, picture, art);
  drawTinyReaderLabel(renderer, Rect(left + 10, top + height - titleHeight - 4, width - 14, titleHeight), title);
}

void BaseTheme::drawTinyStoryScene(const GfxRenderer& renderer, Rect bounds, TinyReaderArt art, uint8_t scene) const {
  if (scene == 0) {
    drawTinyReaderArt(renderer, bounds, art);
    return;
  }
  const int size = std::min(bounds.width / 2, bounds.height);
  const Rect character(bounds.x + bounds.width / 2 - size, bounds.y, size, size);
  const Rect prop(bounds.x + bounds.width / 2, bounds.y, size, size);
  Cartoon p(renderer, scene == 10 ? Rect(bounds.x + (bounds.width - size) / 2, bounds.y, size, size) : prop);
  if (scene == 10) {
    // A curled-up puppy with closed eyes on its mat.
    p.oval(4, 70, 92, 20);
    p.oval(16, 42, 65, 37);
    p.oval(17, 37, 35, 32);
    p.oval(10, 33, 12, 32);
    p.line(25, 51, 31, 53);
    p.line(31, 53, 36, 51);
    p.dot(42, 56);
    p.line(60, 20, 72, 20);
    p.line(72, 20, 60, 31);
    p.line(60, 31, 72, 31);
    return;
  }
  drawTinyReaderArt(renderer, character, art);
  switch (scene) {
    case 1:
    case 2:
    case 5:
      p.oval(28, 52, 35, 35);
      p.line(32, 59, 58, 78);
      p.line(33, 78, 57, 58);
      if (scene != 1) {
        p.line(4, 62, 21, 62);
        p.line(7, 72, 20, 72);
      }
      if (scene == 5) drawTinyReaderArt(renderer, Rect(prop.x, prop.y, size / 2, size / 2), TinyReaderArt::Girl);
      break;
    case 3:
      p.line(17, 49, 79, 49);
      p.line(17, 49, 17, 87);
      p.line(17, 87, 79, 87);
      p.line(79, 87, 79, 49);
      p.line(17, 49, 8, 32);
      p.line(8, 32, 70, 32);
      p.line(70, 32, 79, 49);
      p.oval(34, 40, 23, 23);
      break;
    case 4:
      drawTinyReaderArt(renderer, prop, TinyReaderArt::Girl);
      break;
    case 6:
    case 7:
    case 8:
      p.oval(12, scene == 8 ? 78 : 52, 76, 10);
      p.line(27, scene == 8 ? 78 : 52, 32, scene == 8 ? 52 : 26);
      p.line(32, scene == 8 ? 52 : 26, 66, scene == 8 ? 52 : 26);
      p.line(66, scene == 8 ? 52 : 26, 74, scene == 8 ? 78 : 52);
      if (scene == 7) {
        p.line(2, 12, 56, 12);
        p.line(9, 19, 43, 19);
        p.line(2, 26, 24, 26);
      }
      break;
    case 9:
      p.oval(7, 65, 86, 25);
      p.line(17, 73, 80, 73);
      p.line(17, 82, 80, 82);
      break;
    default:
      break;
  }
}

bool BaseTheme::drawTinyStoryText(const GfxRenderer& renderer, Rect bounds, const char* text) const {
  constexpr int font = NOTOSANS_18_FONT_ID;
  char line[65];
  if (strlen(text) >= sizeof(line)) return false;
  strcpy(line, text);
  const int height = renderer.getLineHeight(font);
  if (renderer.getTextWidth(font, line) <= bounds.width) {
    UITheme::drawCenteredText(renderer, bounds, font, bounds.y + (bounds.height - height) / 2, line);
    return true;
  }
  size_t split = strlen(line);
  while (split > 0) {
    --split;
    if (line[split] != ' ') continue;
    line[split] = '\0';
    if (renderer.getTextWidth(font, line) <= bounds.width &&
        renderer.getTextWidth(font, text + split + 1) <= bounds.width && height * 2 <= bounds.height) {
      UITheme::drawCenteredText(renderer, bounds, font, bounds.y, line);
      UITheme::drawCenteredText(renderer, bounds, font, bounds.y + height, text + split + 1);
      return true;
    }
    line[split] = ' ';
  }
  return false;
}

bool BaseTheme::drawTinyStoryImage(const GfxRenderer& renderer, Rect bounds, const char* path) const {
  HalFile file;
  uint8_t header[62];
  uint8_t row[100];
  if (!Storage.openFileForRead("STORY", path, file) || file.read(header, sizeof(header)) != sizeof(header)) {
    LOG_ERR("STORY", "Missing illustration: %s", path);
    return false;
  }
  const auto u32 = [](const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
  };
  const uint32_t offset = u32(header + 10);
  const uint32_t width = u32(header + 18);
  const int32_t signedHeight = static_cast<int32_t>(u32(header + 22));
  if (header[0] != 'B' || header[1] != 'M' || u32(header + 14) != 40 || !width || width > 792 || !signedHeight ||
      signedHeight < -528 || signedHeight > 528 || header[26] != 1 || header[27] || header[28] != 1 || header[29] ||
      u32(header + 30) || offset < sizeof(header) ||
      !((u32(header + 54) == 0 && u32(header + 58) == 0xffffff) ||
        (u32(header + 58) == 0 && u32(header + 54) == 0xffffff))) {
    LOG_ERR("STORY", "Unsupported illustration: %s", path);
    return false;
  }
  const int height = signedHeight < 0 ? -signedHeight : signedHeight;
  const unsigned stride = (width + 31) / 32 * 4;
  if (offset > file.size() || stride * height > file.size() - offset) return false;
  int w = bounds.width, h = height * w / width;
  if (h > bounds.height) {
    h = bounds.height;
    w = width * h / height;
  }
  if (w <= 0 || h <= 0) return false;
  const int x = bounds.x + (bounds.width - w) / 2, y = bounds.y + (bounds.height - h) / 2;
  const bool blackIndex = u32(header + 58) == 0;
  for (int dy = 0; dy < h; ++dy) {
    const int sy = dy * height / h;
    if (!file.seek(offset + (signedHeight > 0 ? height - 1 - sy : sy) * stride) ||
        file.read(row, stride) != static_cast<int>(stride)) {
      LOG_ERR("STORY", "Illustration read failed: %s", path);
      return false;
    }
    for (int dx = 0; dx < w; ++dx) {
      const unsigned sx = dx * width / w;
      if (bool(row[sx / 8] & (0x80 >> (sx % 8))) == blackIndex) renderer.drawPixel(x + dx, y + dy, true);
    }
  }
  return true;
}
