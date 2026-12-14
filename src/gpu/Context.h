#pragma once

#include "core/Color.h"
#include "platform/Window.h"

#include <cstdint>
#include <memory>
#include <string_view>

namespace velo::gpu {

class UiRenderer;
struct ContextImpl;

enum class Backend {
    D3D12,
    Vulkan,
    D3D11,
    WebGPU,
};

[[nodiscard]] std::string_view toString(Backend backend);
[[nodiscard]] bool parseBackend(std::string_view text, Backend& outBackend);

class Context {
public:
    Context(
        Backend backend,
        const platform::NativeWindowHandle& window,
        std::uint32_t width,
        std::uint32_t height,
        bool validation
    );
    ~Context();

    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;
    Context(Context&&) = delete;
    Context& operator=(Context&&) = delete;

    void resize(std::uint32_t width, std::uint32_t height);
    [[nodiscard]] bool beginFrame();
    void clear(Color color);
    void endFrame();

private:
    friend class UiRenderer;

    std::unique_ptr<ContextImpl> m_impl;
};

} // namespace velo::gpu
