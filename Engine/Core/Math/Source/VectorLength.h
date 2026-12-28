#pragma once

#include <cmath>

namespace Arcspan::Math::Detail
{
    // Double covers the squared magnitude range of every finite float input.
    inline double InverseLength(double x, double y, double z, double w = 0.0) noexcept
    {
        const double squared = x * x + y * y + z * z + w * w;
        return squared > 0.0 && std::isfinite(squared) ? 1.0 / std::sqrt(squared) : 0.0;
    }
}
