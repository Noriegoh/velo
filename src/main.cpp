#include "app/App.h"

#include <charconv>
#include <format>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace {

void printUsage()
{
    std::cout
        << "Velo - GPU-native UI runtime\n"
        << "Usage: velo [options]\n"
        << "  --backend=d3d12|vulkan|d3d11|webgpu\n"
        << "  --validation\n"
        << "  --width=N --height=N\n"
        << "  --frames=N\n"
        << "  --font=path/to/font.ttf\n"
        << "  --ui=path/to/ui.vui\n";
}

int parseInt(std::string_view text, std::string_view name)
{
    int value = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size())
    {
        throw std::runtime_error(std::format("invalid {} '{}'", name, text));
    }
    return value;
}

} // namespace

int main(int argc, char** argv)
{
    try
    {
        velo::AppOptions options;
#if defined(_WIN32)
        options.backend = velo::gpu::Backend::D3D12;
#else
        options.backend = velo::gpu::Backend::Vulkan;
#endif

        for (int i = 1; i < argc; ++i)
        {
            const std::string_view arg(argv[i]);

            if (arg == "--help" || arg == "-h")
            {
                printUsage();
                return 0;
            }
            if (arg == "--validation")
            {
                options.validation = true;
                continue;
            }

            constexpr std::string_view backendPrefix = "--backend=";
            if (arg.starts_with(backendPrefix))
            {
                const std::string_view backend = arg.substr(backendPrefix.size());
                if (!velo::gpu::parseBackend(backend, options.backend))
                {
                    throw std::runtime_error(std::format("unknown backend '{}'", backend));
                }
                continue;
            }

            constexpr std::string_view widthPrefix = "--width=";
            if (arg.starts_with(widthPrefix))
            {
                options.width = parseInt(arg.substr(widthPrefix.size()), "width");
                continue;
            }

            constexpr std::string_view heightPrefix = "--height=";
            if (arg.starts_with(heightPrefix))
            {
                options.height = parseInt(arg.substr(heightPrefix.size()), "height");
                continue;
            }

            constexpr std::string_view framesPrefix = "--frames=";
            if (arg.starts_with(framesPrefix))
            {
                options.maxFrames = parseInt(arg.substr(framesPrefix.size()), "frames");
                continue;
            }

            constexpr std::string_view fontPrefix = "--font=";
            if (arg.starts_with(fontPrefix))
            {
                options.fontPath = std::string(arg.substr(fontPrefix.size()));
                continue;
            }

            constexpr std::string_view uiPrefix = "--ui=";
            if (arg.starts_with(uiPrefix))
            {
                options.documentPath = std::string(arg.substr(uiPrefix.size()));
                continue;
            }

            throw std::runtime_error(std::format("unknown argument '{}'", arg));
        }

        velo::App app(options);
        return app.run();
    }
    catch (const std::exception& error)
    {
        std::cerr << "velo: " << error.what() << '\n';
        return 1;
    }
}
