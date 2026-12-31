#pragma once

#include "Transform.h"

#include <span>

namespace Arcspan::Math::Batch
{
    // Sizes must match. Empty batches and exact input/output aliasing are valid.
    // A size mismatch or partial overlap returns false before writing output.
    [[nodiscard]] bool TransformPoints(const Transform& transform, std::span<const Vec3> input,
        std::span<Vec3> output) noexcept;
    [[nodiscard]] bool TransformVectors(const Transform& transform, std::span<const Vec3> input,
        std::span<Vec3> output) noexcept;
    [[nodiscard]] bool TransformDirections(const Transform& transform, std::span<const Vec3> input,
        std::span<Vec3> output) noexcept;
    [[nodiscard]] bool RotateVectors(const Quat& rotation, std::span<const Vec3> input,
        std::span<Vec3> output) noexcept;

    // Transform storage must be disjoint from output. Points may alias output exactly.
    [[nodiscard]] bool TransformPoints(std::span<const Transform> transforms, std::span<const Vec3> input,
        std::span<Vec3> output) noexcept;

    // Each result is left[i] * right[i]. Output may alias either operand exactly.
    [[nodiscard]] bool MultiplyMatrices(std::span<const Mat4> left, std::span<const Mat4> right,
        std::span<Mat4> output) noexcept;
}
