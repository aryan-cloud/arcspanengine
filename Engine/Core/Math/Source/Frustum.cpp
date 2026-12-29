#include "Arcspan/Math/Frustum.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Arcspan::Math
{
    namespace
    {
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
            if (Distance(_planes[i], point) < -Error(_planes[i], point)) return false;
        return true;
    }

    Containment Frustum::classifySphere(const Vec3& center, float radius) const noexcept
    {
        if (!_valid || !Finite(center) || !std::isfinite(radius) || radius < 0.0f) return Containment::Outside;
        bool intersect = false;
        for (std::size_t i = 0; i < (_hasFarPlane ? 6u : 5u); ++i)
        {
            const double d = Distance(_planes[i], center), error = Error(_planes[i], center, radius);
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
        bool intersect = false;
        for (std::size_t i = 0; i < (_hasFarPlane ? 6u : 5u); ++i)
        {
            const Plane& p = _planes[i];
            const double d = cx*p.normal.x() + cy*p.normal.y() + cz*p.normal.z() + p.distance;
            const double r = ex*std::abs(p.normal.x()) + ey*std::abs(p.normal.y()) + ez*std::abs(p.normal.z());
            const double error = Error(p, Vec3(static_cast<float>(cx), static_cast<float>(cy), static_cast<float>(cz)), r);
            if (d < -r - error) return Containment::Outside;
            if (d <= r + error) intersect = true;
        }
        return intersect ? Containment::Intersecting : Containment::Inside;
    }
}
