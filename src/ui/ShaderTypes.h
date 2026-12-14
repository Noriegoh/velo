#pragma once

#include "core/Color.h"
#include "core/Math.h"

#include <string>
#include <variant>

namespace velo::ui {

using ShaderValue = std::variant<float, Vec2, Vec3, Vec4, Color>;

struct ShaderParameter {
    std::string name;
    ShaderValue value;
};

} // namespace velo::ui
