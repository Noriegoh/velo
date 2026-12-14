#include "doc/Compiler.h"
#include "doc/Parser.h"
#include "text/Font.h"
#include "text/GlyphAtlas.h"
#include "ui/ButtonComponent.h"
#include "ui/PulseComponent.h"
#include "ui/RectComponent.h"
#include "ui/Scene.h"
#include "ui/ShaderComponent.h"
#include "ui/TextComponent.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <variant>

namespace {

void require(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

std::string_view documentSource()
{
    return R"VUI(
<!-- a demo document -->
<Canvas name="root">
  <Panel anchor="stretch" margin="8" color="#102030" radius="12">
    <Text anchor="top-stretch" height="30" font-size="20" color="#ffffff">Hello &amp; world</Text>
    <Shader material="gradient" radius="12" tint="#ff8000" amount="0.5" direction="1 2" />
  </Panel>
</Canvas>
)VUI";
}

} // namespace

int main()
{
    using namespace velo;

    try
    {
        const doc::Document document = doc::parse(documentSource(), "demo.vui");
        require(document.roots.size() == 1, "expected one root element");

        const doc::Element& canvas = document.roots[0];
        require(canvas.name == "Canvas", "root should be Canvas");
        require(canvas.line == 3, "root line number mismatch");
        require(canvas.findAttribute("name") != nullptr, "Canvas should keep its name attribute");
        require(canvas.children.size() == 1, "Canvas should have one child");

        const doc::Element& panel = canvas.children[0];
        require(panel.name == "Panel", "child should be Panel");
        require(panel.children.size() == 2, "Panel should have two children");

        const doc::Element& textElement = panel.children[0];
        require(textElement.name == "Text", "first child should be Text");
        require(textElement.text == "Hello & world", "entities should be decoded");

        const doc::Element& shaderElement = panel.children[1];
        require(shaderElement.name == "Shader", "second child should be Shader");
        require(shaderElement.findAttribute("material") != nullptr, "Shader should have a material");

        const std::filesystem::path fontPath =
            std::filesystem::path(VELO_ASSET_DIR) / "fonts" / "Roboto-Variable.ttf";
        auto font = std::make_shared<text::Font>(fontPath);
        auto atlas = std::make_shared<text::GlyphAtlas>(font, 32.0f);

        doc::Compiler compiler;
        doc::CompileContext context{atlas};
        std::unique_ptr<ui::Node> root = compiler.compile(document, context);
        require(root->children().size() == 1, "compiled root should contain Canvas");

        ui::Node& compiledCanvas = *root->children()[0];
        require(compiledCanvas.children().size() == 1, "compiled Canvas should contain Panel");
        ui::Node& compiledPanel = *compiledCanvas.children()[0];
        require(compiledPanel.getComponent<ui::RectComponent>() != nullptr, "Panel should have RectComponent");
        require(compiledPanel.getComponent<ui::ShaderComponent>() != nullptr, "Panel should have ShaderComponent");
        require(compiledPanel.children().size() == 1, "Panel should have one node child");

        const ui::ShaderComponent* shader = compiledPanel.getComponent<ui::ShaderComponent>();
        require(shader->material() == "gradient", "shader material mismatch");
        require(shader->parameters().size() == 3, "shader should have three parameters");

        bool sawTint = false;
        bool sawAmount = false;
        bool sawDirection = false;
        for (const ui::ShaderParameter& parameter : shader->parameters())
        {
            if (parameter.name == "tint")
            {
                sawTint = std::holds_alternative<Color>(parameter.value);
            }
            else if (parameter.name == "amount")
            {
                sawAmount = std::holds_alternative<float>(parameter.value);
            }
            else if (parameter.name == "direction")
            {
                sawDirection = std::holds_alternative<Vec2>(parameter.value);
            }
        }
        require(sawTint && sawAmount && sawDirection, "shader parameter types mismatch");

        ui::Node& textNode = *compiledPanel.children()[0];
        const ui::TextComponent* textComponent = textNode.getComponent<ui::TextComponent>();
        require(textComponent != nullptr, "Text should have TextComponent");
        require(textComponent->text() == "Hello & world", "compiled text mismatch");

        ui::Scene scene;
        scene.setRoot(std::move(root));
        scene.layout(800.0f, 600.0f);
        const ui::DrawList drawList = scene.buildDrawList();

        bool sawQuad = false;
        bool sawGlyph = false;
        bool sawShader = false;
        for (const ui::DrawCommand& command : drawList)
        {
            sawQuad = sawQuad || std::holds_alternative<ui::Quad>(command);
            sawGlyph = sawGlyph || std::holds_alternative<ui::GlyphQuad>(command);
            sawShader = sawShader || std::holds_alternative<ui::ShaderQuad>(command);
        }
        require(sawQuad, "draw list should contain a solid quad");
        require(sawGlyph, "draw list should contain glyphs");
        require(sawShader, "draw list should contain a shader quad");

        std::ifstream demoFile(std::filesystem::path(VELO_ASSET_DIR) / "ui" / "demo.vui");
        require(static_cast<bool>(demoFile), "demo.vui should be readable");
        std::ostringstream demoSource;
        demoSource << demoFile.rdbuf();

        const doc::Document demoDocument = doc::parse(demoSource.str(), "demo.vui");
        std::unique_ptr<ui::Node> demoRoot = compiler.compile(demoDocument, context);
        ui::Scene demoScene;
        demoScene.setRoot(std::move(demoRoot));
        demoScene.layout(1280.0f, 720.0f);

        ui::Node* spawnButton = demoScene.root().findByName("spawn-button");
        require(spawnButton != nullptr, "demo should contain spawn-button");
        auto* spawnComponent = spawnButton->getComponent<ui::ButtonComponent>();
        require(spawnComponent != nullptr, "spawn-button should have ButtonComponent");

        int demoClicks = 0;
        spawnComponent->onClick = [&demoClicks] { ++demoClicks; };
        const float centerX = spawnButton->rect().x + spawnButton->rect().width * 0.5f;
        const float centerY = spawnButton->rect().y + spawnButton->rect().height * 0.5f;
        demoScene.pointerMove(centerX, centerY);
        demoScene.pointerDown(centerX, centerY, 1);
        demoScene.pointerUp(centerX, centerY, 1);
        require(demoClicks == 1, "document button should receive a click");

        require(demoScene.root().findByName("chip-layer") != nullptr, "demo should contain chip-layer");
        ui::Node* accent = demoScene.root().findByName("accent");
        require(accent != nullptr, "demo should contain accent");
        require(accent->getComponent<ui::PulseComponent>() != nullptr, "accent should have PulseComponent");

        const doc::Document invalid = doc::parse("<Missing/>", "invalid.vui");
        bool threw = false;
        try
        {
            [[maybe_unused]] auto ignored = compiler.compile(invalid, context);
        }
        catch (const std::exception&)
        {
            threw = true;
        }
        require(threw, "unknown elements should fail to compile");
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }

    std::puts("document tests passed");
    return 0;
}
