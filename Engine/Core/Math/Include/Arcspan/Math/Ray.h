#pragma once

#include "Vec3.h"

namespace Arcspan::Math
{
    struct Ray
    {
        Vec3 origin{};
        Vec3 direction{0, 0, 1};

        [[nodiscard]] static bool TryCreate(const Vec3& origin, const Vec3& direction, Ray& out) noexcept;
        [[nodiscard]] bool isValid() const noexcept;
        [[nodiscard]] bool tryPoint(float distance, Vec3& out) const noexcept;
    };
}
