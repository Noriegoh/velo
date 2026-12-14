#include "text/Sdf.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace velo::text {

namespace {

constexpr float kInfinity = 1e20f;

void edt1d(const float* f, float* d, int n, int* v, float* z)
{
    int k = 0;
    v[0] = 0;
    z[0] = -kInfinity;
    z[1] = kInfinity;

    for (int q = 1; q < n; ++q)
    {
        const float qf = static_cast<float>(q);
        float s = ((f[q] + qf * qf) - (f[v[k]] + static_cast<float>(v[k] * v[k])))
            / (2.0f * static_cast<float>(q - v[k]));
        while (s <= z[k])
        {
            --k;
            s = ((f[q] + qf * qf) - (f[v[k]] + static_cast<float>(v[k] * v[k])))
                / (2.0f * static_cast<float>(q - v[k]));
        }
        ++k;
        v[k] = q;
        z[k] = s;
        z[k + 1] = kInfinity;
    }

    k = 0;
    for (int q = 0; q < n; ++q)
    {
        while (z[k + 1] < static_cast<float>(q))
        {
            ++k;
        }
        const float diff = static_cast<float>(q - v[k]);
        d[q] = diff * diff + f[v[k]];
    }
}

void edt2d(std::vector<float>& grid, int width, int height)
{
    const int maxDimension = std::max(width, height);
    std::vector<float> f(static_cast<std::size_t>(maxDimension));
    std::vector<float> d(static_cast<std::size_t>(maxDimension));
    std::vector<float> z(static_cast<std::size_t>(maxDimension) + 1);
    std::vector<int> v(static_cast<std::size_t>(maxDimension));

    for (int x = 0; x < width; ++x)
    {
        for (int y = 0; y < height; ++y)
        {
            f[y] = grid[static_cast<std::size_t>(y) * width + x];
        }
        edt1d(f.data(), d.data(), height, v.data(), z.data());
        for (int y = 0; y < height; ++y)
        {
            grid[static_cast<std::size_t>(y) * width + x] = d[y];
        }
    }

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            f[x] = grid[static_cast<std::size_t>(y) * width + x];
        }
        edt1d(f.data(), d.data(), width, v.data(), z.data());
        for (int x = 0; x < width; ++x)
        {
            grid[static_cast<std::size_t>(y) * width + x] = d[x];
        }
    }
}

} // namespace

SdfImage generateSdf(const std::uint8_t* coverage, int width, int height, int padding)
{
    padding = std::max(padding, 1);

    const int outputWidth = width + 2 * padding;
    const int outputHeight = height + 2 * padding;
    const std::size_t pixelCount = static_cast<std::size_t>(outputWidth) * outputHeight;

    std::vector<float> distanceToInside(pixelCount, kInfinity);
    std::vector<float> distanceToOutside(pixelCount, kInfinity);
    std::vector<std::uint8_t> inside(pixelCount, 0);

    bool hasInside = false;
    for (int y = 0; y < outputHeight; ++y)
    {
        for (int x = 0; x < outputWidth; ++x)
        {
            bool isInside = false;
            if (x >= padding && x < padding + width && y >= padding && y < padding + height)
            {
                isInside = coverage[static_cast<std::size_t>(y - padding) * width + (x - padding)] >= 128;
            }

            const std::size_t index = static_cast<std::size_t>(y) * outputWidth + x;
            inside[index] = isInside ? 1 : 0;
            if (isInside)
            {
                distanceToInside[index] = 0.0f;
                hasInside = true;
            }
            else
            {
                distanceToOutside[index] = 0.0f;
            }
        }
    }

    edt2d(distanceToInside, outputWidth, outputHeight);
    edt2d(distanceToOutside, outputWidth, outputHeight);

    SdfImage result;
    result.width = outputWidth;
    result.height = outputHeight;
    result.pixels.resize(pixelCount);

    for (std::size_t index = 0; index < pixelCount; ++index)
    {
        float signedDistance = 0.0f;
        if (!hasInside)
        {
            signedDistance = -static_cast<float>(padding);
        }
        else if (inside[index])
        {
            signedDistance = std::sqrt(distanceToOutside[index]);
        }
        else
        {
            signedDistance = -std::sqrt(distanceToInside[index]);
        }

        const float normalized = 0.5f + 0.5f * (signedDistance / static_cast<float>(padding));
        result.pixels[index] = static_cast<std::uint8_t>(std::clamp(normalized, 0.0f, 1.0f) * 255.0f + 0.5f);
    }

    return result;
}

} // namespace velo::text
