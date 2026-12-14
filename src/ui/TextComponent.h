#pragma once

#include "text/GlyphAtlas.h"
#include "ui/Component.h"

#include <memory>
#include <string>
#include <vector>

namespace velo::ui {

class TextComponent : public Component {
public:
    TextComponent(
        std::shared_ptr<text::GlyphAtlas> atlas,
        std::string text,
        float fontSize,
        Color color
    );

    void draw(DrawList& out) const override;

    void setText(std::string text);
    void setFontSize(float fontSize);
    void setColor(Color color);

    [[nodiscard]] const std::string& text() const { return m_text; }
    [[nodiscard]] float fontSize() const { return m_fontSize; }

private:
    void rebuild() const;

    std::shared_ptr<text::GlyphAtlas> m_atlas;
    std::string m_text;
    float m_fontSize = 16.0f;
    Color m_color;
    mutable bool m_dirty = true;
    mutable Rect m_cachedRect;
    mutable std::vector<GlyphQuad> m_glyphs;
};

} // namespace velo::ui
