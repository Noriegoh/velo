#pragma once

#include "ui/Component.h"
#include "ui/Geometry.h"

#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace velo::ui {

class Node {
public:
    explicit Node(RectTransform transform = {});
    ~Node();

    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;
    Node(Node&&) = delete;
    Node& operator=(Node&&) = delete;

    Node& addChild(std::unique_ptr<Node> child);
    std::unique_ptr<Node> removeChild(Node& child);

    template<typename T, typename... Args>
    T& addComponent(Args&&... args)
    {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from velo::ui::Component");
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        T& reference = *component;
        reference.m_node = this;
        m_components.push_back(std::move(component));
        reference.onAttach(*this);
        return reference;
    }

    template<typename T>
    T* getComponent()
    {
        for (const std::unique_ptr<Component>& component : m_components)
        {
            if (auto* typed = dynamic_cast<T*>(component.get()))
            {
                return typed;
            }
        }
        return nullptr;
    }

    template<typename T>
    const T* getComponent() const
    {
        for (const std::unique_ptr<Component>& component : m_components)
        {
            if (const auto* typed = dynamic_cast<const T*>(component.get()))
            {
                return typed;
            }
        }
        return nullptr;
    }

    [[nodiscard]] Node* parent() const { return m_parent; }
    [[nodiscard]] const std::vector<std::unique_ptr<Node>>& children() const { return m_children; }
    [[nodiscard]] const std::vector<std::unique_ptr<Component>>& components() const { return m_components; }

    [[nodiscard]] const std::string& name() const { return m_name; }
    void setName(std::string name) { m_name = std::move(name); }
    [[nodiscard]] Node* findByName(std::string_view name);
    [[nodiscard]] const Node* findByName(std::string_view name) const;

    [[nodiscard]] bool hitTestable() const { return m_hitTestable; }
    void setHitTestable(bool hitTestable) { m_hitTestable = hitTestable; }
    [[nodiscard]] Node* hitTest(float x, float y);

    void clearChildren();

    bool dispatchPointerDown(const PointerEvent& event);
    void dispatchPointerUp(const PointerEvent& event);
    void dispatchPointerClick(const PointerEvent& event);
    void dispatchPointerEnter(const PointerEvent& event);
    void dispatchPointerExit(const PointerEvent& event);

    [[nodiscard]] const Rect& rect() const { return m_rect; }
    [[nodiscard]] RectTransform& transform() { return m_transform; }
    [[nodiscard]] const RectTransform& transform() const { return m_transform; }

    [[nodiscard]] bool visible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }

    void layout(const Rect& available);
    void update(float deltaTime);
    void collect(DrawList& out) const;

private:
    RectTransform m_transform;
    Rect m_rect;
    Node* m_parent = nullptr;
    std::vector<std::unique_ptr<Node>> m_children;
    std::vector<std::unique_ptr<Component>> m_components;
    std::string m_name;
    bool m_hitTestable = false;
    bool m_visible = true;
};

} // namespace velo::ui
