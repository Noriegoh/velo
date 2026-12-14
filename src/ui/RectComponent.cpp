#include "ui/RectComponent.h"

#include "ui/Node.h"

namespace velo::ui {

RectComponent::RectComponent(Color colorValue, float cornerRadiusValue)
    : color(colorValue)
    , cornerRadius(cornerRadiusValue)
{
}

void RectComponent::onAttach(Node& owner)
{
    owner.setHitTestable(true);
}

void RectComponent::draw(DrawList& out) const
{
    const Node* owner = node();
    if (!owner || color.a <= 0.0f || owner->rect().width <= 0.0f || owner->rect().height <= 0.0f)
    {
        return;
    }
    out.push_back(Quad{owner->rect(), color, cornerRadius});
}

} // namespace velo::ui
