#pragma once

#include "Quat.h"

namespace Arcspan::Math
{
    struct alignas(16) Transform final
    {
        Vec3 position{};
        Quat rotation{};
        Vec3 scale{1.0f, 1.0f, 1.0f};

        Transform() noexcept = default;
        explicit Transform(Identity_enum) noexcept {}
        explicit Transform(const Vec3& position) noexcept : position(position) {}
        Transform(const Vec3& position, const Quat& rotation, const Vec3& scale) noexcept
            : position(position), rotation(rotation), scale(scale) {}

        [[nodiscard]] Mat4 toMatrix() const noexcept;
        [[nodiscard]] Vec3 transformPoint(const Vec3& point) const noexcept;
        [[nodiscard]] Vec3 transformVector(const Vec3& vector) const noexcept;
        [[nodiscard]] Vec3 transformDirection(const Vec3& direction) const noexcept;

        // Checked operations preserve the output on failure and permit aliasing.
        [[nodiscard]] bool tryTransformNormal(const Vec3& normal, Vec3& out) const noexcept;
        [[nodiscard]] bool tryInverseMatrix(Mat4& out) const noexcept;
        [[nodiscard]] bool tryInverseTransformPoint(const Vec3& point, Vec3& out) const noexcept;
        [[nodiscard]] bool tryInverseTransformVector(const Vec3& vector, Vec3& out) const noexcept;
        [[nodiscard]] static bool tryFromMatrix(const Mat4& matrix, Transform& out) noexcept;

        [[nodiscard]] bool isFinite() const noexcept;
        [[nodiscard]] bool isIdentity(float epsilon = MATH_TOLERANCE) const noexcept;
        [[nodiscard]] bool isEqual(const Transform& rhs, float epsilon = MATH_TOLERANCE) const noexcept;

        // Composes full matrices in application order, preserving any shear.
        [[nodiscard]] static Mat4 Compose(const Transform& local, const Transform& parent) noexcept;
        // Finite t is clamped to [0, 1]. Non-finite t selects start.
        [[nodiscard]] static Transform Interpolate(const Transform& start, const Transform& end, float t) noexcept;
    };
}
