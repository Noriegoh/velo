#pragma once

#include <slang-rhi.h>

namespace velo::gpu {

// Internal context state shared by the GPU module's translation units.
struct ContextImpl {
    ::rhi::ComPtr<::rhi::IDevice> device;
    ::rhi::ComPtr<::rhi::ICommandQueue> queue;
    ::rhi::ComPtr<::rhi::ISurface> surface;
    ::rhi::ComPtr<::rhi::ITexture> image;
    ::rhi::ComPtr<::rhi::ICommandEncoder> encoder;
};

} // namespace velo::gpu
