#pragma once

#include "Transform.h"

namespace Arcspan::Math
{
    // Checked view functions preserve the output on failure.
    [[nodiscard]] bool TryLookTo(const Vec3& eye, const Vec3& forward, const Vec3& up, Mat4& outView) noexcept;
    [[nodiscard]] bool TryLookAt(const Vec3& eye, const Vec3& target, const Vec3& up, Mat4& outView) noexcept;
    [[nodiscard]] bool TryViewFromPose(const Vec3& position, const Quat& orientation, Mat4& outView) noexcept;
    [[nodiscard]] bool TryViewFromTransform(const Transform& pose, Mat4& outView) noexcept;
    [[nodiscard]] bool TryCameraWorld(const Vec3& position, const Quat& orientation, Mat4& outWorld) noexcept;
}
