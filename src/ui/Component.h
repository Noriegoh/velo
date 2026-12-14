#pragma once

#include "ui/DrawList.h"
#include "ui/Input.h"

namespace velo::ui {

class Node;

class Component {
public:
    Component() = default;
    virtual ~Component() = default;

    Component(const Component&) = delete;
    Component& operator=(const Component&) = delete;
    Component(Component&&) = delete;
    Component& operator=(Component&&) = delete;

    [[nodiscard]] Node* node() const { return m_node; }

    virtual void onAttach(Node&) {}
    virtual void onDetach() {}
    virtual void update(float) {}
    virtual void draw(DrawList&) const {}

    virtual void onPointerEnter(const PointerEvent&) {}
    virtual void onPointerExit(const PointerEvent&) {}
    virtual bool onPointerDown(const PointerEvent&) { return false; }
    virtual void onPointerUp(const PointerEvent&) {}
    virtual void onPointerClick(const PointerEvent&) {}

private:
    friend class Node;

    Node* m_node = nullptr;
};

} // namespace velo::ui
