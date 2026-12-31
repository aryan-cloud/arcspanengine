#pragma once

#include "../Mat4Representation.h"

#include <array>

namespace Arcspan::Math::Detail::Scalar
{
    struct Mat4Kernel
    {
        static ARCSPAN_MATH_INLINE_KERNEL Mat4 Multiply(const Mat4& left, const Mat4& right) noexcept
        {
            // A zero Mat4 representation without an out-of-line constructor call.
            Mat4 result = std::bit_cast<Mat4>(std::array<float, 16>{});

            result._m0 = left._m0 * right._m0 + left._m1 * right._m4 + left._m2 * right._m8 + left._m3 * right._m12;
            result._m1 = left._m0 * right._m1 + left._m1 * right._m5 + left._m2 * right._m9 + left._m3 * right._m13;
            result._m2 = left._m0 * right._m2 + left._m1 * right._m6 + left._m2 * right._m10 + left._m3 * right._m14;
            result._m3 = left._m0 * right._m3 + left._m1 * right._m7 + left._m2 * right._m11 + left._m3 * right._m15;

            result._m4 = left._m4 * right._m0 + left._m5 * right._m4 + left._m6 * right._m8 + left._m7 * right._m12;
            result._m5 = left._m4 * right._m1 + left._m5 * right._m5 + left._m6 * right._m9 + left._m7 * right._m13;
            result._m6 = left._m4 * right._m2 + left._m5 * right._m6 + left._m6 * right._m10 + left._m7 * right._m14;
            result._m7 = left._m4 * right._m3 + left._m5 * right._m7 + left._m6 * right._m11 + left._m7 * right._m15;

            result._m8 = left._m8 * right._m0 + left._m9 * right._m4 + left._m10 * right._m8 + left._m11 * right._m12;
            result._m9 = left._m8 * right._m1 + left._m9 * right._m5 + left._m10 * right._m9 + left._m11 * right._m13;
            result._m10 = left._m8 * right._m2 + left._m9 * right._m6 + left._m10 * right._m10 + left._m11 * right._m14;
            result._m11 = left._m8 * right._m3 + left._m9 * right._m7 + left._m10 * right._m11 + left._m11 * right._m15;

            result._m12 = left._m12 * right._m0 + left._m13 * right._m4 + left._m14 * right._m8 + left._m15 * right._m12;
            result._m13 = left._m12 * right._m1 + left._m13 * right._m5 + left._m14 * right._m9 + left._m15 * right._m13;
            result._m14 = left._m12 * right._m2 + left._m13 * right._m6 + left._m14 * right._m10 + left._m15 * right._m14;
            result._m15 = left._m12 * right._m3 + left._m13 * right._m7 + left._m14 * right._m11 + left._m15 * right._m15;

            return result;
        }
    };
}
