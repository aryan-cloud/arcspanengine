#pragma once

#include "SSE2Common.h"

#include <cmath>

namespace Arcspan::Math::Detail::SSE2
{
    template<int Count>
    inline float SumProducts(__m128 products) noexcept
    {
        const __m128 xy = _mm_add_ss(products, Broadcast<1>(products));
        const __m128 xyz = _mm_add_ss(xy, Broadcast<2>(products));
        if constexpr (Count == 4)
            return _mm_cvtss_f32(_mm_add_ss(xyz, Broadcast<3>(products)));
        return _mm_cvtss_f32(xyz);
    }

    inline __m128 ApplyInverseLength(__m128 vector, double inverse) noexcept
    {
        const __m128d factor = _mm_set1_pd(inverse);
        const __m128 low = _mm_cvtpd_ps(_mm_mul_pd(_mm_cvtps_pd(vector), factor));
        const __m128 high = _mm_cvtpd_ps(_mm_mul_pd(_mm_cvtps_pd(_mm_movehl_ps(vector, vector)), factor));
        return _mm_movelh_ps(low, high);
    }
}
