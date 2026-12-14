#pragma once

#include "ui/Component.h"
#include "ui/ShaderTypes.h"

#include <span>
#include <string>
#include <vector>

namespace velo::ui {

class ShaderComponent : public Component {
public:
    explicit ShaderComponent(std::string material, float cornerRadius = 0.0f);

    void onAttach(Node& node) override;
    void draw(DrawList& out) const override;

    ShaderComponent& set(std::string name, ShaderValue value);

    [[nodiscard]] const std::string& material() const { return m_material; }
    [[nodiscard]] std::span<const ShaderParameter> parameters() const { return m_parameters; }

private:
    std::string m_material;
    std::vector<ShaderParameter> m_parameters;
    float m_cornerRadius = 0.0f;
};

} // namespace velo::ui
