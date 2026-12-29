#include "Arcspan/Math/Plane.h"
#include "VectorLength.h"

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
    }

    bool Plane::TryCreate(const Vec3& normal, float distance, Plane& out) noexcept
    {
        const Plane candidate{normal, distance};
        return candidate.tryNormalize(out);
    }

    bool Plane::TryFromPoint(const Vec3& point, const Vec3& normal, Plane& out) noexcept
    {
        if (!Finite(point) || !Finite(normal))
            return false;
        const double factor = Detail::InverseLength(normal.x(), normal.y(), normal.z());
        if (factor == 0.0)
            return false;
        const Vec3 unit = normal.getNorm();
        const double distance = -(static_cast<double>(unit.x()) * point.x() +
            static_cast<double>(unit.y()) * point.y() + static_cast<double>(unit.z()) * point.z());
        if (!std::isfinite(distance) || std::abs(distance) > std::numeric_limits<float>::max())
            return false;
        out = Plane{unit, static_cast<float>(distance)};
        return true;
    }

    bool Plane::tryNormalize(Plane& out) const noexcept
    {
        if (!Finite(normal) || !std::isfinite(distance))
            return false;
        const double factor = Detail::InverseLength(normal.x(), normal.y(), normal.z());
        const double normalizedDistance = static_cast<double>(distance) * factor;
        if (factor == 0.0 || !std::isfinite(normalizedDistance) ||
            std::abs(normalizedDistance) > std::numeric_limits<float>::max())
            return false;
        const Plane result{Vec3(static_cast<float>(normal.x() * factor), static_cast<float>(normal.y() * factor),
            static_cast<float>(normal.z() * factor)), static_cast<float>(normalizedDistance)};
        out = result;
        return true;
    }

    bool Plane::isValid() const noexcept
    {
        return Finite(normal) && std::isfinite(distance) &&
            Detail::InverseLength(normal.x(), normal.y(), normal.z()) != 0.0;
    }

    float Plane::signedDistance(const Vec3& point) const noexcept
    {
        return Detail::NarrowFloat(static_cast<double>(normal.x()) * point.x() +
            static_cast<double>(normal.y()) * point.y() + static_cast<double>(normal.z()) * point.z() + distance);
    }

    bool Plane::trySignedDistance(const Vec3& point, float& out) const noexcept
    {
        if (!isValid() || !Finite(point))
            return false;
        const float distanceToPoint = signedDistance(point);
        if (!std::isfinite(distanceToPoint))
            return false;
        out = distanceToPoint;
        return true;
    }

    bool Plane::tryClassify(const Vec3& point, float tolerance, PlaneSide& out) const noexcept
    {
        float distanceToPoint;
        if (!std::isfinite(tolerance) || tolerance < 0.0f || !trySignedDistance(point, distanceToPoint))
            return false;
        out = distanceToPoint < -tolerance ? PlaneSide::Negative
            : distanceToPoint > tolerance ? PlaneSide::Positive : PlaneSide::OnPlane;
        return true;
    }

    PlaneSide Plane::classify(const Vec3& point, float tolerance) const noexcept
    {
        const float value = signedDistance(point);
        if (value < -tolerance) return PlaneSide::Negative;
        if (value > tolerance) return PlaneSide::Positive;
        return PlaneSide::OnPlane;
    }
}
