#pragma once

#include "Arcspan/Math/Vec3.h"
#include "Arcspan/Math/Vec4.h"
#include "KernelInline.h"

#include <type_traits>

namespace Arcspan::Math::Detail
{
    static_assert(sizeof(float) == 4);
    static_assert(std::is_standard_layout_v<Vec3> && std::is_trivially_copyable_v<Vec3>);
    static_assert(std::is_standard_layout_v<Vec4> && std::is_trivially_copyable_v<Vec4>);
    static_assert(sizeof(Vec3) == 16 && alignof(Vec3) == 16);
    static_assert(sizeof(Vec4) == 4 * sizeof(float) && alignof(Vec4) == 16);
}
