#include "Arcspan/Math/ScreenRay.h"
#include "CameraCoordinates.h"

#include <cmath>

namespace Arcspan::Math
{
    namespace
    {
        using Detail::Coordinates;

        bool ValidInput(const Vec2& screen, const Viewport& viewport, DepthMode mode) noexcept
        {
            return viewport.isValid() && std::isfinite(screen.x()) && std::isfinite(screen.y()) &&
                (mode == DepthMode::Standard || mode == DepthMode::ReverseZ);
        }

        double NearDepth(DepthMode mode) noexcept
        {
            return mode == DepthMode::Standard ? 0.0 : 1.0;
        }

        bool MakeRay(const Coordinates& origin, const Coordinates& direction, Ray& out) noexcept
        {
            const double length = std::hypot(direction.x, direction.y, direction.z);
            if (!(length > 0.0) || !std::isfinite(length))
                return false;
            Vec3 start, unit;
            return Detail::TryNarrow(origin, start) &&
                Detail::TryNarrow({direction.x / length, direction.y / length, direction.z / length}, unit) &&
                Ray::TryCreate(start, unit, out);
        }

        bool MakeOrthographicRay(const Coordinates& local, const Mat4& cameraWorld, Ray& out) noexcept
        {
            const auto [x, y, z] = Detail::Eye(cameraWorld);
            const auto [dx, dy, dz] = Detail::RotateToWorld(local, cameraWorld);
            return MakeRay({x + dx, y + dy, z + dz}, {cameraWorld.m8(), cameraWorld.m9(), cameraWorld.m10()}, out);
        }
    }

    bool TryScreenRay(const Vec2& screen, const Viewport& viewport, const Mat4& inverseViewProjection,
        const Vec3& cameraPosition, bool orthographic, DepthMode depthMode, Ray& out) noexcept
    {
        if (!ValidInput(screen, viewport, depthMode))
            return false;

        Coordinates ndc = Detail::ScreenToNdc(screen, viewport, NearDepth(depthMode));
        Coordinates nearPoint, middlePoint;
        if (!Detail::TryHomogeneous(ndc, inverseViewProjection, nearPoint))
            return false;
        ndc.z = 0.5;
        if (!Detail::TryHomogeneous(ndc, inverseViewProjection, middlePoint))
            return false;

        const Coordinates start = orthographic ? nearPoint : Detail::Widen(cameraPosition);
        return MakeRay(start, {middlePoint.x - start.x, middlePoint.y - start.y, middlePoint.z - start.z}, out);
    }

    bool TryScreenRayFromPose(const Vec2& screen, const Viewport& viewport, const Mat4& inverseProjection,
        const Mat4& cameraWorld, bool orthographic, DepthMode depthMode, Ray& out) noexcept
    {
        if (!ValidInput(screen, viewport, depthMode) || !Detail::ValidCameraWorld(cameraWorld))
            return false;

        if (inverseProjection.m3() != 0 || inverseProjection.m7() != 0 ||
            (orthographic ? inverseProjection.m11() != 0 || inverseProjection.m15() != 1
                          : inverseProjection.m11() == 0))
            return false;

        // Sample in NDC, even when the viewport has no representable float depth midpoint.
        const Coordinates ndc = Detail::ScreenToNdc(screen, viewport, orthographic ? NearDepth(depthMode) : 0.5);
        Coordinates local;
        if (!Detail::TryHomogeneous(ndc, inverseProjection, local))
            return false;

        if (orthographic)
            return MakeOrthographicRay(local, cameraWorld, out);
        const double length = std::hypot(local.x, local.y, local.z);
        if (!(length > 0.0) || !std::isfinite(length))
            return false;
        const Coordinates direction{local.x / length, local.y / length, local.z / length};
        return MakeRay(Detail::Eye(cameraWorld), Detail::RotateToWorld(direction, cameraWorld), out);
    }

    bool TryScreenRayFromPose(const Vec2& screen, const Viewport& viewport,
        const OrthographicDesc& projection, const Mat4& cameraWorld, Ray& out) noexcept
    {
        if (!ValidInput(screen, viewport, projection.depthMode) || !Detail::ValidOrthographic(projection) ||
            !Detail::ValidCameraWorld(cameraWorld))
            return false;
        const double u = (static_cast<double>(screen.x()) - viewport.x) / viewport.width;
        const double v = (static_cast<double>(screen.y()) - viewport.y) / viewport.height;
        return MakeOrthographicRay({std::lerp(static_cast<double>(projection.left), static_cast<double>(projection.right), u),
            std::lerp(static_cast<double>(projection.top), static_cast<double>(projection.bottom), v),
            projection.nearPlane}, cameraWorld, out);
    }
}
