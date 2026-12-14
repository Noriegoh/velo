#include "ui/ShaderComponent.h"

#include "ui/Node.h"

#include <utility>

namespace velo::ui {

ShaderComponent::ShaderComponent(std::string material, float cornerRadius)
    : m_material(std::move(material))
    , m_cornerRadius(cornerRadius)
{
}

ShaderComponent& ShaderComponent::set(std::string name, ShaderValue value)
{
    for (ShaderParameter& parameter : m_parameters)
    {
        if (parameter.name == name)
        {
            parameter.value = std::move(value);
            return *this;
        }
    }

    m_parameters.push_back({std::move(name), std::move(value)});
    return *this;
}

void ShaderComponent::onAttach(Node& owner)
{
    owner.setHitTestable(true);
}

void ShaderComponent::draw(DrawList& out) const
{
    const Node* owner = node();
    if (!owner || owner->rect().width <= 0.0f || owner->rect().height <= 0.0f)
    {
        return;
    }

    out.push_back(ShaderQuad{owner->rect(), m_material, m_parameters, m_cornerRadius});
}

} // namespace velo::ui
