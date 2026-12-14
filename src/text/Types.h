#pragma once

#include <cstdint>
#include <vector>

namespace velo::text {

struct ShapedGlyph {
    std::uint32_t glyphId = 0;
    float advanceX = 0.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
};

struct GlyphBitmap {
    int width = 0;
    int height = 0;
    int bearingX = 0;
    int bearingY = 0;
    float advanceX = 0.0f;
    std::vector<std::uint8_t> pixels;
};

struct FontMetrics {
    float ascent = 0.0f;
    float descent = 0.0f;
    float lineGap = 0.0f;
};

} // namespace velo::text
