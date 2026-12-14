#pragma once

#include "doc/Compiler.h"
#include "gpu/Context.h"
#include "gpu/UiRenderer.h"
#include "platform/Window.h"
#include "text/Font.h"
#include "text/GlyphAtlas.h"
#include "ui/Scene.h"

#include <filesystem>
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
    std::string documentPath = "assets/ui/demo.vui";
};

class App {
public:
    explicit App(AppOptions options);
    int run();

private:
    void loadDocument();
    void wireDocument();
    void spawnChip();
    void clearChips();

    platform::Window m_window;
    gpu::Context m_gpu;
    std::shared_ptr<text::Font> m_font;
    std::shared_ptr<text::GlyphAtlas> m_atlas;
    gpu::UiRenderer m_uiRenderer;
    ui::Scene m_scene;
    doc::Compiler m_documentCompiler;
    std::filesystem::path m_documentPath;
    std::filesystem::file_time_type m_documentWriteTime{};
    ui::Node* m_chipLayer = nullptr;
    int m_chipCount = 0;
    int m_maxFrames = 0;
};

} // namespace velo
