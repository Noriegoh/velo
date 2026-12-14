#pragma once

#include "ui/DrawList.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>

namespace velo::text {
class GlyphAtlas;
}

namespace velo::gpu {

class Context;

class UiRenderer {
public:
    UiRenderer(Context& context, const text::GlyphAtlas& atlas, std::filesystem::path shaderRoot);
    ~UiRenderer();

    UiRenderer(const UiRenderer&) = delete;
    UiRenderer& operator=(const UiRenderer&) = delete;
    UiRenderer(UiRenderer&&) = delete;
    UiRenderer& operator=(UiRenderer&&) = delete;

    void render(
        Context& context,
        std::span<const ui::DrawCommand> commands,
        std::uint32_t width,
        std::uint32_t height
    );

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace velo::gpu
