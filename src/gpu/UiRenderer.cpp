#include "gpu/UiRenderer.h"

#include "gpu/Context.h"
#include "gpu/ContextImpl.h"
#include "text/GlyphAtlas.h"

#include <slang-rhi.h>
#include <slang-rhi/shader-cursor.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace velo::gpu {

namespace srhi = ::rhi;

namespace {

constexpr const char* kUiShaderSource = R"SLANG(
Texture2D<float4> atlas : register(t0);
SamplerState atlasSampler : register(s0);

struct VertexInput
{
    float2 position : POSITION;
    float2 local : TEXCOORD0;
    float2 halfSize : TEXCOORD1;
    float radius : TEXCOORD2;
    float2 uv : TEXCOORD3;
    float mode : TEXCOORD4;
    float4 color : COLOR;
};

struct VertexOutput
{
    float4 position : SV_Position;
    float2 local : TEXCOORD0;
    float2 halfSize : TEXCOORD1;
    float radius : TEXCOORD2;
    float2 uv : TEXCOORD3;
    float mode : TEXCOORD4;
    float4 color : COLOR;
};

[shader("vertex")]
VertexOutput vertexMain(VertexInput input)
{
    VertexOutput output;
    output.position = float4(input.position, 0.0, 1.0);
    output.local = input.local;
    output.halfSize = input.halfSize;
    output.radius = input.radius;
    output.uv = input.uv;
    output.mode = input.mode;
    output.color = input.color;
    return output;
}

float roundedBoxSdf(float2 p, float2 halfSize, float radius)
{
    float2 q = abs(p) - halfSize + radius;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - radius;
}

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target
{
    float mask = atlas.Sample(atlasSampler, input.uv).r;
    if (input.mode > 0.5)
    {
        return float4(input.color.rgb, input.color.a * mask);
    }

    float d = roundedBoxSdf(input.local, input.halfSize, input.radius);
    float antiAlias = max(fwidth(d), 0.0001);
    float alpha = 1.0 - smoothstep(-antiAlias, antiAlias, d);
    return float4(input.color.rgb, input.color.a * alpha);
}
)SLANG";

struct UiVertex {
    float position[2];
    float local[2];
    float halfSize[2];
    float radius;
    float uv[2];
    float mode;
    float color[4];
};

void checkResult(srhi::Result result, std::string_view what)
{
    if (SLANG_FAILED(result))
    {
        throw std::runtime_error(
            std::format("{} failed (0x{:08x})", what, static_cast<std::uint32_t>(result))
        );
    }
}

std::string diagnosticsToString(slang::IBlob* diagnostics)
{
    if (!diagnostics)
    {
        return {};
    }
    const char* text = static_cast<const char*>(diagnostics->getBufferPointer());
    return std::string(text, diagnostics->getBufferSize());
}

srhi::ComPtr<srhi::IShaderProgram> compileProgram(
    srhi::IDevice* device,
    std::string_view source,
    std::string_view moduleName,
    std::string_view modulePath,
    std::initializer_list<const char*> entryPointNames
)
{
    const std::string sourceString(source);
    const std::string moduleNameString(moduleName);
    const std::string modulePathString(modulePath);

    srhi::ComPtr<slang::IBlob> diagnostics;
    auto session = device->getSlangSession();
    srhi::ComPtr<slang::IModule> module;
    module.attach(
        session->loadModuleFromSourceString(
            moduleNameString.c_str(),
            modulePathString.c_str(),
            sourceString.c_str(),
            diagnostics.writeRef()
        )
    );
    if (!module)
    {
        throw std::runtime_error(
            std::format("failed to load Slang module '{}':\n{}", moduleName, diagnosticsToString(diagnostics))
        );
    }

    std::vector<srhi::ComPtr<slang::IEntryPoint>> entryPointObjects;
    std::vector<slang::IComponentType*> entryPointComponents;
    entryPointObjects.reserve(entryPointNames.size());
    entryPointComponents.reserve(entryPointNames.size());

    for (const char* entryPointName : entryPointNames)
    {
        srhi::ComPtr<slang::IEntryPoint> entryPoint;
        checkResult(
            module->findEntryPointByName(entryPointName, entryPoint.writeRef()),
            std::format("findEntryPointByName({})", entryPointName)
        );
        entryPointComponents.push_back(entryPoint.get());
        entryPointObjects.push_back(std::move(entryPoint));
    }

    srhi::ShaderProgramDesc programDesc;
    programDesc.linkingStyle = srhi::LinkingStyle::SingleProgram;
    programDesc.slangGlobalScope = module;
    programDesc.slangEntryPoints = entryPointComponents.data();
    programDesc.slangEntryPointCount = static_cast<std::uint32_t>(entryPointComponents.size());

    srhi::ComPtr<srhi::IShaderProgram> program;
    checkResult(
        device->createShaderProgram(programDesc, program.writeRef(), diagnostics.writeRef()),
        std::format("createShaderProgram({})", moduleName)
    );
    if (!program)
    {
        throw std::runtime_error(
            std::format("failed to create shader program '{}':\n{}", moduleName, diagnosticsToString(diagnostics))
        );
    }
    return program;
}

srhi::ComPtr<srhi::IRenderPipeline> createUiPipeline(
    srhi::IDevice* device,
    srhi::IShaderProgram* program,
    srhi::IInputLayout* inputLayout,
    srhi::Format targetFormat
)
{
    srhi::ColorTargetDesc colorTarget;
    colorTarget.format = targetFormat;
    colorTarget.enableBlend = true;
    colorTarget.color.srcFactor = srhi::BlendFactor::SrcAlpha;
    colorTarget.color.dstFactor = srhi::BlendFactor::InvSrcAlpha;
    colorTarget.color.op = srhi::BlendOp::Add;
    colorTarget.alpha.srcFactor = srhi::BlendFactor::One;
    colorTarget.alpha.dstFactor = srhi::BlendFactor::InvSrcAlpha;
    colorTarget.alpha.op = srhi::BlendOp::Add;

    srhi::RenderPipelineDesc pipelineDesc;
    pipelineDesc.program = program;
    pipelineDesc.inputLayout = inputLayout;
    pipelineDesc.targets = &colorTarget;
    pipelineDesc.targetCount = 1;
    pipelineDesc.depthStencil.depthTestEnable = false;
    pipelineDesc.depthStencil.depthWriteEnable = false;
    pipelineDesc.rasterizer.cullMode = srhi::CullMode::None;

    srhi::ComPtr<srhi::IRenderPipeline> pipeline;
    checkResult(device->createRenderPipeline(pipelineDesc, pipeline.writeRef()), "createRenderPipeline(UI)");
    return pipeline;
}

} // namespace

struct UiRenderer::Impl {
    struct Material {
        srhi::ComPtr<srhi::IShaderProgram> program;
        srhi::ComPtr<srhi::IRenderPipeline> pipeline;
    };

    srhi::ComPtr<srhi::IDevice> device;
    srhi::ComPtr<srhi::IShaderProgram> program;
    srhi::ComPtr<srhi::IInputLayout> inputLayout;
    srhi::ComPtr<srhi::IRenderPipeline> pipeline;
    srhi::ComPtr<srhi::IBuffer> vertexBuffer;
    srhi::ComPtr<srhi::ITexture> atlasTexture;
    srhi::ComPtr<srhi::ISampler> atlasSampler;
    srhi::Format targetFormat = srhi::Format::Undefined;
    std::filesystem::path shaderRoot;
    std::unordered_map<std::string, Material> materials;
    std::size_t vertexCapacity = 0;

    void initialize(
        srhi::IDevice* inDevice,
        srhi::Format inTargetFormat,
        const text::GlyphAtlas& atlas,
        std::filesystem::path inShaderRoot
    );
    Material& getMaterial(std::string_view name);
    void ensureCapacity(srhi::ICommandQueue* queue, std::size_t vertexCount);
    void render(
        srhi::ICommandEncoder* encoder,
        srhi::ICommandQueue* queue,
        srhi::ITexture* image,
        std::span<const ui::DrawCommand> commands,
        std::uint32_t width,
        std::uint32_t height
    );
};

void UiRenderer::Impl::initialize(
    srhi::IDevice* inDevice,
    srhi::Format inTargetFormat,
    const text::GlyphAtlas& atlas,
    std::filesystem::path inShaderRoot
)
{
    device = inDevice;
    targetFormat = inTargetFormat;
    shaderRoot = std::move(inShaderRoot);

    program = compileProgram(device, kUiShaderSource, "velo-ui", "ui.slang", {"vertexMain", "fragmentMain"});

    srhi::VertexStreamDesc vertexStreams[] = {
        {sizeof(UiVertex), srhi::InputSlotClass::PerVertex, 0},
    };
    srhi::InputElementDesc inputElements[] = {
        {"POSITION", 0, srhi::Format::RG32Float, offsetof(UiVertex, position), 0},
        {"TEXCOORD", 0, srhi::Format::RG32Float, offsetof(UiVertex, local), 0},
        {"TEXCOORD", 1, srhi::Format::RG32Float, offsetof(UiVertex, halfSize), 0},
        {"TEXCOORD", 2, srhi::Format::R32Float, offsetof(UiVertex, radius), 0},
        {"TEXCOORD", 3, srhi::Format::RG32Float, offsetof(UiVertex, uv), 0},
        {"TEXCOORD", 4, srhi::Format::R32Float, offsetof(UiVertex, mode), 0},
        {"COLOR", 0, srhi::Format::RGBA32Float, offsetof(UiVertex, color), 0},
    };
    srhi::InputLayoutDesc inputLayoutDesc;
    inputLayoutDesc.inputElements = inputElements;
    inputLayoutDesc.inputElementCount = static_cast<std::uint32_t>(std::size(inputElements));
    inputLayoutDesc.vertexStreams = vertexStreams;
    inputLayoutDesc.vertexStreamCount = static_cast<std::uint32_t>(std::size(vertexStreams));
    checkResult(device->createInputLayout(inputLayoutDesc, inputLayout.writeRef()), "createInputLayout(UI)");

    pipeline = createUiPipeline(device, program, inputLayout, targetFormat);

    srhi::TextureDesc textureDesc;
    textureDesc.size = {
        static_cast<std::uint32_t>(atlas.width()),
        static_cast<std::uint32_t>(atlas.height()),
        1,
    };
    textureDesc.format = srhi::Format::R8Unorm;
    textureDesc.usage = srhi::TextureUsage::ShaderResource;
    textureDesc.defaultState = srhi::ResourceState::ShaderResource;
    textureDesc.label = "Velo glyph atlas";
    const srhi::SubresourceData initData = {
        atlas.pixels().data(),
        static_cast<srhi::Size>(atlas.width()),
        0,
    };
    checkResult(
        device->createTexture(textureDesc, &initData, atlasTexture.writeRef()),
        "createTexture(glyph atlas)"
    );

    srhi::SamplerDesc samplerDesc;
    samplerDesc.minFilter = srhi::TextureFilteringMode::Linear;
    samplerDesc.magFilter = srhi::TextureFilteringMode::Linear;
    samplerDesc.mipFilter = srhi::TextureFilteringMode::Linear;
    samplerDesc.addressU = srhi::TextureAddressingMode::ClampToEdge;
    samplerDesc.addressV = srhi::TextureAddressingMode::ClampToEdge;
    samplerDesc.addressW = srhi::TextureAddressingMode::ClampToEdge;
    checkResult(device->createSampler(samplerDesc, atlasSampler.writeRef()), "createSampler(glyph atlas)");

    ensureCapacity(nullptr, 4096);
}

UiRenderer::Impl::Material& UiRenderer::Impl::getMaterial(std::string_view name)
{
    std::string key(name);
    const auto existing = materials.find(key);
    if (existing != materials.end())
    {
        return existing->second;
    }

    const std::filesystem::path path = shaderRoot / (key + ".slang");
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error(std::format("shader material '{}' not found at '{}'", name, path.string()));
    }

    std::ostringstream source;
    source << file.rdbuf();

    Material material;
    material.program = compileProgram(
        device,
        source.str(),
        key,
        path.string(),
        {"vertexMain", "fragmentMain"}
    );
    material.pipeline = createUiPipeline(device, material.program, inputLayout, targetFormat);

    const auto [inserted, added] = materials.emplace(key, std::move(material));
    (void)added;
    return inserted->second;
}

void UiRenderer::Impl::ensureCapacity(srhi::ICommandQueue* queue, std::size_t vertexCount)
{
    if (vertexCount <= vertexCapacity)
    {
        return;
    }

    const std::size_t newCapacity = std::max(vertexCount, std::max<std::size_t>(vertexCapacity * 2, 4096));
    if (queue)
    {
        checkResult(queue->waitOnHost(), "waitOnHost");
    }

    srhi::BufferDesc bufferDesc;
    bufferDesc.size = newCapacity * sizeof(UiVertex);
    bufferDesc.usage = srhi::BufferUsage::VertexBuffer | srhi::BufferUsage::CopyDestination;
    bufferDesc.defaultState = srhi::ResourceState::VertexBuffer;
    bufferDesc.label = "Velo UI vertices";
    checkResult(device->createBuffer(bufferDesc, nullptr, vertexBuffer.writeRef()), "createBuffer(UI vertices)");
    vertexCapacity = newCapacity;
}

void UiRenderer::Impl::render(
    srhi::ICommandEncoder* encoder,
    srhi::ICommandQueue* queue,
    srhi::ITexture* image,
    std::span<const ui::DrawCommand> commands,
    std::uint32_t width,
    std::uint32_t height
)
{
    if (width == 0 || height == 0 || commands.empty())
    {
        return;
    }

    std::vector<UiVertex> vertices;
    vertices.reserve(commands.size() * 6);

    const float widthF = static_cast<float>(width);
    const float heightF = static_cast<float>(height);

    struct DrawItem {
        std::string_view material;
        std::span<const ui::ShaderParameter> parameters;
        std::uint32_t startVertex = 0;
        std::uint32_t vertexCount = 0;
    };
    std::vector<DrawItem> drawItems;
    drawItems.reserve(commands.size());

    const auto appendQuad = [&](
                                const ui::Rect& rect,
                                Color color,
                                float cornerRadius,
                                float u0,
                                float v0,
                                float u1,
                                float v1,
                                float mode
                            ) {
        if (rect.width <= 0.0f || rect.height <= 0.0f)
        {
            return;
        }

        const float x0 = rect.x;
        const float y0 = rect.y;
        const float x1 = rect.right();
        const float y1 = rect.bottom();
        const float halfWidth = rect.width * 0.5f;
        const float halfHeight = rect.height * 0.5f;
        const float radius = std::clamp(cornerRadius, 0.0f, std::min(halfWidth, halfHeight));

        const float ndcX0 = x0 / widthF * 2.0f - 1.0f;
        const float ndcX1 = x1 / widthF * 2.0f - 1.0f;
        const float ndcY0 = 1.0f - y0 / heightF * 2.0f;
        const float ndcY1 = 1.0f - y1 / heightF * 2.0f;

        const float colorValues[4] = {color.r, color.g, color.b, color.a};
        const auto vertex = [&](float px, float py, float lx, float ly, float u, float v) {
            return UiVertex{
                {px, py},
                {lx, ly},
                {halfWidth, halfHeight},
                radius,
                {u, v},
                mode,
                {colorValues[0], colorValues[1], colorValues[2], colorValues[3]},
            };
        };

        vertices.push_back(vertex(ndcX0, ndcY0, -halfWidth, -halfHeight, u0, v0));
        vertices.push_back(vertex(ndcX1, ndcY0, halfWidth, -halfHeight, u1, v0));
        vertices.push_back(vertex(ndcX1, ndcY1, halfWidth, halfHeight, u1, v1));

        vertices.push_back(vertex(ndcX0, ndcY0, -halfWidth, -halfHeight, u0, v0));
        vertices.push_back(vertex(ndcX1, ndcY1, halfWidth, halfHeight, u1, v1));
        vertices.push_back(vertex(ndcX0, ndcY1, -halfWidth, halfHeight, u0, v1));
    };

    for (const ui::DrawCommand& command : commands)
    {
        const std::uint32_t startVertex = static_cast<std::uint32_t>(vertices.size());
        std::string_view material;
        std::span<const ui::ShaderParameter> parameters;

        if (const auto* quad = std::get_if<ui::Quad>(&command))
        {
            appendQuad(quad->rect, quad->color, quad->cornerRadius, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        else if (const auto* glyph = std::get_if<ui::GlyphQuad>(&command))
        {
            appendQuad(glyph->rect, glyph->color, 0.0f, glyph->u0, glyph->v0, glyph->u1, glyph->v1, 1.0f);
        }
        else if (const auto* shader = std::get_if<ui::ShaderQuad>(&command))
        {
            appendQuad(
                shader->rect,
                Color{1.0f, 1.0f, 1.0f, 1.0f},
                shader->cornerRadius,
                0.0f,
                0.0f,
                0.0f,
                0.0f,
                0.0f
            );
            material = shader->material;
            parameters = shader->parameters;
        }

        const std::uint32_t vertexCount = static_cast<std::uint32_t>(vertices.size()) - startVertex;
        if (vertexCount > 0)
        {
            drawItems.push_back({material, parameters, startVertex, vertexCount});
        }
    }

    if (vertices.empty())
    {
        return;
    }

    // Compile every referenced material before opening the render pass.
    for (const DrawItem& item : drawItems)
    {
        if (!item.material.empty())
        {
            getMaterial(item.material);
        }
    }

    ensureCapacity(queue, vertices.size());
    checkResult(
        encoder->uploadBufferData(
            vertexBuffer,
            0,
            vertices.size() * sizeof(UiVertex),
            vertices.data()
        ),
        "uploadBufferData(UI vertices)"
    );

    srhi::RenderPassColorAttachment colorAttachment;
    colorAttachment.view = image->getDefaultView();
    colorAttachment.loadOp = srhi::LoadOp::Load;

    srhi::RenderPassDesc renderPass;
    renderPass.colorAttachments = &colorAttachment;
    renderPass.colorAttachmentCount = 1;

    srhi::IRenderPassEncoder* passEncoder = encoder->beginRenderPass(renderPass);
    if (!passEncoder)
    {
        throw std::runtime_error("beginRenderPass(UI) failed");
    }

    srhi::RenderState renderState;
    renderState.viewports[0] = srhi::Viewport::fromSize(widthF, heightF);
    renderState.viewportCount = 1;
    renderState.scissorRects[0] = srhi::ScissorRect::fromSize(width, height);
    renderState.scissorRectCount = 1;
    renderState.vertexBuffers[0].buffer = vertexBuffer;
    renderState.vertexBufferCount = 1;

    bool renderStateSet = false;
    for (const DrawItem& item : drawItems)
    {
        srhi::IRenderPipeline* itemPipeline = pipeline;
        if (!item.material.empty())
        {
            itemPipeline = getMaterial(item.material).pipeline;
        }

        srhi::ShaderCursor cursor(passEncoder->bindPipeline(itemPipeline));

        srhi::ShaderCursor atlasCursor = cursor.getField("atlas");
        if (atlasCursor.isValid())
        {
            checkResult(atlasCursor.setBinding(atlasTexture), "bind glyph atlas");
        }

        srhi::ShaderCursor samplerCursor = cursor.getField("atlasSampler");
        if (samplerCursor.isValid())
        {
            checkResult(samplerCursor.setBinding(atlasSampler), "bind glyph sampler");
        }

        for (const ui::ShaderParameter& parameter : item.parameters)
        {
            srhi::ShaderCursor parameterCursor = cursor.getField(parameter.name.c_str());
            if (!parameterCursor.isValid())
            {
                throw std::runtime_error(
                    std::format(
                        "shader parameter '{}' not found in material '{}'",
                        parameter.name,
                        item.material
                    )
                );
            }

            std::visit(
                [&](const auto& value) {
                    checkResult(
                        parameterCursor.setData(value),
                        std::format("set shader parameter '{}'", parameter.name)
                    );
                },
                parameter.value
            );
        }

        if (!renderStateSet)
        {
            passEncoder->setRenderState(renderState);
            renderStateSet = true;
        }

        srhi::DrawArguments drawArguments;
        drawArguments.vertexCount = item.vertexCount;
        drawArguments.startVertexLocation = item.startVertex;
        passEncoder->draw(drawArguments);
    }

    passEncoder->end();
}

UiRenderer::UiRenderer(Context& context, const text::GlyphAtlas& atlas, std::filesystem::path shaderRoot)
    : m_impl(std::make_unique<Impl>())
{
    ContextImpl& contextImpl = *context.m_impl;
    m_impl->initialize(
        contextImpl.device,
        contextImpl.surface->getInfo().preferredFormat,
        atlas,
        std::move(shaderRoot)
    );
}

UiRenderer::~UiRenderer() = default;

void UiRenderer::render(
    Context& context,
    std::span<const ui::DrawCommand> commands,
    std::uint32_t width,
    std::uint32_t height
)
{
    ContextImpl& contextImpl = *context.m_impl;
    m_impl->render(contextImpl.encoder, contextImpl.queue, contextImpl.image, commands, width, height);
}

} // namespace velo::gpu
