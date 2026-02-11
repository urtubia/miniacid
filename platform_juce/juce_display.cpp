#include "juce_display.h"

#include <algorithm>
#include <cstdlib>

#include "../fonts/Adafruit5x7.h"
#include "../fonts/FreeMono24pt7b.h"
#include "../fonts/FreeSerif18pt7b.h"

JuceDisplay::JuceDisplay(int width, int height)
    : width_(width), height_(height), backBuffer_(juce::Image::PixelFormat::ARGB, width, height, true) {}

void JuceDisplay::begin() {
  clear(IGfxColor::Black());
}

void JuceDisplay::clear(IGfxColor color) {
  juce::Graphics g(backBuffer_);
  g.fillAll(toJuceColor(color));
}

void JuceDisplay::drawPixel(int x, int y, IGfxColor color) {
  if (x < 0 || x >= width_ || y < 0 || y >= height_) return;
  backBuffer_.setPixelAt(x, y, toJuceColor(color));
}

void JuceDisplay::drawText(int x, int y, const char* text) {
  if (!text) return;

  if (!gfxFont_) {
    int cursorX = x;
    int cursorY = y;
    while (*text) {
      char c = *text++;
      if (c == '\n') {
        cursorX = x;
        cursorY += adafruit_5x7::kFont5x7GlyphHeight;
        continue;
      }
      unsigned char glyph = (c < 0x20 || c > 0x7F) ? ('?' - 0x20) : static_cast<unsigned char>(c - 0x20);
      drawGlyph5x7(cursorX, cursorY, glyph);
      cursorX += adafruit_5x7::kFont5x7GlyphWidth;
    }
    return;
  }

  int cursorX = x;
  int cursorY = y + gfxMetrics_.ascent;
  while (*text) {
    char c = *text++;
    if (c == '\n') {
      cursorX = x;
      cursorY += gfxMetrics_.lineHeight;
      continue;
    }
    if (c < gfxFont_->first || c > gfxFont_->last) c = '?';
    unsigned char glyph = static_cast<unsigned char>(c - gfxFont_->first);
    drawGfxGlyph(cursorX, cursorY, glyph);
    const GFXglyph& g = gfxFont_->glyph[glyph];
    cursorX += g.xAdvance;
  }
}

void JuceDisplay::drawImage(int x, int y, const uint16_t* pixels, int w, int h) {
  if (!pixels) return;

  for (int row = 0; row < h; ++row) {
    int dstY = y + row;
    if (dstY < 0 || dstY >= height_) continue;

    for (int col = 0; col < w; ++col) {
      int dstX = x + col;
      if (dstX < 0 || dstX >= width_) continue;

      uint16_t src = pixels[row * w + col];
      backBuffer_.setPixelAt(dstX, dstY, colorFrom565(src));
    }
  }
}

void JuceDisplay::drawRect(int x, int y, int w, int h, IGfxColor color) {
  if (w <= 0 || h <= 0) return;
  juce::Graphics g(backBuffer_);
  g.setColour(toJuceColor(color));
  g.drawRect(x, y, w, h, 1);
}

void JuceDisplay::drawCircle(int x, int y, int r, IGfxColor color) {
  if (r <= 0) return;

  int f = 1 - r;
  int ddFx = 1;
  int ddFy = -2 * r;
  int xx = 0;
  int yy = r;

  drawPixel(x, y + r, color);
  drawPixel(x, y - r, color);
  drawPixel(x + r, y, color);
  drawPixel(x - r, y, color);

  while (xx < yy) {
    if (f >= 0) {
      yy--;
      ddFy += 2;
      f += ddFy;
    }
    xx++;
    ddFx += 2;
    f += ddFx;

    drawPixel(x + xx, y + yy, color);
    drawPixel(x - xx, y + yy, color);
    drawPixel(x + xx, y - yy, color);
    drawPixel(x - xx, y - yy, color);
    drawPixel(x + yy, y + xx, color);
    drawPixel(x - yy, y + xx, color);
    drawPixel(x + yy, y - xx, color);
    drawPixel(x - yy, y - xx, color);
  }
}

void JuceDisplay::drawKnobFace(int cx, int cy, int radius, IGfxColor ringColor, IGfxColor bgColor) {
  if (radius <= 0) return;

  uint16_t ring565 = ringColor.color16();
  uint16_t bg565 = bgColor.color16();

  auto it = std::find_if(knobFaces_.begin(), knobFaces_.end(), [&](const KnobFaceCache& cache) {
    return cache.matches(radius, ring565, bg565);
  });

  if (it == knobFaces_.end()) {
    knobFaces_.push_back({});
    KnobFaceCache& cache = knobFaces_.back();
    cache.radius = radius;
    cache.ringColor = ring565;
    cache.bgColor = bg565;

    int size = radius * 2 + 1;
    cache.pixels.assign(size * size, bg565);

    auto plot = [&](int px, int py) {
      if (px >= 0 && px < size && py >= 0 && py < size) {
        cache.pixels[py * size + px] = ring565;
      }
    };

    int cx0 = radius;
    int cy0 = radius;
    int f = 1 - radius;
    int ddFx = 1;
    int ddFy = -2 * radius;
    int xx = 0;
    int yy = radius;

    plot(cx0, cy0 + radius);
    plot(cx0, cy0 - radius);
    plot(cx0 + radius, cy0);
    plot(cx0 - radius, cy0);

    while (xx < yy) {
      if (f >= 0) {
        yy--;
        ddFy += 2;
        f += ddFy;
      }
      xx++;
      ddFx += 2;
      f += ddFx;

      plot(cx0 + xx, cy0 + yy);
      plot(cx0 - xx, cy0 + yy);
      plot(cx0 + xx, cy0 - yy);
      plot(cx0 - xx, cy0 - yy);
      plot(cx0 + yy, cy0 + xx);
      plot(cx0 - yy, cy0 + xx);
      plot(cx0 + yy, cy0 - xx);
      plot(cx0 - yy, cy0 - xx);
    }

    it = std::prev(knobFaces_.end());
  }

  const KnobFaceCache& cache = *it;
  int size = cache.radius * 2 + 1;
  drawImage(cx - cache.radius, cy - cache.radius, cache.pixels.data(), size, size);
}

void JuceDisplay::fillRect(int x, int y, int w, int h, IGfxColor color) {
  if (w <= 0 || h <= 0) return;
  juce::Graphics g(backBuffer_);
  g.setColour(toJuceColor(color));
  g.fillRect(x, y, w, h);
}

void JuceDisplay::drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
  // Match Cardputer/SDL behavior: integer Bresenham line without anti-aliasing.
  int dx = std::abs(static_cast<int>(x1 - x0));
  int sx = x0 < x1 ? 1 : -1;
  int dy = -std::abs(static_cast<int>(y1 - y0));
  int sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;

  while (true) {
    drawPixel(x0, y0, textColor_);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void JuceDisplay::setRotation(int rot) {
  (void)rot;
}

void JuceDisplay::setTextColor(IGfxColor color) {
  textColor_ = color;
}

void JuceDisplay::setFont(GfxFont font) {
  font_ = font;
  gfxFont_ = nullptr;

  switch (font_) {
    case GfxFont::kFont5x7:
      break;
    case GfxFont::kFreeSerif18pt:
      gfxFont_ = &FreeSerif18pt7b;
      break;
    case GfxFont::kFreeMono24pt:
      gfxFont_ = &FreeMono24pt7b;
      break;
  }

  if (gfxFont_) {
    gfxMetrics_ = computeMetrics(*gfxFont_);
  }
}

void JuceDisplay::startWrite() {}

void JuceDisplay::endWrite() {}

void JuceDisplay::flush() {}

int JuceDisplay::textWidth(const char* text) const {
  if (!text) return 0;

  int maxW = 0;
  int lineW = 0;

  if (!gfxFont_) {
    while (*text) {
      char c = *text++;
      if (c == '\n') {
        if (lineW > maxW) maxW = lineW;
        lineW = 0;
        continue;
      }
      (void)c;
      lineW += adafruit_5x7::kFont5x7GlyphWidth;
    }
  } else {
    while (*text) {
      char c = *text++;
      if (c == '\n') {
        if (lineW > maxW) maxW = lineW;
        lineW = 0;
        continue;
      }
      if (c < gfxFont_->first || c > gfxFont_->last) c = '?';
      const GFXglyph& g = gfxFont_->glyph[c - gfxFont_->first];
      lineW += g.xAdvance;
    }
  }

  if (lineW > maxW) maxW = lineW;
  return maxW;
}

int JuceDisplay::fontHeight() const {
  if (!gfxFont_) return adafruit_5x7::kFont5x7GlyphHeight;
  return gfxMetrics_.lineHeight;
}

void JuceDisplay::paintTo(juce::Graphics& g, juce::Rectangle<int> bounds) const {
  g.fillAll(juce::Colours::black);
  g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);

  // Keep integer scaling for a crisp pixel-art look.
  const int scaleX = bounds.getWidth() / width_;
  const int scaleY = bounds.getHeight() / height_;
  const int scale = std::max(1, std::min(scaleX, scaleY));

  const int drawW = width_ * scale;
  const int drawH = height_ * scale;
  const int drawX = bounds.getX() + (bounds.getWidth() - drawW) / 2;
  const int drawY = bounds.getY() + (bounds.getHeight() - drawH) / 2;

  g.drawImage(backBuffer_,
              drawX, drawY, drawW, drawH,
              0, 0, width_, height_);
}

juce::Colour JuceDisplay::toJuceColor(IGfxColor color) {
  uint32_t rgb = color.color24();
  return juce::Colour::fromRGB(static_cast<uint8_t>((rgb >> 16) & 0xFF),
                               static_cast<uint8_t>((rgb >> 8) & 0xFF),
                               static_cast<uint8_t>(rgb & 0xFF));
}

juce::Colour JuceDisplay::colorFrom565(uint16_t rgb565) {
  uint8_t r = static_cast<uint8_t>(((rgb565 >> 11) & 0x1F) * 255 / 31);
  uint8_t g = static_cast<uint8_t>(((rgb565 >> 5) & 0x3F) * 255 / 63);
  uint8_t b = static_cast<uint8_t>((rgb565 & 0x1F) * 255 / 31);
  return juce::Colour::fromRGB(r, g, b);
}

void JuceDisplay::drawGlyph5x7(int x, int y, unsigned char glyphIndex) {
  const uint8_t* bitmap = adafruit_5x7::kFont5x7[glyphIndex];
  for (int col = 0; col < 5; ++col) {
    uint8_t bits = bitmap[col];
    for (int row = 0; row < 7; ++row) {
      if (bits & (1 << row)) {
        drawPixel(x + col, y + row, textColor_);
      }
    }
  }
}

void JuceDisplay::drawGfxGlyph(int x, int y, unsigned char glyphIndex) {
  if (!gfxFont_) return;

  const uint16_t glyphCount = static_cast<uint16_t>(gfxFont_->last - gfxFont_->first + 1);
  if (glyphIndex >= glyphCount) return;

  const GFXglyph& glyph = gfxFont_->glyph[glyphIndex];
  uint16_t bo = glyph.bitmapOffset;
  const uint8_t* bitmap = gfxFont_->bitmap;

  int w = glyph.width;
  int h = glyph.height;
  int xo = glyph.xOffset;
  int yo = glyph.yOffset;

  uint8_t bits = 0;
  int bitCount = 0;

  for (int yy = 0; yy < h; ++yy) {
    for (int xx = 0; xx < w; ++xx) {
      if (bitCount == 0) {
        bits = pgm_read_byte(bitmap + bo++);
        bitCount = 8;
      }

      if (bits & 0x80) {
        drawPixel(x + xo + xx, y + yo + yy, textColor_);
      }

      bits <<= 1;
      --bitCount;
    }
  }
}

JuceDisplay::FontMetrics JuceDisplay::computeMetrics(const GFXfont& font) const {
  FontMetrics m;
  m.lineHeight = font.yAdvance;

  int ascent = 0;
  int descent = 0;
  uint16_t count = static_cast<uint16_t>(font.last - font.first + 1);

  for (uint16_t i = 0; i < count; ++i) {
    const GFXglyph& g = font.glyph[i];
    ascent = std::max(ascent, -static_cast<int>(g.yOffset));
    descent = std::max(descent, static_cast<int>(g.height) + static_cast<int>(g.yOffset));
  }

  m.ascent = ascent;
  m.descent = descent;
  if (m.lineHeight == 0) m.lineHeight = ascent + descent;
  return m;
}
