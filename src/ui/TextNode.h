#pragma once

#include "text/GlyphAtlas.h"
#include "ui/Node.h"

#include <memory>
#include <string>
#include <vector>

namespace velo::ui {

class TextNode : public Node {
public:
    TextNode(
        std::shared_ptr<text::GlyphAtlas> atlas,
        std::string text,
        float fontSize,
        Color color,
        RectTransform transform = {}
    );

    void setText(std::string text);
    void setFontSize(float fontSize);
    void setColor(Color color);

    [[nodiscard]] const std::string& text() const { return m_text; }
    [[nodiscard]] float fontSize() const { return m_fontSize; }

protected:
    void draw(DrawList& out) const override;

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
