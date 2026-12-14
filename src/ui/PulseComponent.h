#pragma once

#include "ui/Component.h"
#include "ui/Node.h"

#include <cmath>

namespace velo::ui {

class PulseComponent : public Component {
public:
    PulseComponent(float minWidth, float maxWidth, float speed)
        : m_minWidth(minWidth)
        , m_maxWidth(maxWidth)
        , m_speed(speed)
    {
    }

    void update(float deltaTime) override
    {
        if (!node())
        {
            return;
        }
        m_time += deltaTime * m_speed;
        const float blend = 0.5f + 0.5f * std::sin(m_time);
        node()->transform().sizeDeltaX = m_minWidth + (m_maxWidth - m_minWidth) * blend;
    }

private:
    float m_minWidth = 0.0f;
    float m_maxWidth = 0.0f;
    float m_speed = 1.0f;
    float m_time = 0.0f;
};

} // namespace velo::ui
