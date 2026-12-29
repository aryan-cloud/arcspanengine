#pragma once

#include "Projection.h"
#include "Ray.h"
#include "Viewport.h"

namespace Arcspan::Math
{
    // Orthographic rays originate on the near plane; perspective rays use cameraPosition.
    [[nodiscard]] bool TryScreenRay(const Vec2& screen, const Viewport& viewport,
        const Mat4& inverseViewProjection, const Vec3& cameraPosition,
        bool orthographic, DepthMode depthMode, Ray& out) noexcept;
}
