#pragma once

#include "Vec3.h"

namespace Arcspan::Math
{
    enum class PlaneSide { Negative, OnPlane, Positive };

    struct Plane
    {
        Vec3 normal{};
        float distance = 0.0f;

        [[nodiscard]] static bool TryCreate(const Vec3& normal, float distance, Plane& out) noexcept;
        [[nodiscard]] static bool TryFromPoint(const Vec3& point, const Vec3& normal, Plane& out) noexcept;
        [[nodiscard]] bool tryNormalize(Plane& out) const noexcept;
        [[nodiscard]] bool isValid() const noexcept;
        [[nodiscard]] bool trySignedDistance(const Vec3& point, float& out) const noexcept;
        [[nodiscard]] bool tryClassify(const Vec3& point, float tolerance, PlaneSide& out) const noexcept;
        [[nodiscard]] float signedDistance(const Vec3& point) const noexcept;
        [[nodiscard]] PlaneSide classify(const Vec3& point, float tolerance = 0.0f) const noexcept;
    };
}
