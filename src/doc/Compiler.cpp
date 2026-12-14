#include "doc/Compiler.h"

#include "ui/ButtonComponent.h"
#include "ui/Geometry.h"
#include "ui/PulseComponent.h"
#include "ui/RectComponent.h"
#include "ui/ShaderComponent.h"
#include "ui/TextComponent.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace velo::doc {

namespace {

struct Insets {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
};

std::string_view trim(std::string_view text)
{
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0)
    {
        text.remove_prefix(1);
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0)
    {
        text.remove_suffix(1);
    }
    return text;
}

std::string_view attributeValue(
    const Element& element,
    std::string_view name,
    std::string_view fallback = {}
)
{
    if (const Attribute* attribute = element.findAttribute(name))
    {
        return attribute->value;
    }
    return fallback;
}

const Attribute& requireAttribute(const Element& element, std::string_view name)
{
    const Attribute* attribute = element.findAttribute(name);
    if (!attribute)
    {
        throw std::runtime_error(
            std::format("line {}: <{}> requires attribute '{}'", element.line, element.name, name)
        );
    }
    return *attribute;
}

float parseFloat(std::string_view text)
{
    const std::string_view trimmed = trim(text);
    float value = 0.0f;
    const auto parsed = std::from_chars(trimmed.data(), trimmed.data() + trimmed.size(), value);
    if (parsed.ec != std::errc{} || parsed.ptr != trimmed.data() + trimmed.size())
    {
        throw std::runtime_error(std::format("invalid number '{}'", text));
    }
    return value;
}

std::vector<float> parseFloatList(std::string_view text)
{
    std::vector<float> values;
    std::size_t index = 0;
    while (index < text.size())
    {
        while (index < text.size()
               && (std::isspace(static_cast<unsigned char>(text[index])) != 0 || text[index] == ','))
        {
            ++index;
        }

        const std::size_t start = index;
        while (index < text.size()
               && std::isspace(static_cast<unsigned char>(text[index])) == 0 && text[index] != ',')
        {
            ++index;
        }

        if (start < index)
        {
            values.push_back(parseFloat(text.substr(start, index - start)));
        }
    }
    return values;
}

int hexDigit(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F')
    {
        return c - 'A' + 10;
    }
    return -1;
}

Color parseColor(std::string_view text)
{
    if (text == "transparent")
    {
        return {0.0f, 0.0f, 0.0f, 0.0f};
    }
    if (text == "white")
    {
        return {1.0f, 1.0f, 1.0f, 1.0f};
    }
    if (text == "black")
    {
        return {0.0f, 0.0f, 0.0f, 1.0f};
    }
    if (!text.starts_with("#"))
    {
        throw std::runtime_error(std::format("invalid color '{}'", text));
    }

    const std::string_view hex = text.substr(1);
    if (hex.size() != 3 && hex.size() != 4 && hex.size() != 6 && hex.size() != 8)
    {
        throw std::runtime_error(std::format("invalid color '{}'", text));
    }

    int components[4] = {0, 0, 0, 255};
    if (hex.size() <= 4)
    {
        for (std::size_t i = 0; i < hex.size(); ++i)
        {
            const int digit = hexDigit(hex[i]);
            if (digit < 0)
            {
                throw std::runtime_error(std::format("invalid color '{}'", text));
            }
            components[i] = digit * 17;
        }
    }
    else
    {
        for (std::size_t i = 0; i < hex.size() / 2; ++i)
        {
            const int high = hexDigit(hex[i * 2]);
            const int low = hexDigit(hex[i * 2 + 1]);
            if (high < 0 || low < 0)
            {
                throw std::runtime_error(std::format("invalid color '{}'", text));
            }
            components[i] = high * 16 + low;
        }
    }

    return {
        static_cast<float>(components[0]) / 255.0f,
        static_cast<float>(components[1]) / 255.0f,
        static_cast<float>(components[2]) / 255.0f,
        static_cast<float>(components[3]) / 255.0f,
    };
}

ui::Anchors parseAnchor(std::string_view text)
{
    using ui::Anchors;
    if (text == "center")
    {
        return Anchors::point(0.5f, 0.5f);
    }
    if (text == "top-left")
    {
        return Anchors::point(0.0f, 0.0f);
    }
    if (text == "top")
    {
        return Anchors::point(0.5f, 0.0f);
    }
    if (text == "top-right")
    {
        return Anchors::point(1.0f, 0.0f);
    }
    if (text == "left")
    {
        return Anchors::point(0.0f, 0.5f);
    }
    if (text == "right")
    {
        return Anchors::point(1.0f, 0.5f);
    }
    if (text == "bottom-left")
    {
        return Anchors::point(0.0f, 1.0f);
    }
    if (text == "bottom")
    {
        return Anchors::point(0.5f, 1.0f);
    }
    if (text == "bottom-right")
    {
        return Anchors::point(1.0f, 1.0f);
    }
    if (text == "stretch")
    {
        return Anchors::stretch();
    }
    if (text == "horizontal-stretch")
    {
        return Anchors::horizontalStretch(0.5f);
    }
    if (text == "vertical-stretch")
    {
        return Anchors::verticalStretch(0.5f);
    }
    if (text == "top-stretch")
    {
        return Anchors::horizontalStretch(0.0f);
    }
    if (text == "bottom-stretch")
    {
        return Anchors::horizontalStretch(1.0f);
    }
    if (text == "left-stretch")
    {
        return Anchors::verticalStretch(0.0f);
    }
    if (text == "right-stretch")
    {
        return Anchors::verticalStretch(1.0f);
    }
    throw std::runtime_error(std::format("unknown anchor '{}'", text));
}

Insets parseInsets(const Element& element)
{
    Insets insets;
    if (const Attribute* margin = element.findAttribute("margin"))
    {
        const std::vector<float> values = parseFloatList(margin->value);
        if (values.size() == 1)
        {
            insets = {values[0], values[0], values[0], values[0]};
        }
        else if (values.size() == 2)
        {
            insets = {values[0], values[1], values[0], values[1]};
        }
        else if (values.size() == 4)
        {
            insets = {values[0], values[1], values[2], values[3]};
        }
        else
        {
            throw std::runtime_error("margin expects 1, 2, or 4 numbers");
        }
    }

    if (const Attribute* marginX = element.findAttribute("margin-x"))
    {
        const float value = parseFloat(marginX->value);
        insets.left = value;
        insets.right = value;
    }
    if (const Attribute* marginY = element.findAttribute("margin-y"))
    {
        const float value = parseFloat(marginY->value);
        insets.top = value;
        insets.bottom = value;
    }
    if (const Attribute* value = element.findAttribute("margin-left"))
    {
        insets.left = parseFloat(value->value);
    }
    if (const Attribute* value = element.findAttribute("margin-top"))
    {
        insets.top = parseFloat(value->value);
    }
    if (const Attribute* value = element.findAttribute("margin-right"))
    {
        insets.right = parseFloat(value->value);
    }
    if (const Attribute* value = element.findAttribute("margin-bottom"))
    {
        insets.bottom = parseFloat(value->value);
    }
    return insets;
}

ui::RectTransform parseTransform(const Element& element, ui::RectTransform transform)
{
    if (const Attribute* anchor = element.findAttribute("anchor"))
    {
        transform.anchors = parseAnchor(anchor->value);
    }

    const Insets insets = parseInsets(element);

    float explicitWidth = -1.0f;
    float explicitHeight = -1.0f;
    if (const Attribute* size = element.findAttribute("size"))
    {
        const std::vector<float> values = parseFloatList(size->value);
        if (values.size() != 2)
        {
            throw std::runtime_error("size expects two numbers");
        }
        explicitWidth = values[0];
        explicitHeight = values[1];
    }
    if (const Attribute* width = element.findAttribute("width"))
    {
        explicitWidth = parseFloat(width->value);
    }
    if (const Attribute* height = element.findAttribute("height"))
    {
        explicitHeight = parseFloat(height->value);
    }

    if (const Attribute* pivot = element.findAttribute("pivot"))
    {
        const std::vector<float> values = parseFloatList(pivot->value);
        if (values.size() != 2)
        {
            throw std::runtime_error("pivot expects two numbers");
        }
        transform.pivotX = values[0];
        transform.pivotY = values[1];
    }

    // Stretched axes derive their position from the parent size, so they
    // require a centered pivot for the margin math to stay exact.
    if (transform.anchors.minX != transform.anchors.maxX)
    {
        transform.pivotX = 0.5f;
    }
    if (transform.anchors.minY != transform.anchors.maxY)
    {
        transform.pivotY = 0.5f;
    }

    const auto resolveAxis = [](
                                 float min,
                                 float max,
                                 float marginMin,
                                 float marginMax,
                                 float explicitSize,
                                 float pivot
                             ) {
        if (min != max)
        {
            return std::pair<float, float>{-(marginMin + marginMax), 0.5f * (marginMin - marginMax)};
        }

        const float size = explicitSize >= 0.0f ? explicitSize : 0.0f;
        float position = 0.0f;
        if (min == 0.0f)
        {
            position = marginMin + pivot * size;
        }
        else if (min == 1.0f)
        {
            position = -(marginMax + (1.0f - pivot) * size);
        }
        return std::pair<float, float>{size, position};
    };

    const auto [sizeX, positionX] = resolveAxis(
        transform.anchors.minX,
        transform.anchors.maxX,
        insets.left,
        insets.right,
        explicitWidth,
        transform.pivotX
    );
    const auto [sizeY, positionY] = resolveAxis(
        transform.anchors.minY,
        transform.anchors.maxY,
        insets.top,
        insets.bottom,
        explicitHeight,
        transform.pivotY
    );

    transform.sizeDeltaX = sizeX;
    transform.sizeDeltaY = sizeY;
    transform.anchoredPositionX = positionX;
    transform.anchoredPositionY = positionY;

    if (const Attribute* position = element.findAttribute("position"))
    {
        const std::vector<float> values = parseFloatList(position->value);
        if (values.size() != 2)
        {
            throw std::runtime_error("position expects two numbers");
        }
        transform.anchoredPositionX = values[0];
        transform.anchoredPositionY = values[1];
    }
    if (const Attribute* offset = element.findAttribute("offset"))
    {
        const std::vector<float> values = parseFloatList(offset->value);
        if (values.size() != 2)
        {
            throw std::runtime_error("offset expects two numbers");
        }
        transform.anchoredPositionX += values[0];
        transform.anchoredPositionY += values[1];
    }
    if (const Attribute* offsetX = element.findAttribute("offset-x"))
    {
        transform.anchoredPositionX += parseFloat(offsetX->value);
    }
    if (const Attribute* offsetY = element.findAttribute("offset-y"))
    {
        transform.anchoredPositionY += parseFloat(offsetY->value);
    }

    return transform;
}

void applyCommonAttributes(ui::Node& node, const Element& element)
{
    node.transform() = parseTransform(element, node.transform());

    if (const Attribute* name = element.findAttribute("name"))
    {
        node.setName(name->value);
    }
    if (const Attribute* visible = element.findAttribute("visible"))
    {
        node.setVisible(visible->value != "false" && visible->value != "0");
    }
    if (const Attribute* hitTestable = element.findAttribute("hit-testable"))
    {
        node.setHitTestable(hitTestable->value != "false" && hitTestable->value != "0");
    }
}

ui::ShaderValue parseShaderValue(std::string_view text)
{
    if (text.starts_with("#") || text == "white" || text == "black" || text == "transparent")
    {
        return parseColor(text);
    }

    const std::vector<float> values = parseFloatList(text);
    switch (values.size())
    {
    case 1:
        return values[0];
    case 2:
        return Vec2{values[0], values[1]};
    case 3:
        return Vec3{values[0], values[1], values[2]};
    case 4:
        return Vec4{values[0], values[1], values[2], values[3]};
    default:
        throw std::runtime_error(std::format("shader parameter '{}' is not a scalar, vector, or color", text));
    }
}

} // namespace

Compiler::Compiler()
{
    registerElement("Canvas", [](const Element&, CompileContext&) {
        return std::make_unique<ui::Node>(ui::RectTransform::stretch());
    });

    registerElement("Node", [](const Element&, CompileContext&) {
        return std::make_unique<ui::Node>();
    });

    registerElement("Panel", [](const Element& element, CompileContext&) {
        auto node = std::make_unique<ui::Node>();
        node->addComponent<ui::RectComponent>(
            parseColor(attributeValue(element, "color", "#00000000")),
            parseFloat(attributeValue(element, "radius", "0"))
        );
        return node;
    });

    registerElement("Text", [](const Element& element, CompileContext& context) {
        auto node = std::make_unique<ui::Node>();
        std::string content(trim(element.text));
        if (content.empty())
        {
            content = attributeValue(element, "text", "");
        }
        node->addComponent<ui::TextComponent>(
            context.atlas,
            std::move(content),
            parseFloat(attributeValue(element, "font-size", "16")),
            parseColor(attributeValue(element, "color", "#ffffffff"))
        );
        return node;
    });

    registerElement("Button", [](const Element& element, CompileContext& context) {
        auto node = std::make_unique<ui::Node>();
        node->addComponent<ui::RectComponent>(
            parseColor(attributeValue(element, "color", "#2d6cdf")),
            parseFloat(attributeValue(element, "radius", "10"))
        );
        node->addComponent<ui::ButtonComponent>(
            parseColor(attributeValue(element, "hover-color", "#417fff")),
            parseColor(attributeValue(element, "pressed-color", "#1d4ea8"))
        );

        const float fontSize = parseFloat(attributeValue(element, "font-size", "16"));
        auto label = std::make_unique<ui::Node>();
        ui::RectTransform textTransform;
        textTransform.anchors = {0.0f, 0.5f, 1.0f, 0.5f};
        textTransform.sizeDeltaX = -24.0f;
        textTransform.sizeDeltaY = fontSize * 1.35f;
        label->transform() = textTransform;
        label->setHitTestable(false);
        label->addComponent<ui::TextComponent>(
            context.atlas,
            std::string(trim(element.text)),
            fontSize,
            parseColor(attributeValue(element, "text-color", "#ffffffff"))
        );
        node->addChild(std::move(label));
        return node;
    });

    registerComponent("Shader", [](ui::Node& node, const Element& element, CompileContext&) {
        const Attribute& material = requireAttribute(element, "material");
        auto& shader = node.addComponent<ui::ShaderComponent>(
            material.value,
            parseFloat(attributeValue(element, "radius", "0"))
        );

        for (const Attribute& attribute : element.attributes)
        {
            if (attribute.name == "material" || attribute.name == "radius")
            {
                continue;
            }
            shader.set(attribute.name, parseShaderValue(attribute.value));
        }
    });

    registerComponent("Pulse", [](ui::Node& node, const Element& element, CompileContext&) {
        node.addComponent<ui::PulseComponent>(
            parseFloat(attributeValue(element, "min", "0")),
            parseFloat(attributeValue(element, "max", "0")),
            parseFloat(attributeValue(element, "speed", "1"))
        );
    });
}

void Compiler::registerElement(std::string name, NodeFactory factory)
{
    m_elements.insert_or_assign(std::move(name), std::move(factory));
}

void Compiler::registerComponent(std::string name, ComponentFactory factory)
{
    m_components.insert_or_assign(std::move(name), std::move(factory));
}

std::unique_ptr<ui::Node> Compiler::compile(const Document& document, CompileContext context) const
{
    auto root = std::make_unique<ui::Node>(ui::RectTransform::stretch());
    for (const Element& element : document.roots)
    {
        root->addChild(compileElement(element, context));
    }
    return root;
}

std::unique_ptr<ui::Node> Compiler::compileElement(const Element& element, CompileContext& context) const
{
    const auto factory = m_elements.find(element.name);
    if (factory == m_elements.end())
    {
        throw std::runtime_error(std::format("line {}: unknown element <{}>", element.line, element.name));
    }

    std::unique_ptr<ui::Node> node = factory->second(element, context);
    if (!node)
    {
        throw std::runtime_error(std::format("line {}: <{}> produced no node", element.line, element.name));
    }

    applyCommonAttributes(*node, element);

    for (const Element& child : element.children)
    {
        const auto component = m_components.find(child.name);
        if (component != m_components.end())
        {
            component->second(*node, child, context);
        }
    }

    for (const Element& child : element.children)
    {
        if (!m_components.contains(child.name))
        {
            node->addChild(compileElement(child, context));
        }
    }

    return node;
}

} // namespace velo::doc
