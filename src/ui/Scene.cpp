#include "ui/Scene.h"

namespace velo::ui {

Scene::Scene()
    : m_root(std::make_unique<Node>(RectTransform::stretch()))
{
}

void Scene::setRoot(std::unique_ptr<Node> root)
{
    m_root = root ? std::move(root) : std::make_unique<Node>(RectTransform::stretch());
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
