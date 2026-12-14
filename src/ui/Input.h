#pragma once

#include <cstdint>

namespace velo::ui {

enum class PointerButton : std::uint8_t {
    Left = 1,
    Middle = 2,
    Right = 3,
};

struct PointerEvent {
    float x = 0.0f;
    float y = 0.0f;
    std::uint8_t button = 0;
};

} // namespace velo::ui
