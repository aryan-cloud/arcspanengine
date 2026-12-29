#include "Arcspan/Math/ScreenRay.h"
#include "VectorLength.h"

#include <cmath>

namespace Arcspan::Math
{
    bool TryScreenRay(const Vec2& screen, const Viewport& viewport, const Mat4& inverseViewProjection,
        const Vec3& cameraPosition, bool orthographic, DepthMode depthMode, Ray& out) noexcept
    {
        if (!viewport.isValid() || !std::isfinite(screen.x()) || !std::isfinite(screen.y()) ||
            (depthMode != DepthMode::Standard && depthMode != DepthMode::ReverseZ))
            return false;

        // A one-ULP viewport depth interval has no representable float midpoint.
        // Ray directions depend on normalized depth rather than the viewport depth range.
        Viewport normalizedViewport = viewport;
        normalizedViewport.minDepth = 0.0f;
        normalizedViewport.maxDepth = 1.0f;
        const float nearDepth = depthMode == DepthMode::Standard ? 0.0f : 1.0f;
        constexpr float middleDepth = 0.5f;
        Vec3 nearPoint, middlePoint;
        if (!TryUnproject(Vec3(screen.x(), screen.y(), nearDepth), inverseViewProjection, normalizedViewport, nearPoint) ||
            !TryUnproject(Vec3(screen.x(), screen.y(), middleDepth), inverseViewProjection, normalizedViewport, middlePoint))
            return false;

        const Vec3 start = orthographic ? nearPoint : cameraPosition;
        const double x = static_cast<double>(middlePoint.x()) - start.x();
        const double y = static_cast<double>(middlePoint.y()) - start.y();
        const double z = static_cast<double>(middlePoint.z()) - start.z();
        const double scale = Detail::InverseLength(x, y, z);
        if (scale == 0.0)
            return false;
        return Ray::TryCreate(start, Vec3(static_cast<float>(x * scale), static_cast<float>(y * scale),
            static_cast<float>(z * scale)), out);
    }
}
