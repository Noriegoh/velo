#pragma once

#include "ui/Component.h"
#include "ui/ShaderTypes.h"

#include <span>
#include <string>
#include <vector>

namespace velo::ui {

class ShaderComponent : public Component {
public:
    explicit ShaderComponent(std::string material);

    void draw(DrawList& out) const override;

    ShaderComponent& set(std::string name, ShaderValue value);

    [[nodiscard]] const std::string& material() const { return m_material; }
    [[nodiscard]] std::span<const ShaderParameter> parameters() const { return m_parameters; }

private:
    std::string m_material;
    std::vector<ShaderParameter> m_parameters;
};

} // namespace velo::ui
