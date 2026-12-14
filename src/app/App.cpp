#include "app/App.h"

#include "doc/Parser.h"
#include "ui/ButtonComponent.h"
#include "ui/RectComponent.h"

#include <SDL3/SDL.h>

#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>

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
    , m_documentCompiler()
    , m_documentPath(options.documentPath)
    , m_maxFrames(options.maxFrames)
{
    loadDocument();
    std::cout << "Velo starting with the " << gpu::toString(options.backend) << " backend\n";
}

int App::run()
{
    bool running = true;
    int presentedFrames = 0;
    int acquireFailures = 0;
    std::uint64_t lastTicks = SDL_GetTicks();
    float reloadTimer = 0.0f;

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
            case SDL_EVENT_MOUSE_MOTION:
                m_scene.pointerMove(
                    event.motion.x * m_window.pixelScaleX(),
                    event.motion.y * m_window.pixelScaleY()
                );
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                m_scene.pointerDown(
                    event.button.x * m_window.pixelScaleX(),
                    event.button.y * m_window.pixelScaleY(),
                    event.button.button
                );
                break;
            case SDL_EVENT_MOUSE_BUTTON_UP:
                m_scene.pointerUp(
                    event.button.x * m_window.pixelScaleX(),
                    event.button.y * m_window.pixelScaleY(),
                    event.button.button
                );
                break;
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
                m_scene.pointerLeave();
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

        const std::uint64_t now = SDL_GetTicks();
        const float deltaTime = static_cast<float>(now - lastTicks) / 1000.0f;
        lastTicks = now;
        const float time = static_cast<float>(now) / 1000.0f;

        m_scene.root().update(deltaTime);

        reloadTimer += deltaTime;
        if (reloadTimer >= 0.5f)
        {
            reloadTimer = 0.0f;
            std::error_code error;
            const auto writeTime = std::filesystem::last_write_time(m_documentPath, error);
            if (!error && writeTime != m_documentWriteTime)
            {
                try
                {
                    loadDocument();
                    std::cout << "reloaded " << m_documentPath.string() << "\n";
                }
                catch (const std::exception& exception)
                {
                    std::cerr << "reload failed: " << exception.what() << "\n";
                    m_documentWriteTime = writeTime;
                }
            }
        }

        const auto width = static_cast<std::uint32_t>(m_window.pixelWidth());
        const auto height = static_cast<std::uint32_t>(m_window.pixelHeight());

        m_scene.layout(static_cast<float>(width), static_cast<float>(height));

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

void App::loadDocument()
{
    std::ifstream file(m_documentPath, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error(std::format("failed to open UI document '{}'", m_documentPath.string()));
    }

    std::ostringstream source;
    source << file.rdbuf();

    const doc::Document document = doc::parse(source.str(), m_documentPath.string());
    doc::CompileContext context{m_atlas};
    std::unique_ptr<ui::Node> root = m_documentCompiler.compile(document, context);
    m_scene.setRoot(std::move(root));
    wireDocument();

    std::error_code error;
    const auto writeTime = std::filesystem::last_write_time(m_documentPath, error);
    if (!error)
    {
        m_documentWriteTime = writeTime;
    }
}

void App::wireDocument()
{
    m_chipLayer = m_scene.root().findByName("chip-layer");
    m_chipCount = 0;

    if (ui::Node* button = m_scene.root().findByName("spawn-button"))
    {
        if (auto* component = button->getComponent<ui::ButtonComponent>())
        {
            component->onClick = [this] { spawnChip(); };
        }
    }

    if (ui::Node* button = m_scene.root().findByName("clear-button"))
    {
        if (auto* component = button->getComponent<ui::ButtonComponent>())
        {
            component->onClick = [this] { clearChips(); };
        }
    }
}

void App::spawnChip()
{
    if (!m_chipLayer)
    {
        return;
    }

    const int index = m_chipCount++;
    const float x = 4.0f + static_cast<float>((index * 34) % 220);
    const float y = 4.0f + static_cast<float>((index * 18) % 32);

    auto chip = std::make_unique<ui::Node>();
    chip->transform() = ui::RectTransform::point(0.0f, 0.0f, 26.0f, 14.0f)
                            .pivot(0.0f, 0.0f)
                            .position(x, y);

    const Color colors[] = {
        {0.32f, 0.72f, 0.96f, 1.0f},
        {0.30f, 0.68f, 0.45f, 1.0f},
        {0.85f, 0.50f, 0.30f, 1.0f},
        {0.65f, 0.45f, 0.90f, 1.0f},
    };
    chip->addComponent<ui::RectComponent>(colors[index % 4], 5.0f);
    m_chipLayer->addChild(std::move(chip));
}

void App::clearChips()
{
    if (!m_chipLayer)
    {
        return;
    }
    m_chipLayer->clearChildren();
    m_chipCount = 0;
}

} // namespace velo
