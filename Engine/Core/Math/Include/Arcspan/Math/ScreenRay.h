#pragma once

#include "Projection.h"
#include "Ray.h"
#include "Viewport.h"

namespace Arcspan::Math
{
    // A rounded inverse view-projection can lose directional precision at large translations.
    // Its depth coefficients can also lose the physical orthographic near coordinate.
    // Orthographic rays originate on the near plane; perspective rays use cameraPosition.
    [[nodiscard]] bool TryScreenRay(const Vec2& screen, const Viewport& viewport,
        const Mat4& inverseViewProjection, const Vec3& cameraPosition,
        bool orthographic, DepthMode depthMode, Ray& out) noexcept;

    // Unprojects in camera-local space. Pass the inverse of a projection builder's
    // matrix and a rigid cameraWorld from TryCameraWorld. Preserves out on failure.
    // A rounded inverse projection may no longer encode the physical near coordinate.
    [[nodiscard]] bool TryScreenRayFromPose(const Vec2& screen, const Viewport& viewport,
        const Mat4& inverseProjection, const Mat4& cameraWorld,
        bool orthographic, DepthMode depthMode, Ray& out) noexcept;

    // Uses the physical orthographic rectangle and near coordinate, including for
    // screen positions outside the viewport. Preserves out on failure.
    [[nodiscard]] bool TryScreenRayFromPose(const Vec2& screen, const Viewport& viewport,
        const OrthographicDesc& projection, const Mat4& cameraWorld, Ray& out) noexcept;
}
