#pragma once

#include "Mat4.h"

namespace Arcspan::Math
{
    enum class DepthMode { Standard, ReverseZ };

    struct PerspectiveDesc
    {
        float verticalFov = 1.0471975512f;
        float aspectRatio = 16.0f / 9.0f;
        float nearPlane = 0.1f;
        float farPlane = 1000.0f;
        DepthMode depthMode = DepthMode::ReverseZ;
    };

    struct PerspectiveOffCenterDesc
    {
        float left, right, bottom, top, nearPlane, farPlane;
        DepthMode depthMode = DepthMode::ReverseZ;
    };

    struct OrthographicDesc
    {
        float left, right, bottom, top, nearPlane, farPlane;
        DepthMode depthMode = DepthMode::ReverseZ;
    };

    // All checked functions preserve out on failure.
    [[nodiscard]] bool TryPerspective(const PerspectiveDesc& desc, Mat4& out) noexcept;
    [[nodiscard]] bool TryPerspectiveInfinite(const PerspectiveDesc& desc, Mat4& out) noexcept;
    [[nodiscard]] bool TryPerspectiveOffCenter(const PerspectiveOffCenterDesc& desc, Mat4& out) noexcept;
    [[nodiscard]] bool TryPerspectiveOffCenterInfinite(const PerspectiveOffCenterDesc& desc, Mat4& out) noexcept;
    [[nodiscard]] bool TryOrthographic(const OrthographicDesc& desc, Mat4& out) noexcept;
    [[nodiscard]] bool TryOrthographicCentered(float width, float height, float nearPlane, float farPlane,
        DepthMode mode, Mat4& out) noexcept;
}
