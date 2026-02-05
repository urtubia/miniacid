#pragma once

#include <cstdint>
#include <vector>

#include <juce_graphics/juce_graphics.h>

#include "../display.h"
#include "../gfx_font.h"

class JuceDisplay : public IGfx {
public:
  JuceDisplay(int width = 240, int height = 135);

  void begin() override;
  void clear(IGfxColor color) override;
  void drawPixel(int x, int y, IGfxColor color) override;
  void drawText(int x, int y, const char* text) override;
  void drawImage(int x, int y, const uint16_t* pixels, int w, int h) override;
  void drawRect(int x, int y, int w, int h, IGfxColor color) override;
  void drawCircle(int x, int y, int r, IGfxColor color) override;
  void drawKnobFace(int cx, int cy, int radius, IGfxColor ringColor, IGfxColor bgColor) override;
  void fillRect(int x, int y, int w, int h, IGfxColor color) override;
  void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1) override;
  void setRotation(int rot) override;
  void setTextColor(IGfxColor color) override;
  void setFont(GfxFont font) override;
  void startWrite() override;
  void endWrite() override;
  void flush() override;
  int textWidth(const char* text) const override;
  int fontHeight() const override;
  int width() const override { return width_; }
  int height() const override { return height_; }

  void paintTo(juce::Graphics& g, juce::Rectangle<int> bounds) const;

private:
  struct FontMetrics {
    int lineHeight = 0;
    int ascent = 0;
    int descent = 0;
  };

  struct KnobFaceCache {
    int radius = 0;
    uint16_t ringColor = 0;
    uint16_t bgColor = 0;
    std::vector<uint16_t> pixels;

    bool matches(int r, uint16_t ring, uint16_t bg) const {
      return radius == r && ringColor == ring && bgColor == bg && !pixels.empty();
    }
  };

  static juce::Colour toJuceColor(IGfxColor color);
  static juce::Colour colorFrom565(uint16_t rgb565);
  void drawGlyph5x7(int x, int y, unsigned char glyphIndex);
  void drawGfxGlyph(int x, int y, unsigned char glyphIndex);
  FontMetrics computeMetrics(const GFXfont& font) const;

  int width_ = 0;
  int height_ = 0;
  juce::Image backBuffer_;
  IGfxColor textColor_ = IGfxColor::White();
  GfxFont font_ = GfxFont::kFont5x7;
  const GFXfont* gfxFont_ = nullptr;
  FontMetrics gfxMetrics_;
  std::vector<KnobFaceCache> knobFaces_;
};
