#pragma once

#include "doc/Element.h"
#include "text/GlyphAtlas.h"
#include "ui/Node.h"

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace velo::doc {

struct CompileContext {
    std::shared_ptr<text::GlyphAtlas> atlas;
};

class Compiler {
public:
    using NodeFactory = std::function<std::unique_ptr<ui::Node>(const Element&, CompileContext&)>;
    using ComponentFactory = std::function<void(ui::Node&, const Element&, CompileContext&)>;

    Compiler();

    void registerElement(std::string name, NodeFactory factory);
    void registerComponent(std::string name, ComponentFactory factory);

    [[nodiscard]] std::unique_ptr<ui::Node> compile(const Document& document, CompileContext context) const;

private:
    std::unique_ptr<ui::Node> compileElement(const Element& element, CompileContext& context) const;

    std::unordered_map<std::string, NodeFactory> m_elements;
    std::unordered_map<std::string, ComponentFactory> m_components;
};

} // namespace velo::doc
