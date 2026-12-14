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
