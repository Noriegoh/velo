#pragma once

#include "ui/Node.h"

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

private:
    std::unique_ptr<Node> m_root;
};

} // namespace velo::ui
