#pragma once

#include "../VectorRepresentation.h"
#include "../../VectorLength.h"
#include "Arcspan/Math/Mat3.h"

namespace Arcspan::Math::Detail::Scalar
{
    struct Vec3Kernel
    {
        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Add(const Vec3& a, const Vec3& b) noexcept
        {
            return Vec3(Vec3::Components{}, a._vx + b._vx, a._vy + b._vy, a._vz + b._vz);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Subtract(const Vec3& a, const Vec3& b) noexcept
        {
            return Vec3(Vec3::Components{}, a._vx - b._vx, a._vy - b._vy, a._vz - b._vz);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Scale(const Vec3& v, float scale) noexcept
        {
            return Vec3(Vec3::Components{}, v._vx * scale, v._vy * scale, v._vz * scale);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 ScaleLeft(const Vec3& v, float scale) noexcept
        {
            return Vec3(Vec3::Components{}, scale * v._vx, scale * v._vy, scale * v._vz);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Negate(const Vec3& v) noexcept
        {
            return Vec3(Vec3::Components{}, -v._vx, -v._vy, -v._vz);
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Dot(const Vec3& a, const Vec3& b) noexcept
        {
            return a._vx * b._vx + a._vy * b._vy + a._vz * b._vz;
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Cross(const Vec3& a, const Vec3& b) noexcept
        {
            return Vec3(Vec3::Components{}, a._vy * b._vz - a._vz * b._vy,
                a._vz * b._vx - a._vx * b._vz, a._vx * b._vy - a._vy * b._vx);
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Length(float x, float y, float z) noexcept
        {
            return std::sqrt(x * x + y * y + z * z);
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Length(const Vec3& v) noexcept
        {
            return Length(v._vx, v._vy, v._vz);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Normalize(const Vec3& v) noexcept
        {
            const double inverse = InverseLength(v._vx, v._vy, v._vz);
            if (inverse == 0.0)
                return Vec3(Vec3::Components{}, 0, 0, 0);
            return Vec3(Vec3::Components{}, static_cast<float>(v._vx * inverse), static_cast<float>(v._vy * inverse),
                static_cast<float>(v._vz * inverse));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Transform(const Vec3& v, const Mat3& m) noexcept
        {
            return Vec3(Vec3::Components{},
                v._vx * m._m0 + v._vy * m._m4 + v._vz * m._m8,
                v._vx * m._m1 + v._vy * m._m5 + v._vz * m._m9,
                v._vx * m._m2 + v._vy * m._m6 + v._vz * m._m10);
        }

        static ARCSPAN_MATH_INLINE_KERNEL void TransformInPlace(Vec3& v, const Mat3& m) noexcept
        {
            const Vec3 result = Transform(v, m);
            v._vx = result._vx;
            v._vy = result._vy;
            v._vz = result._vz;
        }
    };
}
