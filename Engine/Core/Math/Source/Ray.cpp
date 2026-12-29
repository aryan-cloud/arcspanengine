#include "Arcspan/Math/Ray.h"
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

    bool Ray::TryCreate(const Vec3& start, const Vec3& direction, Ray& out) noexcept
    {
        if (!Finite(start) || !Finite(direction) ||
            Detail::InverseLength(direction.x(), direction.y(), direction.z()) == 0.0)
            return false;
        out = Ray{start, direction.getNorm()};
        return true;
    }

    bool Ray::isValid() const noexcept
    {
        if (!Finite(origin) || !Finite(direction))
            return false;
        const double x = direction.x(), y = direction.y(), z = direction.z();
        return std::abs(x*x + y*y + z*z - 1.0) <= 1e-5;
    }

    bool Ray::tryPoint(float distance, Vec3& out) const noexcept
    {
        if (!isValid() || !std::isfinite(distance))
            return false;
        const double x = origin.x() + static_cast<double>(distance) * direction.x();
        const double y = origin.y() + static_cast<double>(distance) * direction.y();
        const double z = origin.z() + static_cast<double>(distance) * direction.z();
        constexpr double max = std::numeric_limits<float>::max();
        if (!(std::abs(x) <= max && std::abs(y) <= max && std::abs(z) <= max))
            return false;
        out = Vec3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
        return true;
    }
}
