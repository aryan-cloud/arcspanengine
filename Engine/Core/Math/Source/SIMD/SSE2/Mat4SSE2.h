#pragma once

#include "../Mat4Representation.h"

#include <emmintrin.h>

namespace Arcspan::Math::Detail::SSE2
{
    struct Rows
    {
        __m128 r0, r1, r2, r3;
    };

    static_assert(std::is_standard_layout_v<Rows> && sizeof(__m128) == 4 * sizeof(float) && sizeof(Rows) == sizeof(Mat4));

    template<int Lane>
    inline __m128 Broadcast(__m128 row) noexcept
    {
        return _mm_shuffle_ps(row, row, _MM_SHUFFLE(Lane, Lane, Lane, Lane));
    }

    inline __m128 MultiplyRow(__m128 a, const Rows& b) noexcept
    {
        const __m128 sum01 = _mm_add_ps(_mm_mul_ps(Broadcast<0>(a), b.r0), _mm_mul_ps(Broadcast<1>(a), b.r1));
        const __m128 sum012 = _mm_add_ps(sum01, _mm_mul_ps(Broadcast<2>(a), b.r2));
        return _mm_add_ps(sum012, _mm_mul_ps(Broadcast<3>(a), b.r3));
    }

    struct Mat4Kernel
    {
        static ARCSPAN_MATH_INLINE_KERNEL Mat4 Multiply(const Mat4& left, const Mat4& right) noexcept
        {
            const auto a = std::bit_cast<Rows>(left);
            const auto b = std::bit_cast<Rows>(right);
            return std::bit_cast<Mat4>(Rows{
                MultiplyRow(a.r0, b), MultiplyRow(a.r1, b), MultiplyRow(a.r2, b), MultiplyRow(a.r3, b)
            });
        }
    };
}
