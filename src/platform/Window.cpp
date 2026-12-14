#include "platform/Window.h"

#include <format>
#include <stdexcept>
#include <string>

namespace velo::platform {

Window::Window(std::string_view title, int width, int height, bool vulkan)
{
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
    {
        throw std::runtime_error(std::format("SDL_InitSubSystem(SDL_INIT_VIDEO) failed: {}", SDL_GetError()));
    }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (vulkan)
    {
        flags |= SDL_WINDOW_VULKAN;
    }

    const std::string titleString(title);
    m_window = SDL_CreateWindow(titleString.c_str(), width, height, flags);
    if (!m_window)
    {
        const std::string error = SDL_GetError();
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        throw std::runtime_error(std::format("SDL_CreateWindow failed: {}", error));
    }
}

Window::~Window()
{
    if (m_window)
    {
        SDL_DestroyWindow(m_window);
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool Window::pollEvent(SDL_Event& event)
{
    return SDL_PollEvent(&event);
}

int Window::pixelWidth() const
{
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(m_window, &width, &height);
    return width;
}

int Window::pixelHeight() const
{
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(m_window, &width, &height);
    return height;
}

float Window::pixelScaleX() const
{
    int logicalWidth = 0;
    int logicalHeight = 0;
    SDL_GetWindowSize(m_window, &logicalWidth, &logicalHeight);
    return logicalWidth > 0 ? static_cast<float>(pixelWidth()) / static_cast<float>(logicalWidth) : 1.0f;
}

float Window::pixelScaleY() const
{
    int logicalWidth = 0;
    int logicalHeight = 0;
    SDL_GetWindowSize(m_window, &logicalWidth, &logicalHeight);
    return logicalHeight > 0 ? static_cast<float>(pixelHeight()) / static_cast<float>(logicalHeight) : 1.0f;
}

NativeWindowHandle Window::nativeHandle() const
{
    NativeWindowHandle handle;
    const SDL_PropertiesID properties = SDL_GetWindowProperties(m_window);

#if defined(SDL_PLATFORM_WIN32)
    handle.type = NativeWindowHandle::Type::Win32;
    handle.window = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#elif defined(SDL_PLATFORM_MACOS)
    handle.type = NativeWindowHandle::Type::Cocoa;
    handle.window = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
#elif defined(SDL_PLATFORM_LINUX)
    handle.display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
    if (handle.display)
    {
        handle.type = NativeWindowHandle::Type::Xlib;
        handle.windowId = static_cast<std::uint64_t>(
            SDL_GetNumberProperty(properties, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0)
        );
    }
    else
    {
        handle.display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
        handle.surface = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
        if (handle.display && handle.surface)
        {
            handle.type = NativeWindowHandle::Type::Wayland;
        }
    }
#endif

    return handle;
}

} // namespace velo::platform
