#pragma once

#include "gpu/Context.h"
#include "gpu/UiRenderer.h"
#include "platform/Window.h"
#include "text/Font.h"
#include "text/GlyphAtlas.h"
#include "ui/Scene.h"

#include <memory>
#include <string>

namespace velo {

struct AppOptions {
    gpu::Backend backend = gpu::Backend::Vulkan;
    bool validation = false;
    int width = 1280;
    int height = 720;
    int maxFrames = 0;
    std::string fontPath = "assets/fonts/Roboto-Variable.ttf";
};

class App {
public:
    explicit App(AppOptions options);
    int run();

private:
    void buildDemoScene();

    platform::Window m_window;
    gpu::Context m_gpu;
    std::shared_ptr<text::Font> m_font;
    std::shared_ptr<text::GlyphAtlas> m_atlas;
    gpu::UiRenderer m_uiRenderer;
    ui::Scene m_scene;
    ui::Node* m_pulse = nullptr;
    int m_maxFrames = 0;
};

} // namespace velo
