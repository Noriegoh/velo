#include "text/Font.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <hb.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace velo::text {

struct Font::Impl {
    FT_Library library = nullptr;
    FT_Face face = nullptr;
    std::vector<std::uint8_t> data;
};

Font::Font(const std::filesystem::path& path)
    : m_impl(std::make_unique<Impl>())
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error(std::format("failed to open font '{}'", path.string()));
    }

    m_impl->data.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    if (m_impl->data.empty())
    {
        throw std::runtime_error(std::format("font '{}' is empty", path.string()));
    }

    FT_Error error = FT_Init_FreeType(&m_impl->library);
    if (error)
    {
        throw std::runtime_error(std::format("FT_Init_FreeType failed ({})", error));
    }

    error = FT_New_Memory_Face(
        m_impl->library,
        m_impl->data.data(),
        static_cast<FT_Long>(m_impl->data.size()),
        0,
        &m_impl->face
    );
    if (error)
    {
        FT_Done_FreeType(m_impl->library);
        m_impl->library = nullptr;
        throw std::runtime_error(std::format("FT_New_Memory_Face failed for '{}' ({})", path.string(), error));
    }
}

Font::~Font()
{
    if (m_impl->face)
    {
        FT_Done_Face(m_impl->face);
    }
    if (m_impl->library)
    {
        FT_Done_FreeType(m_impl->library);
    }
}

std::vector<ShapedGlyph> Font::shape(std::string_view text, float pixelSize) const
{
    hb_blob_t* blob = hb_blob_create(
        reinterpret_cast<const char*>(m_impl->data.data()),
        static_cast<unsigned int>(m_impl->data.size()),
        HB_MEMORY_MODE_READONLY,
        nullptr,
        nullptr
    );
    hb_face_t* face = hb_face_create(blob, 0);
    hb_font_t* font = hb_font_create(face);
    const int scale = static_cast<int>(std::lround(pixelSize * 64.0f));
    hb_font_set_scale(font, scale, scale);

    hb_buffer_t* buffer = hb_buffer_create();
    hb_buffer_add_utf8(buffer, text.data(), static_cast<int>(text.size()), 0, static_cast<int>(text.size()));
    hb_buffer_guess_segment_properties(buffer);
    hb_shape(font, buffer, nullptr, 0);

    unsigned int count = 0;
    const hb_glyph_info_t* info = hb_buffer_get_glyph_infos(buffer, &count);
    const hb_glyph_position_t* positions = hb_buffer_get_glyph_positions(buffer, &count);

    std::vector<ShapedGlyph> glyphs;
    glyphs.reserve(count);
    for (unsigned int i = 0; i < count; ++i)
    {
        glyphs.push_back(
            {
                info[i].codepoint,
                static_cast<float>(positions[i].x_advance) / 64.0f,
                static_cast<float>(positions[i].x_offset) / 64.0f,
                static_cast<float>(positions[i].y_offset) / 64.0f,
            }
        );
    }

    hb_buffer_destroy(buffer);
    hb_font_destroy(font);
    hb_face_destroy(face);
    hb_blob_destroy(blob);
    return glyphs;
}

GlyphBitmap Font::rasterize(std::uint32_t glyphId, float pixelSize)
{
    const FT_UInt size = static_cast<FT_UInt>(std::max(1L, std::lround(pixelSize)));
    FT_Error error = FT_Set_Pixel_Sizes(m_impl->face, 0, size);
    if (error)
    {
        throw std::runtime_error(std::format("FT_Set_Pixel_Sizes failed ({})", error));
    }

    error = FT_Load_Glyph(m_impl->face, glyphId, FT_LOAD_DEFAULT);
    if (error)
    {
        throw std::runtime_error(std::format("FT_Load_Glyph failed ({})", error));
    }

    error = FT_Render_Glyph(m_impl->face->glyph, FT_RENDER_MODE_NORMAL);
    if (error)
    {
        throw std::runtime_error(std::format("FT_Render_Glyph failed ({})", error));
    }

    const FT_GlyphSlot slot = m_impl->face->glyph;
    GlyphBitmap bitmap;
    bitmap.width = static_cast<int>(slot->bitmap.width);
    bitmap.height = static_cast<int>(slot->bitmap.rows);
    bitmap.bearingX = slot->bitmap_left;
    bitmap.bearingY = slot->bitmap_top;
    bitmap.advanceX = static_cast<float>(slot->advance.x) / 64.0f;

    if (bitmap.width > 0 && bitmap.height > 0)
    {
        bitmap.pixels.resize(static_cast<std::size_t>(bitmap.width) * static_cast<std::size_t>(bitmap.height));
        for (int y = 0; y < bitmap.height; ++y)
        {
            std::memcpy(
                bitmap.pixels.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(bitmap.width),
                slot->bitmap.buffer + static_cast<std::ptrdiff_t>(y) * slot->bitmap.pitch,
                static_cast<std::size_t>(bitmap.width)
            );
        }
    }

    return bitmap;
}

FontMetrics Font::metrics(float pixelSize)
{
    const FT_UInt size = static_cast<FT_UInt>(std::max(1L, std::lround(pixelSize)));
    const FT_Error error = FT_Set_Pixel_Sizes(m_impl->face, 0, size);
    if (error)
    {
        throw std::runtime_error(std::format("FT_Set_Pixel_Sizes failed ({})", error));
    }

    const FT_Size_Metrics& metrics = m_impl->face->size->metrics;
    FontMetrics result;
    result.ascent = static_cast<float>(metrics.ascender) / 64.0f;
    result.descent = -static_cast<float>(metrics.descender) / 64.0f;
    const float height = static_cast<float>(metrics.height) / 64.0f;
    result.lineGap = std::max(0.0f, height - (result.ascent + result.descent));
    return result;
}

std::uint32_t Font::glyphIndex(char32_t codepoint) const
{
    return static_cast<std::uint32_t>(FT_Get_Char_Index(m_impl->face, static_cast<FT_ULong>(codepoint)));
}

} // namespace velo::text
