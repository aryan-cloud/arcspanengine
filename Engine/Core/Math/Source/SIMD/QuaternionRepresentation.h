#pragma once

#include "Arcspan/Math/Quat.h"
#include "KernelInline.h"

#include <bit>
#include <type_traits>

namespace Arcspan::Math::Detail
{
    // Quat declares four floats in XYZW order with no intervening padding.
    static_assert(std::is_standard_layout_v<Quat> && std::is_trivially_copyable_v<Quat>);
    static_assert(sizeof(float) == 4 && sizeof(Quat) == 4 * sizeof(float) && alignof(Quat) == 16);
}
