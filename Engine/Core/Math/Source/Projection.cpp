#include "Arcspan/Math/Projection.h"
#include "CameraCoordinates.h"

#include <cmath>
#include <limits>

namespace Arcspan::Math
{
    namespace
    {
        bool ValidMode(DepthMode mode) noexcept
        {
            return mode == DepthMode::Standard || mode == DepthMode::ReverseZ;
        }

        bool Narrow(double value, float& out) noexcept
        {
            if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<float>::max())
                return false;
            out = static_cast<float>(value);
            return value == 0.0 || out != 0.0f;
        }

        bool Perspective(double left, double right, double bottom, double top, double nearPlane,
            double farPlane, DepthMode mode, bool infinite, Mat4& out) noexcept
        {
            if (!ValidMode(mode) || !std::isfinite(left) || !std::isfinite(right) ||
                !std::isfinite(bottom) || !std::isfinite(top) ||
                !(left < right && bottom < top) || !std::isfinite(nearPlane) || nearPlane <= 0.0 ||
                (!infinite && (!std::isfinite(farPlane) || farPlane <= nearPlane)))
                return false;

            const double a = infinite ? (mode == DepthMode::Standard ? 1.0 : 0.0)
                : (mode == DepthMode::Standard ? farPlane / (farPlane - nearPlane)
                    : -nearPlane / (farPlane - nearPlane));
            const double b = infinite ? (mode == DepthMode::Standard ? -nearPlane : nearPlane)
                : (mode == DepthMode::Standard ? -nearPlane * (farPlane / (farPlane - nearPlane))
                    : nearPlane * (farPlane / (farPlane - nearPlane)));
            float sx, sy, ox, oy, depthA, depthB;
            if (!Narrow(2.0 * nearPlane / (right - left), sx) || !Narrow(2.0 * nearPlane / (top - bottom), sy) ||
                !Narrow(-(right + left) / (right - left), ox) || !Narrow(-(top + bottom) / (top - bottom), oy) ||
                !Narrow(a, depthA) || !Narrow(b, depthB) || sx == 0.0f || sy == 0.0f || depthB == 0.0f)
                return false;
            // A finite standard-depth far plane is lost when A rounds to 1.
            if (!infinite && mode == DepthMode::Standard && depthA == 1.0f)
                return false;

            Mat4 candidate(Vec4(sx, 0, 0, 0), Vec4(0, sy, 0, 0),
                Vec4(ox, oy, depthA, 1), Vec4(0, 0, depthB, 0));
            Mat4 inverse;
            if (!candidate.tryInverse(inverse))
                return false;
            out = candidate;
            return true;
        }
    }

    bool TryPerspective(const PerspectiveDesc& d, Mat4& out) noexcept
    {
        if (!std::isfinite(d.verticalFov) || !(d.verticalFov > 0.0f && static_cast<double>(d.verticalFov) < 3.14159265358979323846) ||
            !std::isfinite(d.aspectRatio) || d.aspectRatio <= 0.0f)
            return false;
        const double top = static_cast<double>(d.nearPlane) * std::tan(static_cast<double>(d.verticalFov) * 0.5);
        const double right = top * d.aspectRatio;
        return Perspective(-right, right, -top, top, d.nearPlane, d.farPlane, d.depthMode, false, out);
    }

    bool TryPerspectiveInfinite(const PerspectiveDesc& d, Mat4& out) noexcept
    {
        if (!std::isfinite(d.verticalFov) || !(d.verticalFov > 0.0f && static_cast<double>(d.verticalFov) < 3.14159265358979323846) ||
            !std::isfinite(d.aspectRatio) || d.aspectRatio <= 0.0f)
            return false;
        const double top = static_cast<double>(d.nearPlane) * std::tan(static_cast<double>(d.verticalFov) * 0.5);
        const double right = top * d.aspectRatio;
        return Perspective(-right, right, -top, top, d.nearPlane, 0.0, d.depthMode, true, out);
    }

    bool TryPerspectiveOffCenter(const PerspectiveOffCenterDesc& d, Mat4& out) noexcept
    {
        return Perspective(d.left, d.right, d.bottom, d.top, d.nearPlane, d.farPlane, d.depthMode, false, out);
    }

    bool TryPerspectiveOffCenterInfinite(const PerspectiveOffCenterDesc& d, Mat4& out) noexcept
    {
        return Perspective(d.left, d.right, d.bottom, d.top, d.nearPlane, 0.0, d.depthMode, true, out);
    }

    bool Detail::ValidOrthographic(const OrthographicDesc& d) noexcept
    {
        return ValidMode(d.depthMode) && std::isfinite(d.left) && std::isfinite(d.right) &&
            std::isfinite(d.bottom) && std::isfinite(d.top) && std::isfinite(d.nearPlane) &&
            std::isfinite(d.farPlane) && d.left < d.right && d.bottom < d.top && d.nearPlane < d.farPlane;
    }

    bool TryOrthographic(const OrthographicDesc& d, Mat4& out) noexcept
    {
        if (!Detail::ValidOrthographic(d))
            return false;
        const double width = static_cast<double>(d.right) - d.left;
        const double height = static_cast<double>(d.top) - d.bottom;
        const double range = static_cast<double>(d.farPlane) - d.nearPlane;
        float sx, sy, sz, tx, ty, tz;
        const double depthScale = d.depthMode == DepthMode::Standard ? 1.0 / range : -1.0 / range;
        const double depthOffset = d.depthMode == DepthMode::Standard ? -static_cast<double>(d.nearPlane) / range
            : static_cast<double>(d.farPlane) / range;
        if (!Narrow(2.0 / width, sx) || !Narrow(2.0 / height, sy) || !Narrow(depthScale, sz) ||
            !Narrow(-(static_cast<double>(d.right) + d.left) / width, tx) ||
            !Narrow(-(static_cast<double>(d.top) + d.bottom) / height, ty) ||
            !Narrow(depthOffset, tz) || sx == 0 || sy == 0 || sz == 0)
            return false;
        Mat4 candidate(Vec4(sx, 0, 0, 0), Vec4(0, sy, 0, 0), Vec4(0, 0, sz, 0), Vec4(tx, ty, tz, 1));
        Mat4 inverse;
        if (!candidate.tryInverse(inverse))
            return false;
        out = candidate;
        return true;
    }

    bool TryOrthographicCentered(float width, float height, float nearPlane, float farPlane,
        DepthMode mode, Mat4& out) noexcept
    {
        if (!std::isfinite(width) || !std::isfinite(height) || width <= 0 || height <= 0)
            return false;
        const float halfWidth = width * 0.5f, halfHeight = height * 0.5f;
        return TryOrthographic({-halfWidth, halfWidth, -halfHeight, halfHeight, nearPlane, farPlane, mode}, out);
    }
}
