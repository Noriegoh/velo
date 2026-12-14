#include "ui/Scene.h"

namespace velo::ui {

Scene::Scene()
    : m_root(std::make_unique<Node>(RectTransform::stretch()))
{
}

void Scene::setRoot(std::unique_ptr<Node> root)
{
    m_root = root ? std::move(root) : std::make_unique<Node>(RectTransform::stretch());
    m_hovered = nullptr;
    m_pressed = nullptr;
}

void Scene::pointerMove(float x, float y)
{
    const PointerEvent event{x, y, 0};
    Node* hit = m_root->hitTest(x, y);
    if (hit == m_hovered)
    {
        return;
    }

    if (m_hovered)
    {
        m_hovered->dispatchPointerExit(event);
    }
    m_hovered = hit;
    if (m_hovered)
    {
        m_hovered->dispatchPointerEnter(event);
    }
}

void Scene::pointerDown(float x, float y, std::uint8_t button)
{
    const PointerEvent event{x, y, button};
    m_pressed = m_root->hitTest(x, y);
    if (m_pressed)
    {
        m_pressed->dispatchPointerDown(event);
    }
}

void Scene::pointerUp(float x, float y, std::uint8_t button)
{
    const PointerEvent event{x, y, button};
    Node* released = m_root->hitTest(x, y);
    if (m_pressed)
    {
        m_pressed->dispatchPointerUp(event);
    }
    if (m_pressed && released == m_pressed)
    {
        m_pressed->dispatchPointerClick(event);
    }
    m_pressed = nullptr;
}

void Scene::pointerLeave()
{
    if (m_hovered)
    {
        m_hovered->dispatchPointerExit(PointerEvent{});
        m_hovered = nullptr;
    }
}

void Scene::resetInput()
{
    m_hovered = nullptr;
    m_pressed = nullptr;
}

void Scene::layout(float width, float height)
{
    m_root->layout({0.0f, 0.0f, width, height});
}

DrawList Scene::buildDrawList() const
{
    DrawList drawList;
    m_root->collect(drawList);
    return drawList;
}

} // namespace velo::ui
