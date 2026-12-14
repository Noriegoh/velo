#pragma once

#include "core/Color.h"
#include "ui/Geometry.h"
#include "ui/ShaderTypes.h"

#include <span>
#include <string_view>
#include <variant>
#include <vector>

namespace velo::ui {

struct Quad {
    Rect rect;
    Color color;
    float cornerRadius = 0.0f;
};

struct GlyphQuad {
    Rect rect;
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 0.0f;
    float v1 = 0.0f;
    Color color;
};

struct ShaderQuad {
    Rect rect;
    std::string_view material;
    std::span<const ShaderParameter> parameters;
    float cornerRadius = 0.0f;
};

using DrawCommand = std::variant<Quad, GlyphQuad, ShaderQuad>;
using DrawList = std::vector<DrawCommand>;

} // namespace velo::ui
