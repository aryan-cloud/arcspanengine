#pragma once

#include "TransformScalar.h"

#include <algorithm>
#include <span>

namespace Arcspan::Math::Detail::Scalar
{
    struct BatchKernel
    {
    protected:
        using DoubleRow = std::array<double, 3>;

        struct TransformRows
        {
            DoubleRow r0, r1, r2, translation;
        };

        struct Rotation
        {
            double x, y, z, w, squaredLength;

            bool returnsInput() const noexcept
            {
                return !std::isfinite(squaredLength) || (x == 0.0 && y == 0.0 && z == 0.0);
            }
        };

        template<bool IsPoint>
        static ARCSPAN_MATH_INLINE_KERNEL TransformRows PrepareTransform(const Transform& transform) noexcept
        {
            const auto [r0, r1, r2] = TransformKernel::LinearRows(transform);
            const auto widen = [](const Row3& row) -> DoubleRow { return {row[0], row[1], row[2]}; };
            const auto& position = transform.position;
            const DoubleRow translation = IsPoint ? DoubleRow{position._vx, position._vy, position._vz} : DoubleRow{};
            return {widen(r0), widen(r1), widen(r2), translation};
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Apply(const TransformRows& rows, const Vec3& value) noexcept
        {
            const double x = value._vx, y = value._vy, z = value._vz;
            const auto component = [&](std::size_t i) {
                return NarrowFloat(x * rows.r0[i] + y * rows.r1[i] + z * rows.r2[i] + rows.translation[i]);
            };
            return Vec3(Vec3::Components{}, component(0), component(1), component(2));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Rotation PrepareRotation(const Quat& q) noexcept
        {
            return {q.x(), q.y(), q.z(), q.w(), QuatKernel::Dot(q, q)};
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Apply(const Rotation& rotation, const Vec3& value) noexcept
        {
            return QuatKernel::RotateWithLength(rotation.x, rotation.y, rotation.z, rotation.w,
                rotation.squaredLength, value);
        }

        static void CopyVectors(std::span<const Vec3> input, std::span<Vec3> output) noexcept
        {
            if (input.data() != output.data())
                std::copy(input.begin(), input.end(), output.begin());
        }

    public:
        template<bool IsPoint>
        static void TransformShared(const Transform& transform, std::span<const Vec3> input,
            std::span<Vec3> output) noexcept
        {
            const auto rows = PrepareTransform<IsPoint>(transform);
            for (std::size_t i = 0; i < input.size(); ++i)
                output[i] = Apply(rows, input[i]);
        }

        static void RotateShared(const Quat& q, std::span<const Vec3> input, std::span<Vec3> output) noexcept
        {
            const Rotation rotation = PrepareRotation(q);
            if (rotation.returnsInput())
                return CopyVectors(input, output);
            for (std::size_t i = 0; i < input.size(); ++i)
                output[i] = Apply(rotation, input[i]);
        }

        static void TransformPairwise(std::span<const Transform> transforms, std::span<const Vec3> input,
            std::span<Vec3> output) noexcept
        {
            for (std::size_t i = 0; i < input.size(); ++i)
                output[i] = TransformKernel::Apply<true>(transforms[i], input[i]);
        }

        static void MultiplyMatrices(std::span<const Mat4> left, std::span<const Mat4> right,
            std::span<Mat4> output) noexcept
        {
            for (std::size_t i = 0; i < output.size(); ++i)
                output[i] = Mat4Kernel::Multiply(left[i], right[i]);
        }
    };
}
