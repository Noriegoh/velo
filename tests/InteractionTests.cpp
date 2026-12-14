#include "ui/ButtonComponent.h"
#include "ui/Node.h"
#include "ui/RectComponent.h"
#include "ui/Scene.h"

#include <cstdio>
#include <memory>
#include <stdexcept>

namespace {

void require(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

bool sameColor(const velo::Color& a, const velo::Color& b)
{
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

} // namespace

int main()
{
    using namespace velo;

    try
    {
        ui::Scene scene;

        auto container = std::make_unique<ui::Node>(ui::RectTransform::stretch());
        container->setName("container");
        ui::Node& containerRef = scene.root().addChild(std::move(container));
        require(!containerRef.hitTestable(), "plain containers should not capture hits by default");

        auto button = std::make_unique<ui::Node>(ui::RectTransform::point(0.5f, 0.5f, 200.0f, 80.0f));
        button->setName("button");
        button->addComponent<ui::RectComponent>(Color{0.2f, 0.3f, 0.8f, 1.0f}, 8.0f);
        auto& buttonComponent = button->addComponent<ui::ButtonComponent>(
            Color{0.3f, 0.4f, 0.9f, 1.0f},
            Color{0.1f, 0.2f, 0.6f, 1.0f}
        );

        int clicks = 0;
        buttonComponent.onClick = [&clicks] { ++clicks; };

        ui::Node& buttonRef = containerRef.addChild(std::move(button));
        scene.layout(800.0f, 600.0f);

        require(scene.root().findByName("button") == &buttonRef, "findByName should find nested nodes");
        require(scene.root().hitTest(400.0f, 300.0f) == &buttonRef, "hit test should find the button");
        require(scene.root().hitTest(10.0f, 10.0f) == nullptr, "hit test should miss outside the button");

        auto* rect = buttonRef.getComponent<ui::RectComponent>();
        require(rect != nullptr, "button should have a rect component");

        scene.pointerMove(400.0f, 300.0f);
        require(
            sameColor(rect->color, Color{0.3f, 0.4f, 0.9f, 1.0f}),
            "hover should use the hover color"
        );

        scene.pointerDown(400.0f, 300.0f, 1);
        require(
            sameColor(rect->color, Color{0.1f, 0.2f, 0.6f, 1.0f}),
            "press should use the pressed color"
        );

        scene.pointerUp(400.0f, 300.0f, 1);
        require(clicks == 1, "release inside should click once");
        require(
            sameColor(rect->color, Color{0.3f, 0.4f, 0.9f, 1.0f}),
            "release should return to the hover color"
        );

        scene.pointerDown(10.0f, 10.0f, 1);
        scene.pointerUp(10.0f, 10.0f, 1);
        require(clicks == 1, "clicks outside should not fire");

        containerRef.clearChildren();
        require(containerRef.children().empty(), "clearChildren should remove children");
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }

    std::puts("interaction tests passed");
    return 0;
}
