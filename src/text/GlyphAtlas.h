#pragma once

#include "text/Font.h"

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace velo::text {

struct AtlasGlyph {
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 0.0f;
    float v1 = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float bearingX = 0.0f;
    float bearingY = 0.0f;
    float advanceX = 0.0f;
};

class GlyphAtlas {
public:
    GlyphAtlas(std::shared_ptr<Font> font, float pixelSize, int width = 1024, int height = 1024);

    [[nodiscard]] const AtlasGlyph* find(std::uint32_t glyphId) const;
    [[nodiscard]] const std::vector<std::uint8_t>& pixels() const { return m_pixels; }
    [[nodiscard]] int width() const { return m_width; }
    [[nodiscard]] int height() const { return m_height; }
    [[nodiscard]] float pixelSize() const { return m_pixelSize; }
    [[nodiscard]] const Font& font() const { return *m_font; }
    [[nodiscard]] float ascent() const { return m_ascent; }
    [[nodiscard]] float lineHeight() const { return m_lineHeight; }

private:
    std::shared_ptr<Font> m_font;
    float m_pixelSize = 0.0f;
    int m_width = 0;
    int m_height = 0;
    float m_ascent = 0.0f;
    float m_lineHeight = 0.0f;
    std::vector<std::uint8_t> m_pixels;
    std::unordered_map<std::uint32_t, AtlasGlyph> m_glyphs;
};

} // namespace velo::text
