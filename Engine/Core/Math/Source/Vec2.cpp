#include "Arcspan/Math/Vec2.h"
#include "Arcspan/Math/Util.h"
#include "VectorLength.h"

#include <cmath>

namespace Arcspan::Math
{
    float Vec2::dot(const Vec2& rhs) const noexcept
    {
        return Detail::NarrowFloat(static_cast<double>(_x) * rhs._x + static_cast<double>(_y) * rhs._y);
    }

    float Vec2::cross(const Vec2& rhs) const noexcept
    {
        return Detail::NarrowFloat(static_cast<double>(_x) * rhs._y - static_cast<double>(_y) * rhs._x);
    }

    float Vec2::len() const noexcept
    {
        return Detail::NarrowFloat(std::hypot(static_cast<double>(_x), static_cast<double>(_y)));
    }

    float Vec2::lenSqr() const noexcept
    {
        return dot(*this);
    }

    float Vec2::distance(const Vec2& rhs) const noexcept
    {
        return Detail::NarrowFloat(std::hypot(static_cast<double>(_x) - rhs._x, static_cast<double>(_y) - rhs._y));
    }

    float Vec2::distanceSqr(const Vec2& rhs) const noexcept
    {
        const double dx = static_cast<double>(_x) - rhs._x;
        const double dy = static_cast<double>(_y) - rhs._y;
        return Detail::NarrowFloat(dx * dx + dy * dy);
    }

    Vec2& Vec2::norm() noexcept
    {
        return *this = getNorm();
    }

    Vec2 Vec2::getNorm() const noexcept
    {
        const double scale = Detail::InverseLength(_x, _y);
        if (scale == 0.0)
            return Vec2();
        return Vec2(static_cast<float>(_x * scale), static_cast<float>(_y * scale));
    }

    float Vec2::getAngle(const Vec2& rhs) const noexcept
    {
        if (!std::isfinite(_x) || !std::isfinite(_y) || !std::isfinite(rhs._x) || !std::isfinite(rhs._y) ||
            (_x == 0.0f && _y == 0.0f) || (rhs._x == 0.0f && rhs._y == 0.0f))
            return 0.0f;

        const double dot = static_cast<double>(_x) * rhs._x + static_cast<double>(_y) * rhs._y;
        const double cross = static_cast<double>(_x) * rhs._y - static_cast<double>(_y) * rhs._x;
        return static_cast<float>(std::atan2(std::abs(cross), dot));
    }

    Vec2 Vec2::Lerp(const Vec2& start, const Vec2& end, float t) noexcept
    {
        if (t == 0.0f)
            return start;
        if (t == 1.0f)
            return end;
        return Vec2(
            Detail::NarrowFloat(std::lerp(static_cast<double>(start._x), static_cast<double>(end._x), t)),
            Detail::NarrowFloat(std::lerp(static_cast<double>(start._y), static_cast<double>(end._y), t)));
    }

    bool Vec2::isEqual(const Vec2& rhs, float epsilon) const noexcept
    {
        return Util::isEqual(_x, rhs._x, epsilon) && Util::isEqual(_y, rhs._y, epsilon);
    }

    bool Vec2::isZero(float epsilon) const noexcept
    {
        return Util::isZero(_x, epsilon) && Util::isZero(_y, epsilon);
    }
}
