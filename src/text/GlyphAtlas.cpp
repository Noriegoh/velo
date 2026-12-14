#include "text/GlyphAtlas.h"

#include "text/Sdf.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>
#include <stdexcept>
#include <utility>

namespace velo::text {

GlyphAtlas::GlyphAtlas(std::shared_ptr<Font> font, float pixelSize, int width, int height)
    : m_font(std::move(font))
    , m_pixelSize(pixelSize)
    , m_width(width)
    , m_height(height)
{
    if (!m_font)
    {
        throw std::runtime_error("GlyphAtlas requires a font");
    }
    if (m_width <= 0 || m_height <= 0 || m_pixelSize <= 0.0f)
    {
        throw std::runtime_error("GlyphAtlas dimensions and pixel size must be positive");
    }

    const FontMetrics metrics = m_font->metrics(m_pixelSize);
    m_ascent = metrics.ascent;
    m_lineHeight = metrics.ascent + metrics.descent + metrics.lineGap;
    m_pixels.assign(static_cast<std::size_t>(m_width) * m_height, 0);

    const int padding = std::max(2, static_cast<int>(std::lround(m_pixelSize / 8.0f)));
    int penX = 0;
    int penY = 0;
    int shelfHeight = 0;

    for (char32_t codepoint = 32; codepoint <= 126; ++codepoint)
    {
        const std::uint32_t glyphId = m_font->glyphIndex(codepoint);
        if (glyphId == 0 || m_glyphs.contains(glyphId))
        {
            continue;
        }

        GlyphBitmap bitmap = m_font->rasterize(glyphId, m_pixelSize);
        AtlasGlyph atlasGlyph;
        atlasGlyph.advanceX = bitmap.advanceX;

        if (bitmap.width > 0 && bitmap.height > 0)
        {
            SdfImage sdf = generateSdf(bitmap.pixels.data(), bitmap.width, bitmap.height, padding);

            if (penX + sdf.width > m_width)
            {
                penX = 0;
                penY += shelfHeight + 1;
                shelfHeight = 0;
            }
            if (penY + sdf.height > m_height)
            {
                throw std::runtime_error(std::format("glyph atlas is full at {}x{}", m_width, m_height));
            }

            for (int y = 0; y < sdf.height; ++y)
            {
                std::memcpy(
                    m_pixels.data() + static_cast<std::size_t>(penY + y) * m_width + penX,
                    sdf.pixels.data() + static_cast<std::size_t>(y) * sdf.width,
                    static_cast<std::size_t>(sdf.width)
                );
            }

            atlasGlyph.u0 = static_cast<float>(penX) / static_cast<float>(m_width);
            atlasGlyph.v0 = static_cast<float>(penY) / static_cast<float>(m_height);
            atlasGlyph.u1 = static_cast<float>(penX + sdf.width) / static_cast<float>(m_width);
            atlasGlyph.v1 = static_cast<float>(penY + sdf.height) / static_cast<float>(m_height);
            atlasGlyph.width = static_cast<float>(sdf.width);
            atlasGlyph.height = static_cast<float>(sdf.height);
            atlasGlyph.bearingX = static_cast<float>(bitmap.bearingX - padding);
            atlasGlyph.bearingY = static_cast<float>(bitmap.bearingY + padding);

            penX += sdf.width + 1;
            shelfHeight = std::max(shelfHeight, sdf.height);
        }

        m_glyphs.emplace(glyphId, atlasGlyph);
    }
}

const AtlasGlyph* GlyphAtlas::find(std::uint32_t glyphId) const
{
    const auto it = m_glyphs.find(glyphId);
    return it == m_glyphs.end() ? nullptr : &it->second;
}

} // namespace velo::text
