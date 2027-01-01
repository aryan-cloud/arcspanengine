#pragma once

#include "Arcspan/Math/Transform.h"
#include "Mat4Scalar.h"
#include "QuatScalar.h"

namespace Arcspan::Math::Detail::Scalar
{
    struct TransformKernel
    {
        friend struct BatchKernel;

    private:
        static ARCSPAN_MATH_INLINE_KERNEL Row3 ScaleRow(const Row3& row, float scale) noexcept
        {
            return {row[0] * scale, row[1] * scale, row[2] * scale};
        }

        static ARCSPAN_MATH_INLINE_KERNEL RotationRows LinearRows(const Transform& transform) noexcept
        {
            const auto [r0, r1, r2] = QuatKernel::ToRotationRows(transform.rotation);
            return {ScaleRow(r0, transform.scale._vx), ScaleRow(r1, transform.scale._vy),
                ScaleRow(r2, transform.scale._vz)};
        }

    public:
        static ARCSPAN_MATH_INLINE_KERNEL Mat4 ToMatrix(const Transform& transform) noexcept
        {
            const auto [r0, r1, r2] = LinearRows(transform);
            return std::bit_cast<Mat4>(std::array<float, 16>{
                r0[0], r0[1], r0[2], 0.0f,
                r1[0], r1[1], r1[2], 0.0f,
                r2[0], r2[1], r2[2], 0.0f,
                transform.position._vx, transform.position._vy, transform.position._vz, 1.0f
            });
        }

        template<bool IsPoint>
        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Apply(const Transform& transform, const Vec3& value) noexcept
        {
            const auto [r0, r1, r2] = LinearRows(transform);
            const double x = value._vx, y = value._vy, z = value._vz;
            const auto& position = transform.position;
            // Both coefficient rounds happen before the double products.
            // The vector path retains the original final addition of +0.
            return Vec3(Vec3::Components{},
                NarrowFloat(x * r0[0] + y * r1[0] + z * r2[0] + (IsPoint ? position._vx : 0.0)),
                NarrowFloat(x * r0[1] + y * r1[1] + z * r2[1] + (IsPoint ? position._vy : 0.0)),
                NarrowFloat(x * r0[2] + y * r1[2] + z * r2[2] + (IsPoint ? position._vz : 0.0)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Mat4 Compose(const Transform& local, const Transform& parent) noexcept
        {
            return Mat4Kernel::Multiply(ToMatrix(local), ToMatrix(parent));
        }
    };
}
