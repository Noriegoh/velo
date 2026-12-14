#pragma once

#include "text/Types.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

namespace velo::text {

class Font {
public:
    explicit Font(const std::filesystem::path& path);
    ~Font();

    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;
    Font(Font&&) = delete;
    Font& operator=(Font&&) = delete;

    [[nodiscard]] std::vector<ShapedGlyph> shape(std::string_view text, float pixelSize) const;
    [[nodiscard]] GlyphBitmap rasterize(std::uint32_t glyphId, float pixelSize);
    [[nodiscard]] FontMetrics metrics(float pixelSize);
    [[nodiscard]] std::uint32_t glyphIndex(char32_t codepoint) const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace velo::text
