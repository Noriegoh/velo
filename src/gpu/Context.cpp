#include "gpu/Context.h"
#include "gpu/ContextImpl.h"

#include <slang-rhi.h>

#include <format>
#include <stdexcept>
#include <string_view>

namespace velo::gpu {

namespace srhi = ::rhi;

namespace {

void check(srhi::Result result, std::string_view what)
{
    if (SLANG_FAILED(result))
    {
        throw std::runtime_error(
            std::format("{} failed (0x{:08x})", what, static_cast<std::uint32_t>(result))
        );
    }
}

srhi::DeviceType toDeviceType(Backend backend)
{
    switch (backend)
    {
    case Backend::D3D12:
        return srhi::DeviceType::D3D12;
    case Backend::Vulkan:
        return srhi::DeviceType::Vulkan;
    case Backend::D3D11:
        return srhi::DeviceType::D3D11;
    case Backend::WebGPU:
        return srhi::DeviceType::WGPU;
    }
    return srhi::DeviceType::Default;
}

srhi::WindowHandle toWindowHandle(const platform::NativeWindowHandle& native)
{
    using Type = platform::NativeWindowHandle::Type;

    switch (native.type)
    {
    case Type::Win32:
        if (!native.window)
        {
            throw std::runtime_error("SDL did not provide a Win32 HWND");
        }
        return srhi::WindowHandle::fromHwnd(native.window);
    case Type::Cocoa:
        if (!native.window)
        {
            throw std::runtime_error("SDL did not provide a Cocoa NSWindow");
        }
        return srhi::WindowHandle::fromNSWindow(native.window);
    case Type::Xlib:
        if (!native.display || native.windowId == 0)
        {
            throw std::runtime_error("SDL did not provide an X11 display/window");
        }
        return srhi::WindowHandle::fromXlibWindow(native.display, static_cast<std::uint32_t>(native.windowId));
    case Type::Wayland:
        if (!native.display || !native.surface)
        {
            throw std::runtime_error("SDL did not provide a Wayland display/surface");
        }
        return srhi::WindowHandle::fromWaylandSurface(native.display, native.surface);
    case Type::Unknown:
        break;
    }

    throw std::runtime_error("unsupported native window handle for slang-rhi");
}

} // namespace

Context::Context(
    Backend backend,
    const platform::NativeWindowHandle& window,
    std::uint32_t width,
    std::uint32_t height,
    bool validation
)
    : m_impl(std::make_unique<ContextImpl>())
{
    srhi::DeviceDesc deviceDesc;
    deviceDesc.deviceType = toDeviceType(backend);
    deviceDesc.enableValidation = validation;

    const srhi::Feature requiredFeatures[] = {srhi::Feature::Surface, srhi::Feature::Rasterization};
    deviceDesc.requiredFeatures = requiredFeatures;
    deviceDesc.requiredFeatureCount = 2;

    check(srhi::getRHI()->createDevice(deviceDesc, m_impl->device.writeRef()), "createDevice");
    check(m_impl->device->getQueue(srhi::QueueType::Graphics, m_impl->queue.writeRef()), "getQueue");
    check(m_impl->device->createSurface(toWindowHandle(window), m_impl->surface.writeRef()), "createSurface");

    resize(width, height);
}

Context::~Context()
{
    if (m_impl && m_impl->queue)
    {
        m_impl->queue->waitOnHost();
    }
}

void Context::resize(std::uint32_t width, std::uint32_t height)
{
    if (!m_impl->surface)
    {
        return;
    }

    if (m_impl->queue)
    {
        check(m_impl->queue->waitOnHost(), "waitOnHost");
    }

    if (width == 0 || height == 0)
    {
        check(m_impl->surface->unconfigure(), "unconfigure surface");
        return;
    }

    srhi::SurfaceConfig config;
    config.width = width;
    config.height = height;
    config.vsync = true;
    check(m_impl->surface->configure(config), "configure surface");
}

bool Context::beginFrame()
{
    if (!m_impl->surface->getConfig())
    {
        return false;
    }

    m_impl->image.setNull();
    const srhi::Result acquireResult = m_impl->surface->acquireNextImage(m_impl->image.writeRef());
    if (SLANG_FAILED(acquireResult) || !m_impl->image)
    {
        return false;
    }

    check(m_impl->queue->createCommandEncoder(m_impl->encoder.writeRef()), "createCommandEncoder");
    return true;
}

void Context::clear(Color color)
{
    if (!m_impl->image || !m_impl->encoder)
    {
        throw std::runtime_error("clear() called outside a frame");
    }

    srhi::RenderPassColorAttachment colorAttachment;
    colorAttachment.view = m_impl->image->getDefaultView();
    colorAttachment.loadOp = srhi::LoadOp::Clear;
    colorAttachment.clearValue[0] = color.r;
    colorAttachment.clearValue[1] = color.g;
    colorAttachment.clearValue[2] = color.b;
    colorAttachment.clearValue[3] = color.a;

    srhi::RenderPassDesc renderPass;
    renderPass.colorAttachments = &colorAttachment;
    renderPass.colorAttachmentCount = 1;

    srhi::IRenderPassEncoder* encoder = m_impl->encoder->beginRenderPass(renderPass);
    if (!encoder)
    {
        throw std::runtime_error("beginRenderPass failed");
    }
    encoder->end();
}

void Context::endFrame()
{
    srhi::ComPtr<srhi::ICommandBuffer> commandBuffer;
    check(m_impl->encoder->finish(commandBuffer.writeRef()), "finish command encoder");
    check(m_impl->queue->submit(commandBuffer), "submit command buffer");
    check(m_impl->surface->present(), "present surface");

    m_impl->encoder.setNull();
    m_impl->image.setNull();
}

std::string_view toString(Backend backend)
{
    switch (backend)
    {
    case Backend::D3D12:
        return "d3d12";
    case Backend::Vulkan:
        return "vulkan";
    case Backend::D3D11:
        return "d3d11";
    case Backend::WebGPU:
        return "webgpu";
    }
    return "unknown";
}

bool parseBackend(std::string_view text, Backend& outBackend)
{
    if (text == "d3d12")
    {
        outBackend = Backend::D3D12;
        return true;
    }
    if (text == "vulkan")
    {
        outBackend = Backend::Vulkan;
        return true;
    }
    if (text == "d3d11")
    {
        outBackend = Backend::D3D11;
        return true;
    }
    if (text == "webgpu")
    {
        outBackend = Backend::WebGPU;
        return true;
    }
    return false;
}

} // namespace velo::gpu
