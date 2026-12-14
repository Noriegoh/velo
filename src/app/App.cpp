#include "app/App.h"

#include "ui/RectComponent.h"
#include "ui/ShaderComponent.h"
#include "ui/TextComponent.h"

#include <SDL3/SDL.h>

#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace velo {

App::App(AppOptions options)
    : m_window("Velo", options.width, options.height, options.backend == gpu::Backend::Vulkan)
    , m_gpu(
          options.backend,
          m_window.nativeHandle(),
          static_cast<std::uint32_t>(m_window.pixelWidth()),
          static_cast<std::uint32_t>(m_window.pixelHeight()),
          options.validation
      )
    , m_font(std::make_shared<text::Font>(options.fontPath))
    , m_atlas(std::make_shared<text::GlyphAtlas>(m_font, 48.0f))
    , m_uiRenderer(m_gpu, *m_atlas, "assets/shaders")
    , m_scene()
    , m_maxFrames(options.maxFrames)
{
    buildDemoScene();
    std::cout << "Velo starting with the " << gpu::toString(options.backend) << " backend\n";
}

int App::run()
{
    bool running = true;
    int presentedFrames = 0;
    int acquireFailures = 0;

    while (running && (m_maxFrames == 0 || presentedFrames < m_maxFrames))
    {
        SDL_Event event;
        while (m_window.pollEvent(event))
        {
            switch (event.type)
            {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                running = false;
                break;
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                m_gpu.resize(
                    static_cast<std::uint32_t>(m_window.pixelWidth()),
                    static_cast<std::uint32_t>(m_window.pixelHeight())
                );
                break;
            default:
                break;
            }
        }

        if (!running)
        {
            break;
        }

        if (!m_gpu.beginFrame())
        {
            ++acquireFailures;
            if (m_maxFrames > 0 && acquireFailures > 1000)
            {
                throw std::runtime_error("could not acquire a swapchain image");
            }
            SDL_Delay(1);
            continue;
        }
        acquireFailures = 0;

        const auto width = static_cast<std::uint32_t>(m_window.pixelWidth());
        const auto height = static_cast<std::uint32_t>(m_window.pixelHeight());
        const float time = static_cast<float>(SDL_GetTicks()) / 1000.0f;

        m_scene.layout(static_cast<float>(width), static_cast<float>(height));
        if (m_pulse)
        {
            m_pulse->transform().sizeDeltaX = 160.0f + 48.0f * std::sin(time * 2.0f);
        }

        m_gpu.clear(
            {
                0.04f + 0.02f * std::sin(time),
                0.05f + 0.02f * std::sin(time + 2.0f),
                0.08f + 0.02f * std::sin(time + 4.0f),
                1.0f,
            }
        );

        const ui::DrawList drawList = m_scene.buildDrawList();
        m_uiRenderer.render(m_gpu, drawList, width, height);

        m_gpu.endFrame();
        ++presentedFrames;
    }

    std::cout << "presented " << presentedFrames << " frames\n";
    return 0;
}

void App::buildDemoScene()
{
    ui::Node& root = m_scene.root();

    const auto makeRect = [](ui::RectTransform transform, Color color, float cornerRadius) {
        auto node = std::make_unique<ui::Node>(transform);
        node->addComponent<ui::RectComponent>(color, cornerRadius);
        return node;
    };
    const auto makeText = [this](
                              ui::RectTransform transform,
                              std::string text,
                              float fontSize,
                              Color color
                          ) {
        auto node = std::make_unique<ui::Node>(transform);
        node->addComponent<ui::TextComponent>(m_atlas, std::move(text), fontSize, color);
        return node;
    };

    ui::Node& panel = root.addChild(
        makeRect(ui::RectTransform::stretch(24.0f, 24.0f, 24.0f, 24.0f), Color{0.07f, 0.08f, 0.10f, 1.0f}, 28.0f)
    );

    ui::Node& headerNode = panel.addChild(
        makeRect(ui::RectTransform::topStretch(72.0f), Color{0.14f, 0.18f, 0.30f, 1.0f}, 28.0f)
    );
    headerNode.addChild(
        makeText(
            ui::RectTransform::stretch(24.0f, 18.0f, 24.0f, 0.0f),
            "VELO / UI",
            22.0f,
            Color{0.85f, 0.90f, 1.0f, 1.0f}
        )
    );

    ui::Node& cardNode = panel.addChild(
        makeRect(
            ui::RectTransform::point(0.5f, 0.5f, 560.0f, 300.0f),
            Color{0.11f, 0.13f, 0.17f, 0.97f},
            22.0f
        )
    );
    cardNode.addComponent<ui::ShaderComponent>("gradient", 22.0f)
        .set("colorTop", Color{0.18f, 0.34f, 0.52f, 0.85f})
        .set("colorBottom", Color{0.08f, 0.09f, 0.12f, 0.95f});
    cardNode.addChild(
        makeText(
            ui::RectTransform::topStretch(64.0f, 36.0f),
            "Velo",
            52.0f,
            Color{0.95f, 0.97f, 1.0f, 1.0f}
        )
    );

    m_pulse = &cardNode.addChild(
        makeRect(
            ui::RectTransform::point(0.0f, 0.0f, 140.0f, 6.0f).pivot(0.0f, 0.0f).position(36.0f, 112.0f),
            Color{0.32f, 0.72f, 0.96f, 1.0f},
            3.0f
        )
    );

    cardNode.addChild(
        makeText(
            ui::RectTransform::topStretch(28.0f, 136.0f),
            "GPU-native UI, shaped and drawn with Slang.",
            20.0f,
            Color{0.64f, 0.70f, 0.80f, 1.0f}
        )
    );
    cardNode.addChild(
        makeText(
            ui::RectTransform::topStretch(24.0f, 172.0f),
            "retained tree  /  SDF glyphs  /  custom shaders",
            16.0f,
            Color{0.46f, 0.52f, 0.62f, 1.0f}
        )
    );

    ui::Node& badgeNode = cardNode.addChild(
        makeRect(
            ui::RectTransform::bottomRight(160.0f, 44.0f, 28.0f),
            Color{0.30f, 0.68f, 0.45f, 1.0f},
            14.0f
        )
    );
    badgeNode.addChild(
        makeText(
            ui::RectTransform::stretch(14.0f, 12.0f, 14.0f, 12.0f),
            "M3  COMPONENTS",
            16.0f,
            Color{0.92f, 1.0f, 0.95f, 1.0f}
        )
    );
}

} // namespace velo
