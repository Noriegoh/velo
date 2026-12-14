#pragma once

#include "core/Color.h"
#include "ui/Component.h"

namespace velo::ui {

class RectComponent : public Component {
public:
    explicit RectComponent(Color color, float cornerRadius = 0.0f);

    void onAttach(Node& node) override;
    void draw(DrawList& out) const override;

    Color color;
    float cornerRadius = 0.0f;
};

} // namespace velo::ui
