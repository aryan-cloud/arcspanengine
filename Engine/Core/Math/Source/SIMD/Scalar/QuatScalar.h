#pragma once

#include "../Mat4Representation.h"
#include "../QuaternionRepresentation.h"
#include "../../VectorLength.h"

#include <array>

namespace Arcspan::Math::Detail
{
    inline Quat QuatFromDouble(double x, double y, double z, double w) noexcept
    {
        return Quat(NarrowFloat(x), NarrowFloat(y), NarrowFloat(z), NarrowFloat(w));
    }

    inline double RotatedOverflowMidpoint() noexcept
    {
        constexpr float limit = std::numeric_limits<float>::max();
        // Use the exact binary32 midpoint so MSVC can inline the comparison.
        if constexpr (limit == 0x1.fffffep127f && std::numeric_limits<float>::digits == 24)
            return 0x1.ffffffp127;
        constexpr int halfUlpExponent = std::numeric_limits<float>::max_exponent
            - std::numeric_limits<float>::digits - 1;
        return limit + std::ldexp(1.0, halfUlpExponent);
    }

    ARCSPAN_MATH_INLINE_KERNEL float NarrowRotatedComponent(double value) noexcept
    {
        constexpr float limit = std::numeric_limits<float>::max();
        const double magnitude = std::abs(value);
        if (magnitude > limit)
        {
            // The half ULP above FLT_MAX still rounds to FLT_MAX below the midpoint.
            if (magnitude < RotatedOverflowMidpoint())
                return value < 0.0 ? -limit : limit;
        }
        return NarrowFloat(value);
    }
}

namespace Arcspan::Math::Detail::Scalar
{
    using Row3 = std::array<float, 3>;

    struct RotationRows
    {
        Row3 r0, r1, r2;
    };

    struct QuatKernel
    {
        friend struct BatchKernel;

        static ARCSPAN_MATH_INLINE_KERNEL double Dot(const Quat& a, const Quat& b) noexcept
        {
            return static_cast<double>(a.x()) * b.x() + static_cast<double>(a.y()) * b.y() +
                static_cast<double>(a.z()) * b.z() + static_cast<double>(a.w()) * b.w();
        }

        static ARCSPAN_MATH_INLINE_KERNEL Quat Multiply(const Quat& a, const Quat& b) noexcept
        {
            // Hamilton(b, a) matches a.toMatrix() * b.toMatrix().
            const double ax = a.x(), ay = a.y(), az = a.z(), aw = a.w();
            const double bx = b.x(), by = b.y(), bz = b.z(), bw = b.w();
            const double x = bw * ax + bx * aw + by * az - bz * ay;
            const double y = bw * ay - bx * az + by * aw + bz * ax;
            const double z = bw * az + bx * ay - by * ax + bz * aw;
            const double w = bw * aw - bx * ax - by * ay - bz * az;
            return Quat(NarrowFloat(x), NarrowFloat(y), NarrowFloat(z), NarrowFloat(w));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Quat Normalize(const Quat& q) noexcept
        {
            const double scale = InverseLength(q.x(), q.y(), q.z(), q.w());
            if (scale == 0.0)
                return Quat();
            // Finite normalized components cannot overflow when narrowed to float.
            return Quat(static_cast<float>(q.x() * scale), static_cast<float>(q.y() * scale),
                static_cast<float>(q.z() * scale), static_cast<float>(q.w() * scale));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Rotate(const Quat& q, const Vec3& v) noexcept
        {
            const double squaredLength = Dot(q, q);
            if (!std::isfinite(squaredLength) || (q.x() == 0.0f && q.y() == 0.0f && q.z() == 0.0f))
                return v;
            return RotateWithLength(q.x(), q.y(), q.z(), q.w(), squaredLength, v);
        }

    private:
        static ARCSPAN_MATH_INLINE_KERNEL Vec3 RotateWithLength(double x, double y, double z, double w,
            double squaredLength, const Vec3& v) noexcept
        {
            const double vx = v._vx, vy = v._vy, vz = v._vz;
            const double tx = 2.0 * (y * vz - z * vy);
            const double ty = 2.0 * (z * vx - x * vz);
            const double tz = 2.0 * (x * vy - y * vx);
            return Vec3(Vec3::Components{}, NarrowRotatedComponent(vx + (w * tx + (y * tz - z * ty)) / squaredLength),
                NarrowRotatedComponent(vy + (w * ty + (z * tx - x * tz)) / squaredLength),
                NarrowRotatedComponent(vz + (w * tz + (x * ty - y * tx)) / squaredLength));
        }

        static ARCSPAN_MATH_INLINE_KERNEL RotationRows ScaledRows(const Quat& q, double scale) noexcept
        {
            const double x = q.x() * scale, y = q.y() * scale, z = q.z() * scale, w = q.w() * scale;
            const double xx = x * x, yy = y * y, zz = z * z;
            const double xy = x * y, xz = x * z, yz = y * z;
            const double wx = w * x, wy = w * y, wz = w * z;
            return {
                {static_cast<float>(1.0 - 2.0 * (yy + zz)), static_cast<float>(2.0 * (xy + wz)), static_cast<float>(2.0 * (xz - wy))},
                {static_cast<float>(2.0 * (xy - wz)), static_cast<float>(1.0 - 2.0 * (xx + zz)), static_cast<float>(2.0 * (yz + wx))},
                {static_cast<float>(2.0 * (xz + wy)), static_cast<float>(2.0 * (yz - wx)), static_cast<float>(1.0 - 2.0 * (xx + yy))}
            };
        }

    public:
        static ARCSPAN_MATH_INLINE_KERNEL RotationRows ToRotationRows(const Quat& q) noexcept
        {
            const double scale = InverseLength(q.x(), q.y(), q.z(), q.w());
            if (scale == 0.0)
                return {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
            return ScaledRows(q, scale);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Mat4 ToMatrix(const Quat& q) noexcept
        {
            const double scale = InverseLength(q.x(), q.y(), q.z(), q.w());
            // Keep the identity return separate so the rotation rows stay in
            // registers on the common path through matrix conversion.
            if (scale == 0.0)
                return Mat4(Identity);
            const auto [r0, r1, r2] = ScaledRows(q, scale);
            return std::bit_cast<Mat4>(std::array<float, 16>{
                r0[0], r0[1], r0[2], 0.0f,
                r1[0], r1[1], r1[2], 0.0f,
                r2[0], r2[1], r2[2], 0.0f,
                0.0f, 0.0f, 0.0f, 1.0f
            });
        }
    };
}
