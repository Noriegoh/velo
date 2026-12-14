#pragma once

#include <cstdint>
#include <vector>

namespace velo::text {

struct SdfImage {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;
};

SdfImage generateSdf(const std::uint8_t* coverage, int width, int height, int padding);

} // namespace velo::text
