#pragma once

#include <emmintrin.h>

namespace Arcspan::Math::Detail::SSE2
{
    template<int Lane>
    inline __m128 Broadcast(__m128 row) noexcept
    {
        return _mm_shuffle_ps(row, row, _MM_SHUFFLE(Lane, Lane, Lane, Lane));
    }
}
