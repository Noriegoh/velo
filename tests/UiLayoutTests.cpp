#include "ui/RectComponent.h"
#include "ui/Scene.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <variant>

namespace {

bool nearlyEqual(float a, float b, float epsilon = 0.001f)
{
    return std::fabs(a - b) <= epsilon;
}

void require(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

void requireRect(const velo::ui::Rect& rect, float x, float y, float width, float height, const char* message)
{
    if (!nearlyEqual(rect.x, x) || !nearlyEqual(rect.y, y) || !nearlyEqual(rect.width, width)
        || !nearlyEqual(rect.height, height))
    {
        throw std::runtime_error(message);
    }
}

} // namespace

int main()
{
    using namespace velo;

    try
    {
        {
            const ui::Rect parent{0.0f, 0.0f, 1000.0f, 500.0f};
            const ui::Rect rect = ui::RectTransform::point(0.5f, 0.5f, 200.0f, 100.0f).resolve(parent);
            requireRect(rect, 400.0f, 200.0f, 200.0f, 100.0f, "point anchor should center the rect");
        }

        {
            const ui::Rect parent{0.0f, 0.0f, 1000.0f, 500.0f};
            const ui::Rect rect = ui::RectTransform::stretch(10.0f, 20.0f, 30.0f, 40.0f).resolve(parent);
            requireRect(rect, 10.0f, 20.0f, 960.0f, 440.0f, "stretch should honor margins");
        }

        {
            const ui::Rect parent{0.0f, 0.0f, 1000.0f, 500.0f};
            const ui::Rect rect = ui::RectTransform::topStretch(64.0f, 8.0f).resolve(parent);
            requireRect(rect, 8.0f, 8.0f, 984.0f, 64.0f, "top stretch should inset from the top");
        }

        {
            const ui::Rect parent{0.0f, 0.0f, 1000.0f, 500.0f};
            const ui::Rect rect = ui::RectTransform::bottomRight(120.0f, 40.0f, 16.0f).resolve(parent);
            requireRect(rect, 864.0f, 444.0f, 120.0f, 40.0f, "bottom right should pin to the corner");
        }

        {
            ui::Scene scene;
            auto parent = std::make_unique<ui::Node>(ui::RectTransform::point(0.5f, 0.5f, 400.0f, 200.0f));
            parent->addComponent<ui::RectComponent>(Color{1.0f, 0.0f, 0.0f, 1.0f}, 8.0f);
            ui::Node& parentNode = scene.root().addChild(std::move(parent));
            auto child = std::make_unique<ui::Node>(ui::RectTransform::bottomRight(50.0f, 20.0f, 5.0f));
            child->addComponent<ui::RectComponent>(Color{0.0f, 1.0f, 0.0f, 1.0f}, 2.0f);
            parentNode.addChild(std::move(child));

            scene.layout(1000.0f, 500.0f);
            const ui::DrawList drawList = scene.buildDrawList();
            require(drawList.size() == 2, "draw list should contain parent and child");
            const ui::Quad& parentQuad = std::get<ui::Quad>(drawList[0]);
            const ui::Quad& childQuad = std::get<ui::Quad>(drawList[1]);
            requireRect(parentQuad.rect, 300.0f, 150.0f, 400.0f, 200.0f, "parent rect mismatch");
            requireRect(childQuad.rect, 645.0f, 325.0f, 50.0f, 20.0f, "child rect mismatch");
            require(nearlyEqual(parentQuad.cornerRadius, 8.0f), "parent radius mismatch");
            require(nearlyEqual(childQuad.color.g, 1.0f), "child color mismatch");
        }

        {
            ui::Scene scene;
            auto node = std::make_unique<ui::Node>();
            ui::Node& reference = scene.root().addChild(std::move(node));
            std::unique_ptr<ui::Node> removed = scene.root().removeChild(reference);
            require(removed != nullptr, "removeChild should return ownership");
            require(scene.root().children().empty(), "removeChild should detach the node");
        }
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }

    std::puts("ui tests passed");
    return 0;
}
