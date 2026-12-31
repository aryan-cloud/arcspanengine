#pragma once

#include "../VectorRepresentation.h"
#include "../../VectorLength.h"
#include "Arcspan/Math/Mat4.h"

namespace Arcspan::Math::Detail::Scalar
{
    struct Vec4Kernel
    {
        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Add(const Vec4& a, const Vec4& b) noexcept
        {
            return Vec4(Vec4::Components{}, a._vx + b._vx, a._vy + b._vy, a._vz + b._vz, a._vw + b._vw);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Subtract(const Vec4& a, const Vec4& b) noexcept
        {
            return Vec4(Vec4::Components{}, a._vx - b._vx, a._vy - b._vy, a._vz - b._vz, a._vw - b._vw);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Scale(const Vec4& v, float scale) noexcept
        {
            return Vec4(Vec4::Components{}, v._vx * scale, v._vy * scale, v._vz * scale, v._vw * scale);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 ScaleLeft(const Vec4& v, float scale) noexcept
        {
            return Vec4(Vec4::Components{}, scale * v._vx, scale * v._vy, scale * v._vz, scale * v._vw);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Negate(const Vec4& v) noexcept
        {
            return Vec4(Vec4::Components{}, -v._vx, -v._vy, -v._vz, -v._vw);
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Dot(const Vec4& a, const Vec4& b) noexcept
        {
            return a._vx * b._vx + a._vy * b._vy + a._vz * b._vz + a._vw * b._vw;
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Length(const Vec4& v) noexcept
        {
            return std::sqrt(Dot(v, v));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Normalize(const Vec4& v) noexcept
        {
            const double inverse = InverseLength(v._vx, v._vy, v._vz, v._vw);
            if (inverse == 0.0)
                return Vec4(Vec4::Components{}, 0, 0, 0, 0);
            return Vec4(Vec4::Components{}, static_cast<float>(v._vx * inverse), static_cast<float>(v._vy * inverse),
                static_cast<float>(v._vz * inverse), static_cast<float>(v._vw * inverse));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Transform(const Vec4& v, const Mat4& m) noexcept
        {
            return Vec4(Vec4::Components{},
                v._vx * m._m0 + v._vy * m._m4 + v._vz * m._m8 + v._vw * m._m12,
                v._vx * m._m1 + v._vy * m._m5 + v._vz * m._m9 + v._vw * m._m13,
                v._vx * m._m2 + v._vy * m._m6 + v._vz * m._m10 + v._vw * m._m14,
                v._vx * m._m3 + v._vy * m._m7 + v._vz * m._m11 + v._vw * m._m15);
        }
    };
}
