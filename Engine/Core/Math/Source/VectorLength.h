#pragma once

#include <cmath>
#include <limits>

namespace Arcspan::Math::Detail
{
    // Double covers the squared magnitude range of every finite float input.
    inline double InverseLength(double x, double y, double z = 0.0, double w = 0.0) noexcept
    {
        const double squared = x * x + y * y + z * z + w * w;
        return squared > 0.0 && std::isfinite(squared) ? 1.0 / std::sqrt(squared) : 0.0;
    }

    inline float NarrowFloat(double value) noexcept
    {
        constexpr double limit = std::numeric_limits<float>::max();
        if (value > limit)
            return std::numeric_limits<float>::infinity();
        if (value < -limit)
            return -std::numeric_limits<float>::infinity();
        return static_cast<float>(value);
    }
}
