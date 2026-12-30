#pragma once

#include "Mat4.h"
#include "Vec2.h"

namespace Arcspan::Math
{
    struct Viewport
    {
        float x = 0.0f;
        float y = 0.0f;
        float width = 1.0f;
        float height = 1.0f;
        float minDepth = 0.0f;
        float maxDepth = 1.0f;

        [[nodiscard]] bool isValid() const noexcept;
    };

    // A finite point behind the camera or outside the frustum may still project.
    // Checked operations preserve out on failure and permit aliasing.
    [[nodiscard]] bool TryProject(const Vec3& point, const Mat4& viewProjection,
        const Viewport& viewport, Vec3& out) noexcept;
    [[nodiscard]] bool TryUnproject(const Vec3& screen, const Mat4& inverseViewProjection,
        const Viewport& viewport, Vec3& out) noexcept;

    // cameraWorld is the rigid inverse-view matrix from TryCameraWorld.
    // Use a projection produced by the builders in Projection.h.
    [[nodiscard]] bool TryProjectFromPose(const Vec3& point, const Mat4& projection, const Mat4& cameraWorld,
        const Viewport& viewport, Vec3& out) noexcept;
    // Inverts the rounded forward coefficients. Physical depth endpoints can differ
    // from the depths represented by the matrix, especially for Reverse-Z orthographic.
    [[nodiscard]] bool TryUnprojectFromPose(const Vec3& screen, const Mat4& projection, const Mat4& cameraWorld,
        const Viewport& viewport, Vec3& out) noexcept;
}
