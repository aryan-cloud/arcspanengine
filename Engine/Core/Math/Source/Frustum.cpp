#include "Arcspan/Math/Frustum.h"
#include "CameraCoordinates.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Arcspan::Math
{
    namespace
    {
        constexpr double floatUnit = std::numeric_limits<float>::epsilon() / 2.0;
        constexpr double doubleUnit = std::numeric_limits<double>::epsilon() / 2.0;
        constexpr double subnormal = std::numeric_limits<float>::denorm_min();

        bool Finite(const Vec3& v) noexcept
        {
            return std::isfinite(v.x()) && std::isfinite(v.y()) && std::isfinite(v.z());
        }

        bool NormalizePlane(double x, double y, double z, double d, Plane& out) noexcept
        {
            const double length = std::hypot(x, y, z);
            if (!(length > 0.0) || !std::isfinite(length))
                return false;
            x /= length; y /= length; z /= length; d /= length;
            if (!(std::isfinite(d) && std::abs(d) <= std::numeric_limits<float>::max()))
                return false;
            out = Plane{Vec3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)), static_cast<float>(d)};
            return true;
        }

        struct SideBoundary
        {
            double edge;
            double allowance;
        };

        SideBoundary RoundedSide(double scale, double offset, bool perspective) noexcept
        {
            // q is the signed lateral coordinate. The clip inequality is
            // scale*q + (1 + offset)*z >= 0 with perspective, or the same at z=1.
            // Local float conversion followed by a product contributes gamma*|term|.
            // The final sum only needs its rounding interval at the clip limit.
            constexpr double gamma = (2.0 + floatUnit) * floatUnit;
            const double denominator = scale * (1.0 - gamma);
            const double clipError = perspective ? gamma * (std::abs(offset) + 1.0) : floatUnit;
            const double coefficient = -(1.0 + offset) / scale -
                (gamma * std::abs(1.0 + offset) + clipError) / denominator;
            // Include absolute product, input and comparison error in the subnormal range.
            const double underflow = subnormal * (scale + 2.0 +
                (perspective ? std::abs(offset) + 3.0 : 0.0)) * (1.0 + floatUnit) / denominator;
            return {coefficient, underflow};
        }

        bool CameraPlane(const Detail::Coordinates& world, double offset, const Detail::Coordinates& eye,
            Plane& out) noexcept
        {
            const double length = std::hypot(world.x, world.y, world.z);
            if (!(length > 0.0) || !std::isfinite(length))
                return false;
            const Vec3 normal(static_cast<float>(world.x / length), static_cast<float>(world.y / length),
                static_cast<float>(world.z / length));
            const double localOffset = offset / length;
            // Anchor the stored normal at the eye. These float-by-float products
            // are exact in double, even if their sum cancels the local offset.
            const double x = static_cast<double>(normal.x()) * eye.x;
            const double y = static_cast<double>(normal.y()) * eye.y;
            const double z = static_cast<double>(normal.z()) * eye.z;
            const double distance = localOffset - x - y - z;
            const double upper = distance + 8.0 * doubleUnit * (std::abs(localOffset) + std::abs(x) +
                std::abs(y) + std::abs(z));
            if (!(std::abs(upper) <= std::numeric_limits<float>::max()))
                return false;
            float stored = static_cast<float>(upper);
            if (stored < upper)
                stored = std::nextafter(stored, std::numeric_limits<float>::infinity());
            out = Plane{normal, stored};
            return true;
        }

        bool CardinalBasis(const Mat4& pose) noexcept
        {
            // The rigid-pose check also ensures these rows are orthonormal.
            const auto cardinal = [](float x) { return x == 0.0f || std::abs(x) == 1.0f; };
            return cardinal(pose.m0()) && cardinal(pose.m1()) && cardinal(pose.m2()) &&
                cardinal(pose.m4()) && cardinal(pose.m5()) && cardinal(pose.m6()) &&
                cardinal(pose.m8()) && cardinal(pose.m9()) && cardinal(pose.m10());
        }

        // Zclip = scale*z + offset. The chosen clip inequality is either Zclip >= 0
        // or Wclip - Zclip >= 0. Its slope is in local view-depth units.
        bool DepthBoundary(const Mat4& projection, double physical, bool near, bool upperClip,
            double& out) noexcept
        {
            const double scale = projection.m10(), offset = projection.m14();
            const double wSlope = projection.m11(), wOffset = projection.m15();
            const double slope = upperClip ? wSlope - scale : scale;
            const double intercept = upperClip ? wOffset - offset : offset;
            if (near ? slope <= 0 : slope >= 0)
                return false;
            const double root = -intercept / slope;

            // Translate half-ULP rounding of the product and final clip comparison
            // into a depth interval. Beyond the root the bound grows with distance,
            // so subtract its growth rate before converting it to a depth margin.
            const double growth = std::abs(scale) + (upperClip ? wSlope : 0.0);
            const double denominator = std::abs(slope) - floatUnit * growth;
            double rounded;
            if (denominator > 0)
            {
                const double clipLimit = upperClip ? wSlope * root + wOffset : 0.0;
                const double error = floatUnit * (std::abs(scale * root) + std::abs(clipLimit)) + subnormal;
                rounded = root + (near ? -error : error) / denominator;
            }
            else
            {
                // A finite standard perspective can round its depth scale to
                // 1 + epsilon. For positive float z, scale*z is at least the
                // next float above z. Past 4*root that step is > 2*abs(offset),
                // so even separate float multiply/add cannot clip inside.
                if (near || !upperClip || wSlope != 1.0 || !(root > 0.0))
                    return false;
                rounded = 4.0 * root;
            }
            const double localRounding = (floatUnit * std::abs(rounded) + subnormal) / (1.0 - floatUnit);
            out = near ? std::min(physical, rounded - localRounding) : std::max(physical, rounded + localRounding);
            return true;
        }

        double Distance(const Plane& p, const Vec3& v) noexcept
        {
            return static_cast<double>(p.normal.x()) * v.x() + static_cast<double>(p.normal.y()) * v.y() +
                static_cast<double>(p.normal.z()) * v.z() + p.distance;
        }

        double Error(const Plane& p, const Vec3& v, double extent = 0.0) noexcept
        {
            return 8.0 * std::numeric_limits<float>::epsilon() *
                (std::abs(static_cast<double>(p.normal.x()) * v.x()) +
                 std::abs(static_cast<double>(p.normal.y()) * v.y()) +
                 std::abs(static_cast<double>(p.normal.z()) * v.z()) + std::abs(p.distance) + extent);
        }
    }

    bool Frustum::TryExtract(const Mat4& m, DepthMode mode, bool infiniteFar, Frustum& out) noexcept
    {
        if (mode != DepthMode::Standard && mode != DepthMode::ReverseZ)
            return false;
        const double columns[4][4] = {{m.m0(), m.m4(), m.m8(), m.m12()},
            {m.m1(), m.m5(), m.m9(), m.m13()}, {m.m2(), m.m6(), m.m10(), m.m14()},
            {m.m3(), m.m7(), m.m11(), m.m15()}};
        for (const auto& column : columns)
            for (double value : column)
                if (!std::isfinite(value)) return false;
        if (infiniteFar)
        {
            // The absent far inequality must have a zero normal and a positive constant.
            for (int i = 0; i < 3; ++i)
            {
                const double component = mode == DepthMode::Standard
                    ? columns[3][i] - columns[2][i] : columns[2][i];
                if (component != 0.0) return false;
            }
            const double constant = mode == DepthMode::Standard
                ? columns[3][3] - columns[2][3] : columns[2][3];
            if (!(constant > 0.0)) return false;
        }
        Frustum candidate;
        candidate._hasFarPlane = !infiniteFar;
        const auto combined = [&](int index, int column, double factor) {
            double v[4];
            for (int i = 0; i < 4; ++i) v[i] = columns[3][i] + factor * columns[column][i];
            return NormalizePlane(v[0], v[1], v[2], v[3], candidate._planes[index]);
        };
        if (!combined(0, 0, 1) || !combined(1, 0, -1) ||
            !combined(2, 1, 1) || !combined(3, 1, -1))
            return false;
        const auto depth = [&](int index) {
            return NormalizePlane(columns[2][0], columns[2][1], columns[2][2], columns[2][3], candidate._planes[index]);
        };
        if (mode == DepthMode::Standard)
        {
            if (!depth(4) || (!infiniteFar && !combined(5, 2, -1))) return false;
        }
        else
        {
            if (!combined(4, 2, -1) || (!infiniteFar && !depth(5))) return false;
        }
        candidate._valid = true;
        out = candidate;
        return true;
    }

    bool Frustum::TryFromCamera(const Mat4& projection, const Mat4& cameraWorld,
        float nearPlane, float farPlane, DepthMode mode, bool infiniteFar, Frustum& out) noexcept
    {
        return BuildCameraFrustum(projection, cameraWorld, nearPlane, farPlane, mode, infiniteFar, nullptr, out);
    }

    bool Frustum::TryFromCamera(const Mat4& projection, const Mat4& cameraWorld,
        float nearPlane, float farPlane, DepthMode mode, bool infiniteFar,
        const FrustumSideExtents& sides, Frustum& out) noexcept
    {
        if (!(std::isfinite(sides.left) && std::isfinite(sides.right) && sides.left < sides.right &&
            std::isfinite(sides.bottom) && std::isfinite(sides.top) && sides.bottom < sides.top))
            return false;
        return BuildCameraFrustum(projection, cameraWorld, nearPlane, farPlane, mode, infiniteFar, &sides, out);
    }

    bool Frustum::BuildCameraFrustum(const Mat4& projection, const Mat4& cameraWorld,
        float nearPlane, float farPlane, DepthMode mode, bool infiniteFar,
        const FrustumSideExtents* sides, Frustum& out) noexcept
    {
        if ((mode != DepthMode::Standard && mode != DepthMode::ReverseZ) ||
            !Detail::ValidProjection(projection) || !Detail::ValidCameraWorld(cameraWorld) ||
            !std::isfinite(nearPlane) || (!infiniteFar && (!std::isfinite(farPlane) || farPlane <= nearPlane)))
            return false;
        const bool perspective = projection.m11() == 1.0f;
        if ((perspective && nearPlane <= 0) || (infiniteFar && (!perspective ||
            projection.m10() != (mode == DepthMode::Standard ? 1.0f : 0.0f))))
            return false;

        Frustum candidate;
        const auto eye = Detail::Eye(cameraWorld);
        const auto store = [&](FrustumPlane index, const Detail::Coordinates& normal, double offset) {
            const auto world = Detail::RotateToWorld(normal, cameraWorld);
            return CameraPlane(world, offset, eye,
                candidate._planes[static_cast<std::size_t>(index)]);
        };

        const double xOffset = perspective ? projection.m8() : projection.m12();
        const double yOffset = perspective ? projection.m9() : projection.m13();
        const auto side = [&](FrustumPlane index, bool xAxis, double sign, double physical) {
            const double scale = xAxis ? projection.m0() : projection.m5();
            const auto [edge, allowance] = RoundedSide(scale, sign * (xAxis ? xOffset : yOffset), perspective);
            const double boundary = sides ? std::min(edge, perspective
                ? std::nextafter(physical / nearPlane, -std::numeric_limits<double>::infinity()) : physical) : edge;
            return store(index, {xAxis ? sign : 0.0, xAxis ? 0.0 : sign, perspective ? -boundary : 0.0},
                perspective ? allowance : allowance - boundary);
        };
        const FrustumSideExtents physical = sides ? *sides : FrustumSideExtents{};
        if (!side(FrustumPlane::Left, true, 1.0, physical.left) ||
            !side(FrustumPlane::Right, true, -1.0, -physical.right) ||
            !side(FrustumPlane::Bottom, false, 1.0, physical.bottom) ||
            !side(FrustumPlane::Top, false, -1.0, -physical.top))
            return false;

        const bool reversed = mode == DepthMode::ReverseZ;
        double boundary;
        if (!DepthBoundary(projection, nearPlane, true, reversed, boundary) ||
            !store(FrustumPlane::Near, {0, 0, 1}, -boundary))
            return false;
        if (!infiniteFar && (!DepthBoundary(projection, farPlane, false, !reversed, boundary) ||
            !store(FrustumPlane::Far, {0, 0, -1}, boundary)))
            return false;
        candidate._cameraEye = {cameraWorld.m12(), cameraWorld.m13(), cameraWorld.m14()};
        candidate._cameraPlanes = true;
        candidate._roundedBasis = !CardinalBasis(cameraWorld);
        candidate._hasFarPlane = !infiniteFar;
        candidate._valid = true;
        out = candidate;
        return true;
    }

    double Frustum::cameraPlaneError(const Plane& p, double x, double y, double z, double radius) const noexcept
    {
        const double dx = std::abs(x - _cameraEye[0]);
        const double dy = std::abs(y - _cameraEye[1]);
        const double dz = std::abs(z - _cameraEye[2]);
        const double evaluation = 4.0 * doubleUnit * (std::abs(p.normal.x() * x) + std::abs(p.normal.y() * y) +
            std::abs(p.normal.z() * z) + std::abs(p.distance));
        const double normalStorage = (floatUnit / (1.0 - floatUnit) + 2.0 * doubleUnit) * (std::abs(p.normal.x()) * dx +
            std::abs(p.normal.y()) * dy + std::abs(p.normal.z()) * dz) + subnormal * (dx + dy + dz);
        // At most two normalized local axes contribute. Their L1 norm is <= sqrt(2)
        // before rounding, and each unit row has L1 norm <= sqrt(3). The bound of
        // 3 leaves room for rounded row lengths and double construction arithmetic.
        const double basis = _roundedBasis ? (3.0 * floatUnit + 192.0 * doubleUnit) *
            (std::max({dx, dy, dz}) + radius) : 0.0;
        return evaluation + normalStorage + basis + 2.0 * floatUnit * radius;
    }

    bool Frustum::tryContainsPoint(const Vec3& point, bool& out) const noexcept
    {
        if (!_valid || !Finite(point)) return false;
        out = containsPoint(point);
        return true;
    }

    bool Frustum::tryClassifySphere(const Vec3& center, float radius, Containment& out) const noexcept
    {
        if (!_valid || !Finite(center) || !std::isfinite(radius) || radius < 0.0f) return false;
        out = classifySphere(center, radius);
        return true;
    }

    bool Frustum::tryClassifyAabb(const Vec3& minimum, const Vec3& maximum, Containment& out) const noexcept
    {
        if (!_valid || !Finite(minimum) || !Finite(maximum) || minimum.x() > maximum.x() ||
            minimum.y() > maximum.y() || minimum.z() > maximum.z()) return false;
        out = classifyAabb(minimum, maximum);
        return true;
    }

    bool Frustum::containsPoint(const Vec3& point) const noexcept
    {
        if (!_valid || !Finite(point)) return false;
        for (std::size_t i = 0; i < (_hasFarPlane ? 6u : 5u); ++i)
        {
            const Plane& p = _planes[i];
            const double error = _cameraPlanes ? cameraPlaneError(p, point.x(), point.y(), point.z()) : Error(p, point);
            if (Distance(p, point) < -error) return false;
        }
        return true;
    }

    Containment Frustum::classifySphere(const Vec3& center, float radius) const noexcept
    {
        if (!_valid || !Finite(center) || !std::isfinite(radius) || radius < 0.0f) return Containment::Outside;
        bool intersect = false;
        for (std::size_t i = 0; i < (_hasFarPlane ? 6u : 5u); ++i)
        {
            const Plane& p = _planes[i];
            const double d = Distance(p, center);
            const double error = _cameraPlanes ? cameraPlaneError(p, center.x(), center.y(), center.z(), radius)
                : Error(p, center, radius);
            if (d < -radius - error) return Containment::Outside;
            if (d <= radius + error) intersect = true;
        }
        return intersect ? Containment::Intersecting : Containment::Inside;
    }

    Containment Frustum::classifyAabb(const Vec3& minimum, const Vec3& maximum) const noexcept
    {
        if (!_valid || !Finite(minimum) || !Finite(maximum) || minimum.x() > maximum.x() ||
            minimum.y() > maximum.y() || minimum.z() > maximum.z())
            return Containment::Outside;
        const double cx = (static_cast<double>(minimum.x()) + maximum.x()) / 2.0;
        const double cy = (static_cast<double>(minimum.y()) + maximum.y()) / 2.0;
        const double cz = (static_cast<double>(minimum.z()) + maximum.z()) / 2.0;
        const double ex = (static_cast<double>(maximum.x()) - minimum.x()) / 2.0;
        const double ey = (static_cast<double>(maximum.y()) - minimum.y()) / 2.0;
        const double ez = (static_cast<double>(maximum.z()) - minimum.z()) / 2.0;
        const double radius = _cameraPlanes ? std::hypot(ex, ey, ez) : 0.0;
        bool intersect = false;
        for (std::size_t i = 0; i < (_hasFarPlane ? 6u : 5u); ++i)
        {
            const Plane& p = _planes[i];
            const double d = cx*p.normal.x() + cy*p.normal.y() + cz*p.normal.z() + p.distance;
            const double r = ex*std::abs(p.normal.x()) + ey*std::abs(p.normal.y()) + ez*std::abs(p.normal.z());
            const double error = _cameraPlanes ? cameraPlaneError(p, cx, cy, cz, radius)
                : Error(p, Vec3(static_cast<float>(cx), static_cast<float>(cy), static_cast<float>(cz)), r);
            if (d < -r - error) return Containment::Outside;
            if (d <= r + error) intersect = true;
        }
        return intersect ? Containment::Intersecting : Containment::Inside;
    }
}
