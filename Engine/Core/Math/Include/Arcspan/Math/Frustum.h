#pragma once

#include "Plane.h"
#include "Projection.h"

#include <array>
#include <cstddef>

namespace Arcspan::Math
{
    enum class Containment { Outside, Intersecting, Inside };
    enum class FrustumPlane : std::size_t { Left, Right, Bottom, Top, Near, Far };

    // Physical view rectangle. Perspective extents are measured at the near plane.
    struct FrustumSideExtents
    {
        double left, right, bottom, top;
    };

    class Frustum final
    {
    public:
        [[nodiscard]] static bool TryExtract(const Mat4& viewProjection, DepthMode mode,
            bool infiniteFar, Frustum& out) noexcept;
        // Build from a projection builder's matrix, its physical depth interval,
        // and a rigid cameraWorld from TryCameraWorld. Preserves out on failure.
        [[nodiscard]] static bool TryFromCamera(const Mat4& projection, const Mat4& cameraWorld,
            float nearPlane, float farPlane, DepthMode mode, bool infiniteFar, Frustum& out) noexcept;
        // The rectangle must match the physical projection used to build the matrix.
        [[nodiscard]] static bool TryFromCamera(const Mat4& projection, const Mat4& cameraWorld,
            float nearPlane, float farPlane, DepthMode mode, bool infiniteFar,
            const FrustumSideExtents& sides, Frustum& out) noexcept;
        [[nodiscard]] bool hasFarPlane() const noexcept { return _hasFarPlane; }
        [[nodiscard]] const Plane& plane(FrustumPlane index) const noexcept { return _planes[static_cast<std::size_t>(index)]; }
        [[nodiscard]] bool tryContainsPoint(const Vec3& point, bool& out) const noexcept;
        [[nodiscard]] bool tryClassifySphere(const Vec3& center, float radius, Containment& out) const noexcept;
        [[nodiscard]] bool tryClassifyAabb(const Vec3& minimum, const Vec3& maximum, Containment& out) const noexcept;
        [[nodiscard]] bool containsPoint(const Vec3& point) const noexcept;
        [[nodiscard]] Containment classifySphere(const Vec3& center, float radius) const noexcept;
        [[nodiscard]] Containment classifyAabb(const Vec3& minimum, const Vec3& maximum) const noexcept;

    private:
        static bool BuildCameraFrustum(const Mat4& projection, const Mat4& cameraWorld,
            float nearPlane, float farPlane, DepthMode mode, bool infiniteFar,
            const FrustumSideExtents* sides, Frustum& out) noexcept;
        double cameraPlaneError(const Plane& plane, double x, double y, double z, double radius = 0) const noexcept;

        std::array<Plane, 6> _planes{};
        bool _hasFarPlane = false;
        bool _valid = false;
        bool _cameraPlanes = false;
        bool _roundedBasis = false;
        std::array<float, 3> _cameraEye{};
    };
}
