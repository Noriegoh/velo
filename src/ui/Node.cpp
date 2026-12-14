#include "ui/Node.h"

#include <algorithm>

namespace velo::ui {

Node::Node(RectTransform transform)
    : m_transform(transform)
{
}

Node::~Node() = default;

Node& Node::addChild(std::unique_ptr<Node> child)
{
    Node& reference = *child;
    reference.m_parent = this;
    m_children.push_back(std::move(child));
    return reference;
}

std::unique_ptr<Node> Node::removeChild(Node& child)
{
    const auto it = std::find_if(
        m_children.begin(),
        m_children.end(),
        [&child](const std::unique_ptr<Node>& candidate) { return candidate.get() == &child; }
    );
    if (it == m_children.end())
    {
        return nullptr;
    }

    std::unique_ptr<Node> removed = std::move(*it);
    m_children.erase(it);
    removed->m_parent = nullptr;
    return removed;
}

Node* Node::findByName(std::string_view targetName)
{
    if (m_name == targetName)
    {
        return this;
    }
    for (const std::unique_ptr<Node>& child : m_children)
    {
        if (Node* found = child->findByName(targetName))
        {
            return found;
        }
    }
    return nullptr;
}

const Node* Node::findByName(std::string_view targetName) const
{
    if (m_name == targetName)
    {
        return this;
    }
    for (const std::unique_ptr<Node>& child : m_children)
    {
        if (const Node* found = child->findByName(targetName))
        {
            return found;
        }
    }
    return nullptr;
}

Node* Node::hitTest(float x, float y)
{
    if (!m_visible || !m_rect.contains(x, y))
    {
        return nullptr;
    }

    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it)
    {
        if (Node* hit = (*it)->hitTest(x, y))
        {
            return hit;
        }
    }

    return m_hitTestable ? this : nullptr;
}

void Node::clearChildren()
{
    m_children.clear();
}

bool Node::dispatchPointerDown(const PointerEvent& event)
{
    for (auto it = m_components.rbegin(); it != m_components.rend(); ++it)
    {
        if ((*it)->onPointerDown(event))
        {
            return true;
        }
    }
    return m_parent ? m_parent->dispatchPointerDown(event) : false;
}

void Node::dispatchPointerUp(const PointerEvent& event)
{
    for (auto it = m_components.rbegin(); it != m_components.rend(); ++it)
    {
        (*it)->onPointerUp(event);
    }
    if (m_parent)
    {
        m_parent->dispatchPointerUp(event);
    }
}

void Node::dispatchPointerClick(const PointerEvent& event)
{
    for (auto it = m_components.rbegin(); it != m_components.rend(); ++it)
    {
        (*it)->onPointerClick(event);
    }
    if (m_parent)
    {
        m_parent->dispatchPointerClick(event);
    }
}

void Node::dispatchPointerEnter(const PointerEvent& event)
{
    for (const std::unique_ptr<Component>& component : m_components)
    {
        component->onPointerEnter(event);
    }
}

void Node::dispatchPointerExit(const PointerEvent& event)
{
    for (const std::unique_ptr<Component>& component : m_components)
    {
        component->onPointerExit(event);
    }
}

void Node::layout(const Rect& available)
{
    m_rect = m_transform.resolve(available);
    for (const std::unique_ptr<Node>& child : m_children)
    {
        child->layout(m_rect);
    }
}

void Node::update(float deltaTime)
{
    for (const std::unique_ptr<Component>& component : m_components)
    {
        component->update(deltaTime);
    }
    for (const std::unique_ptr<Node>& child : m_children)
    {
        child->update(deltaTime);
    }
}

void Node::collect(DrawList& out) const
{
    if (!m_visible)
    {
        return;
    }

    for (const std::unique_ptr<Component>& component : m_components)
    {
        component->draw(out);
    }
    for (const std::unique_ptr<Node>& child : m_children)
    {
        child->collect(out);
    }
}

} // namespace velo::ui
