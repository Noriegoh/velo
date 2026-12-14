#include "ui/TextComponent.h"

#include "ui/Node.h"

#include <string_view>
#include <utility>

namespace velo::ui {

TextComponent::TextComponent(
    std::shared_ptr<text::GlyphAtlas> atlas,
    std::string text,
    float fontSize,
    Color color
)
    : m_atlas(std::move(atlas))
    , m_text(std::move(text))
    , m_fontSize(fontSize)
    , m_color(color)
{
}

void TextComponent::setText(std::string text)
{
    m_text = std::move(text);
    m_dirty = true;
}

void TextComponent::setFontSize(float fontSize)
{
    m_fontSize = fontSize;
    m_dirty = true;
}

void TextComponent::setColor(Color color)
{
    m_color = color;
    m_dirty = true;
}

void TextComponent::draw(DrawList& out) const
{
    const Node* owner = node();
    if (!owner || !m_atlas || m_text.empty() || m_fontSize <= 0.0f)
    {
        return;
    }

    if (m_dirty || !(m_cachedRect == owner->rect()))
    {
        rebuild();
    }

    for (const GlyphQuad& glyph : m_glyphs)
    {
        out.push_back(glyph);
    }
}

void TextComponent::rebuild() const
{
    const Node* owner = node();
    if (!owner)
    {
        return;
    }

    m_glyphs.clear();
    m_cachedRect = owner->rect();
    m_dirty = false;

    const text::GlyphAtlas& atlas = *m_atlas;
    const text::Font& font = atlas.font();
    const float scale = m_fontSize / atlas.pixelSize();
    const float ascent = atlas.ascent() * scale;
    const float lineHeight = atlas.lineHeight() * scale;
    float lineTop = owner->rect().y;

    std::size_t start = 0;
    while (start <= m_text.size())
    {
        std::size_t end = m_text.find('\n', start);
        if (end == std::string::npos)
        {
            end = m_text.size();
        }

        std::string_view line(m_text.data() + start, end - start);
        if (!line.empty() && line.back() == '\r')
        {
            line.remove_suffix(1);
        }

        if (!line.empty())
        {
            const std::vector<text::ShapedGlyph> shaped = font.shape(line, m_fontSize);
            float penX = owner->rect().x;
            const float baseline = lineTop + ascent;

            for (const text::ShapedGlyph& glyph : shaped)
            {
                const text::AtlasGlyph* atlasGlyph = atlas.find(glyph.glyphId);
                if (atlasGlyph && atlasGlyph->width > 0.0f && atlasGlyph->height > 0.0f)
                {
                    GlyphQuad quad;
                    quad.rect = {
                        penX + (atlasGlyph->bearingX + glyph.offsetX) * scale,
                        baseline - (atlasGlyph->bearingY + glyph.offsetY) * scale,
                        atlasGlyph->width * scale,
                        atlasGlyph->height * scale,
                    };
                    quad.u0 = atlasGlyph->u0;
                    quad.v0 = atlasGlyph->v0;
                    quad.u1 = atlasGlyph->u1;
                    quad.v1 = atlasGlyph->v1;
                    quad.color = m_color;
                    m_glyphs.push_back(quad);
                }

                penX += glyph.advanceX;
            }
        }

        lineTop += lineHeight;
        if (end == m_text.size())
        {
            break;
        }
        start = end + 1;
    }
}

} // namespace velo::ui
