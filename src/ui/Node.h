#pragma once

#include "ui/DrawList.h"

#include <memory>
#include <vector>

namespace velo::ui {

class Node {
public:
    explicit Node(RectTransform transform = {});
    virtual ~Node() = default;

    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;
    Node(Node&&) = delete;
    Node& operator=(Node&&) = delete;

    Node& addChild(std::unique_ptr<Node> child);
    std::unique_ptr<Node> removeChild(Node& child);

    [[nodiscard]] Node* parent() const { return m_parent; }
    [[nodiscard]] const std::vector<std::unique_ptr<Node>>& children() const { return m_children; }

    [[nodiscard]] const Rect& rect() const { return m_rect; }
    [[nodiscard]] RectTransform& transform() { return m_transform; }
    [[nodiscard]] const RectTransform& transform() const { return m_transform; }

    [[nodiscard]] bool visible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }

    void layout(const Rect& available);
    void collect(DrawList& out) const;

protected:
    virtual void draw(DrawList& out) const;

private:
    RectTransform m_transform;
    Rect m_rect;
    Node* m_parent = nullptr;
    std::vector<std::unique_ptr<Node>> m_children;
    bool m_visible = true;
};

class RectNode : public Node {
public:
    RectNode(RectTransform transform, Color color, float cornerRadius = 0.0f);

    Color color;
    float cornerRadius = 0.0f;

protected:
    void draw(DrawList& out) const override;
};

} // namespace velo::ui
