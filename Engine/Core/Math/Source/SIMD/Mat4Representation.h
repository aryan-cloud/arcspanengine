#pragma once

#include "Arcspan/Math/Mat4.h"

#include <bit>
#include <type_traits>

// Keep an extracted kernel at the same call boundary as the original body.
#if defined(_MSC_VER)
#define ARCSPAN_MATH_INLINE_KERNEL __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define ARCSPAN_MATH_INLINE_KERNEL inline __attribute__((always_inline))
#else
#define ARCSPAN_MATH_INLINE_KERNEL inline
#endif

namespace Arcspan::Math::Detail
{
    // Mat4 declares sixteen floats in row order. These checks let the kernels
    // copy that representation without traversing distinct members as an array.
    static_assert(std::is_standard_layout_v<Mat4> && std::is_trivially_copyable_v<Mat4>);
    static_assert(sizeof(float) == 4 && sizeof(Mat4) == 16 * sizeof(float) && alignof(Mat4) == 16);
}
