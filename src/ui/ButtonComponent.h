#pragma once

#include "core/Color.h"
#include "ui/Component.h"

#include <functional>

namespace velo::ui {

class RectComponent;

class ButtonComponent : public Component {
public:
    ButtonComponent(Color hoverColor, Color pressedColor);

    void onAttach(Node& node) override;
    void onPointerEnter(const PointerEvent& event) override;
    void onPointerExit(const PointerEvent& event) override;
    bool onPointerDown(const PointerEvent& event) override;
    void onPointerUp(const PointerEvent& event) override;
    void onPointerClick(const PointerEvent& event) override;

    std::function<void()> onClick;

private:
    void updateColor();

    RectComponent* m_rect = nullptr;
    Color m_baseColor{};
    Color m_hoverColor{};
    Color m_pressedColor{};
    bool m_hovered = false;
    bool m_pressed = false;
};

} // namespace velo::ui
