#include "ui/ButtonComponent.h"

#include "ui/Node.h"
#include "ui/RectComponent.h"

namespace velo::ui {

ButtonComponent::ButtonComponent(Color hoverColor, Color pressedColor)
    : m_hoverColor(hoverColor)
    , m_pressedColor(pressedColor)
{
}

void ButtonComponent::onAttach(Node& node)
{
    m_rect = node.getComponent<RectComponent>();
    if (m_rect)
    {
        m_baseColor = m_rect->color;
    }
}

void ButtonComponent::onPointerEnter(const PointerEvent&)
{
    m_hovered = true;
    updateColor();
}

void ButtonComponent::onPointerExit(const PointerEvent&)
{
    m_hovered = false;
    updateColor();
}

bool ButtonComponent::onPointerDown(const PointerEvent& event)
{
    if (event.button != static_cast<std::uint8_t>(PointerButton::Left))
    {
        return false;
    }
    m_pressed = true;
    updateColor();
    return true;
}

void ButtonComponent::onPointerUp(const PointerEvent&)
{
    m_pressed = false;
    updateColor();
}

void ButtonComponent::onPointerClick(const PointerEvent&)
{
    if (onClick)
    {
        onClick();
    }
}

void ButtonComponent::updateColor()
{
    if (!m_rect)
    {
        return;
    }

    if (m_pressed)
    {
        m_rect->color = m_pressedColor;
    }
    else if (m_hovered)
    {
        m_rect->color = m_hoverColor;
    }
    else
    {
        m_rect->color = m_baseColor;
    }
}

} // namespace velo::ui
