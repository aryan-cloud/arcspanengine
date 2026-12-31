#pragma once

#include "../VectorRepresentation.h"
#include "../../VectorLength.h"
#include "Mat4SSE2.h"
#include "VectorOps.h"

namespace Arcspan::Math::Detail::SSE2
{
    struct Vec4Kernel
    {
        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Add(const Vec4& a, const Vec4& b) noexcept
        {
            return std::bit_cast<Vec4>(_mm_add_ps(std::bit_cast<__m128>(a), std::bit_cast<__m128>(b)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Subtract(const Vec4& a, const Vec4& b) noexcept
        {
            return std::bit_cast<Vec4>(_mm_sub_ps(std::bit_cast<__m128>(a), std::bit_cast<__m128>(b)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Scale(const Vec4& v, float scale) noexcept
        {
            return std::bit_cast<Vec4>(_mm_mul_ps(std::bit_cast<__m128>(v), _mm_set1_ps(scale)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 ScaleLeft(const Vec4& v, float scale) noexcept
        {
            return std::bit_cast<Vec4>(_mm_mul_ps(_mm_set1_ps(scale), std::bit_cast<__m128>(v)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Negate(const Vec4& v) noexcept
        {
            return std::bit_cast<Vec4>(_mm_xor_ps(std::bit_cast<__m128>(v), _mm_set1_ps(-0.0f)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Dot(const Vec4& a, const Vec4& b) noexcept
        {
            return SumProducts<4>(_mm_mul_ps(std::bit_cast<__m128>(a), std::bit_cast<__m128>(b)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Length(const Vec4& v) noexcept
        {
            return std::sqrt(Dot(v, v));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Normalize(const Vec4& v) noexcept
        {
            const double inverse = InverseLength(v._vx, v._vy, v._vz, v._vw);
            if (inverse == 0.0)
                return std::bit_cast<Vec4>(_mm_setzero_ps());
            return std::bit_cast<Vec4>(ApplyInverseLength(std::bit_cast<__m128>(v), inverse));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Transform(const Vec4& v, const Mat4& m) noexcept
        {
            return std::bit_cast<Vec4>(MultiplyRow(std::bit_cast<__m128>(v), std::bit_cast<Rows>(m)));
        }
    };
}
