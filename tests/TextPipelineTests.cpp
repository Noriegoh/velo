#include "text/Font.h"
#include "text/GlyphAtlas.h"
#include "text/Sdf.h"
#include "ui/Scene.h"
#include "ui/TextComponent.h"

#include <cstdio>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <variant>
#include <vector>

namespace {

void require(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

} // namespace

int main()
{
    using namespace velo;

    try
    {
        const std::filesystem::path fontPath =
            std::filesystem::path(VELO_ASSET_DIR) / "fonts" / "Roboto-Variable.ttf";
        auto font = std::make_shared<text::Font>(fontPath);

        const std::vector<text::ShapedGlyph> shaped = font->shape("Velo", 32.0f);
        require(!shaped.empty(), "shaping should produce glyphs");
        float advance = 0.0f;
        for (const text::ShapedGlyph& glyph : shaped)
        {
            advance += glyph.advanceX;
        }
        require(advance > 0.0f, "shaped advance should be positive");

        auto atlas = std::make_shared<text::GlyphAtlas>(font, 32.0f);
        const std::uint32_t vGlyph = font->glyphIndex(U'V');
        const text::AtlasGlyph* atlasV = atlas->find(vGlyph);
        require(atlasV != nullptr, "V should be present in the atlas");
        require(atlasV->width > 0.0f && atlasV->height > 0.0f, "V should have a glyph quad");
        require(atlasV->u1 > atlasV->u0 && atlasV->v1 > atlasV->v0, "V UVs should be valid");

        bool hasCoverage = false;
        for (const std::uint8_t pixel : atlas->pixels())
        {
            if (pixel != 0)
            {
                hasCoverage = true;
                break;
            }
        }
        require(hasCoverage, "atlas should contain SDF coverage");

        std::vector<std::uint8_t> coverage(8 * 8, 0);
        for (int y = 2; y < 6; ++y)
        {
            for (int x = 2; x < 6; ++x)
            {
                coverage[static_cast<std::size_t>(y) * 8 + x] = 255;
            }
        }
        const text::SdfImage sdf = text::generateSdf(coverage.data(), 8, 8, 4);
        require(sdf.width == 16 && sdf.height == 16, "SDF dimensions should include padding");
        require(sdf.pixels[8 * 16 + 8] > 128, "SDF center should be inside");
        require(sdf.pixels[0] < 128, "SDF corner should be outside");

        ui::Scene scene;
        auto textNode = std::make_unique<ui::Node>(ui::RectTransform::stretch(20.0f, 20.0f, 20.0f, 20.0f));
        textNode->addComponent<ui::TextComponent>(
            atlas,
            "Hello",
            24.0f,
            Color{1.0f, 1.0f, 1.0f, 1.0f}
        );
        scene.root().addChild(std::move(textNode));
        scene.layout(800.0f, 600.0f);

        const ui::DrawList drawList = scene.buildDrawList();
        std::size_t glyphCount = 0;
        for (const ui::DrawCommand& command : drawList)
        {
            if (const auto* glyph = std::get_if<ui::GlyphQuad>(&command))
            {
                ++glyphCount;
                require(glyph->rect.width > 0.0f && glyph->rect.height > 0.0f, "glyph quad should be non-empty");
                require(
                    glyph->u0 >= 0.0f && glyph->u1 <= 1.0f && glyph->v0 >= 0.0f && glyph->v1 <= 1.0f,
                    "glyph UVs should be normalized"
                );
            }
        }
        require(glyphCount > 0, "TextComponent should emit glyph quads");
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }

    std::puts("text tests passed");
    return 0;
}
