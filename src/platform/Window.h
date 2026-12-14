#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <string_view>

namespace velo::platform {

struct NativeWindowHandle {
    enum class Type {
        Unknown,
        Win32,
        Cocoa,
        Xlib,
        Wayland,
    };

    Type type = Type::Unknown;
    void* display = nullptr;
    void* window = nullptr;
    std::uint64_t windowId = 0;
    void* surface = nullptr;
};

class Window {
public:
    Window(std::string_view title, int width, int height, bool vulkan);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    [[nodiscard]] bool pollEvent(SDL_Event& event);
    [[nodiscard]] int pixelWidth() const;
    [[nodiscard]] int pixelHeight() const;
    [[nodiscard]] float pixelScaleX() const;
    [[nodiscard]] float pixelScaleY() const;
    [[nodiscard]] NativeWindowHandle nativeHandle() const;

private:
    SDL_Window* m_window = nullptr;
};

} // namespace velo::platform
