#pragma once

#include "ui/Input.h"
#include "ui/Node.h"

#include <cstdint>
#include <memory>

namespace velo::ui {

class Scene {
public:
    Scene();

    [[nodiscard]] Node& root() { return *m_root; }
    [[nodiscard]] const Node& root() const { return *m_root; }

    void setRoot(std::unique_ptr<Node> root);
    void layout(float width, float height);
    [[nodiscard]] DrawList buildDrawList() const;

    void pointerMove(float x, float y);
    void pointerDown(float x, float y, std::uint8_t button);
    void pointerUp(float x, float y, std::uint8_t button);
    void pointerLeave();
    void resetInput();

private:
    std::unique_ptr<Node> m_root;
    Node* m_hovered = nullptr;
    Node* m_pressed = nullptr;
};

} // namespace velo::ui
