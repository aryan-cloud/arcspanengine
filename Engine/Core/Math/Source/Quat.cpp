#include "Arcspan/Math/Quat.h"
#include "Arcspan/Math/Util.h"
#include "VectorLength.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Arcspan::Math
{
    namespace
    {
        double Dot(const Quat& a, const Quat& b) noexcept
        {
            return static_cast<double>(a.x()) * b.x() + static_cast<double>(a.y()) * b.y() +
                static_cast<double>(a.z()) * b.z() + static_cast<double>(a.w()) * b.w();
        }

        Quat FromDouble(double x, double y, double z, double w) noexcept
        {
            return Quat(Detail::NarrowFloat(x), Detail::NarrowFloat(y), Detail::NarrowFloat(z), Detail::NarrowFloat(w));
        }

        Quat Interpolate(Quat a, Quat b, double t, bool spherical) noexcept
        {
            if (!std::isfinite(t) || t <= 0.0)
                return a.getNorm();
            if (t >= 1.0)
                return b.getNorm();

            double aScale = Detail::InverseLength(a.x(), a.y(), a.z(), a.w());
            double bScale = Detail::InverseLength(b.x(), b.y(), b.z(), b.w());
            if (aScale == 0.0)
            {
                a = Quat();
                aScale = 1.0;
            }
            if (bScale == 0.0)
            {
                b = Quat();
                bScale = 1.0;
            }

            // Inspect the raw dot product before rounding any normalized components.
            const double dot = Dot(a, b);
            const double cosine = std::abs(dot) * aScale * bScale;
            if (dot < 0.0)
                bScale = -bScale;

            double aWeight = 1.0 - t;
            double bWeight = t;
            if (spherical && cosine < 0.9995)
            {
                const double angle = std::acos(std::clamp(cosine, 0.0, 1.0));
                const double inverseSine = 1.0 / std::sin(angle);
                aWeight = std::sin(aWeight * angle) * inverseSine;
                bWeight = std::sin(bWeight * angle) * inverseSine;
            }

            aWeight *= aScale;
            bWeight *= bScale;
            const double x = aWeight * a.x() + bWeight * b.x();
            const double y = aWeight * a.y() + bWeight * b.y();
            const double z = aWeight * a.z() + bWeight * b.z();
            const double w = aWeight * a.w() + bWeight * b.w();
            const double scale = Detail::InverseLength(x, y, z, w);
            return FromDouble(x * scale, y * scale, z * scale, w * scale);
        }

        float NarrowRotatedComponent(double value) noexcept
        {
            constexpr float limit = std::numeric_limits<float>::max();
            const double magnitude = std::abs(value);
            if (magnitude > limit)
            {
                // Use the IEEE float overflow midpoint. Values just above FLT_MAX
                // can still round to FLT_MAX, including double roundoff at the boundary.
                constexpr int halfUlpExponent = std::numeric_limits<float>::max_exponent
                    - std::numeric_limits<float>::digits - 1;
                if (magnitude < limit + std::ldexp(1.0, halfUlpExponent))
                    return value < 0.0 ? -limit : limit;
            }
            return Detail::NarrowFloat(value);
        }
    }

    Quat::Quat(const Vec3& vector, float scalar) noexcept : Quat(vector.x(), vector.y(), vector.z(), scalar) {}

    Quat::Quat(Rot1 axis, float angle) noexcept
    {
        switch (axis)
        {
        case Rot1::X: *this = FromAxisAngle(Vec3(1.0f, 0.0f, 0.0f), angle); break;
        case Rot1::Y: *this = FromAxisAngle(Vec3(0.0f, 1.0f, 0.0f), angle); break;
        case Rot1::Z: *this = FromAxisAngle(Vec3(0.0f, 0.0f, 1.0f), angle); break;
        }
    }

    Quat::Quat(Rot3 order, float xAngle, float yAngle, float zAngle) noexcept
    {
        if (!std::isfinite(xAngle) || !std::isfinite(yAngle) || !std::isfinite(zAngle))
            return;
        const Quat x(Rot1::X, xAngle), y(Rot1::Y, yAngle), z(Rot1::Z, zAngle);
        switch (order)
        {
        case Rot3::XYZ: *this = (x * y * z).getNorm(); break;
        case Rot3::XZY: *this = (x * z * y).getNorm(); break;
        case Rot3::YXZ: *this = (y * x * z).getNorm(); break;
        case Rot3::YZX: *this = (y * z * x).getNorm(); break;
        case Rot3::ZXY: *this = (z * x * y).getNorm(); break;
        case Rot3::ZYX: *this = (z * y * x).getNorm(); break;
        }
    }

    Quat Quat::FromAxisAngle(const Vec3& axis, float angle) noexcept
    {
        const double inverseLength = Detail::InverseLength(axis.x(), axis.y(), axis.z());
        if (inverseLength == 0.0 || !std::isfinite(angle))
            return Quat();
        const double halfAngle = 0.5 * angle;
        const double scale = std::sin(halfAngle) * inverseLength;
        return FromDouble(axis.x() * scale, axis.y() * scale, axis.z() * scale, std::cos(halfAngle));
    }

    bool Quat::tryFromMatrix(const Mat4& matrix, Quat& out) noexcept
    {
        if (!matrix.isRotation(1e-5f))
            return false;

        const double xx = matrix.m0(), xy = matrix.m1(), xz = matrix.m2();
        const double yx = matrix.m4(), yy = matrix.m5(), yz = matrix.m6();
        const double zx = matrix.m8(), zy = matrix.m9(), zz = matrix.m10();
        const double trace = xx + yy + zz;
        Quat result;
        // Choose a large component as the divisor. Skew differences use the row-vector signs.
        if (trace > 0.0)
        {
            const double scale = 2.0 * std::sqrt(1.0 + trace);
            result = FromDouble((yz - zy) / scale, (zx - xz) / scale, (xy - yx) / scale, scale / 4.0);
        }
        else if (xx >= yy && xx >= zz)
        {
            const double scale = 2.0 * std::sqrt(1.0 + xx - yy - zz);
            result = FromDouble(scale / 4.0, (xy + yx) / scale, (xz + zx) / scale, (yz - zy) / scale);
        }
        else if (yy >= zz)
        {
            const double scale = 2.0 * std::sqrt(1.0 + yy - xx - zz);
            result = FromDouble((xy + yx) / scale, scale / 4.0, (yz + zy) / scale, (zx - xz) / scale);
        }
        else
        {
            const double scale = 2.0 * std::sqrt(1.0 + zz - xx - yy);
            result = FromDouble((xz + zx) / scale, (yz + zy) / scale, scale / 4.0, (xy - yx) / scale);
        }
        out = result.getNorm();
        return true;
    }

    float Quat::dot(const Quat& rhs) const noexcept { return Detail::NarrowFloat(Dot(*this, rhs)); }
    float Quat::len() const noexcept { return Detail::NarrowFloat(std::sqrt(Dot(*this, *this))); }
    float Quat::lenSqr() const noexcept { return dot(*this); }

    Quat& Quat::norm() noexcept { return *this = getNorm(); }

    Quat Quat::getNorm() const noexcept
    {
        const double scale = Detail::InverseLength(_x, _y, _z, _w);
        return scale == 0.0 ? Quat() : FromDouble(_x * scale, _y * scale, _z * scale, _w * scale);
    }

    bool Quat::tryInverse(Quat& out) const noexcept
    {
        const double squaredLength = Dot(*this, *this);
        if (squaredLength == 0.0 || !std::isfinite(squaredLength))
            return false;
        const double x = -_x / squaredLength, y = -_y / squaredLength;
        const double z = -_z / squaredLength, w = _w / squaredLength;
        constexpr double limit = std::numeric_limits<float>::max();
        if (std::max({std::abs(x), std::abs(y), std::abs(z), std::abs(w)}) > limit)
            return false;
        out = FromDouble(x, y, z, w);
        return true;
    }

    Quat Quat::getInv() const
    {
        Quat result;
        if (!tryInverse(result))
            throw std::domain_error("Quat cannot be inverted");
        return result;
    }

    Quat& Quat::inv()
    {
        return *this = getInv();
    }

    Quat Quat::operator*(const Quat& rhs) const noexcept
    {
        // Hamilton(rhs, lhs) matches lhs.toMatrix() * rhs.toMatrix().
        const double ax = _x, ay = _y, az = _z, aw = _w;
        const double bx = rhs._x, by = rhs._y, bz = rhs._z, bw = rhs._w;
        return FromDouble(
            bw * ax + bx * aw + by * az - bz * ay,
            bw * ay - bx * az + by * aw + bz * ax,
            bw * az + bx * ay - by * ax + bz * aw,
            bw * aw - bx * ax - by * ay - bz * az);
    }

    Vec3 Quat::rotate(const Vec3& vector) const noexcept
    {
        const double squaredLength = Dot(*this, *this);
        if (!std::isfinite(squaredLength) || (_x == 0.0f && _y == 0.0f && _z == 0.0f))
            return vector;
        const double x = _x, y = _y, z = _z, w = _w;
        const double vx = vector.x(), vy = vector.y(), vz = vector.z();
        const double tx = 2.0 * (y * vz - z * vy);
        const double ty = 2.0 * (z * vx - x * vz);
        const double tz = 2.0 * (x * vy - y * vx);
        return Vec3(NarrowRotatedComponent(vx + (w * tx + (y * tz - z * ty)) / squaredLength),
            NarrowRotatedComponent(vy + (w * ty + (z * tx - x * tz)) / squaredLength),
            NarrowRotatedComponent(vz + (w * tz + (x * ty - y * tx)) / squaredLength));
    }

    Mat4 Quat::toMatrix() const noexcept
    {
        const double scale = Detail::InverseLength(_x, _y, _z, _w);
        if (scale == 0.0)
            return Mat4(Identity);
        const double x = _x * scale, y = _y * scale, z = _z * scale, w = _w * scale;
        const double xx = x * x, yy = y * y, zz = z * z;
        const double xy = x * y, xz = x * z, yz = y * z;
        const double wx = w * x, wy = w * y, wz = w * z;
        return Mat4(
            Vec4(static_cast<float>(1.0 - 2.0 * (yy + zz)), static_cast<float>(2.0 * (xy + wz)), static_cast<float>(2.0 * (xz - wy)), 0.0f),
            Vec4(static_cast<float>(2.0 * (xy - wz)), static_cast<float>(1.0 - 2.0 * (xx + zz)), static_cast<float>(2.0 * (yz + wx)), 0.0f),
            Vec4(static_cast<float>(2.0 * (xz + wy)), static_cast<float>(2.0 * (yz - wx)), static_cast<float>(1.0 - 2.0 * (xx + yy)), 0.0f),
            Vec4(0.0f, 0.0f, 0.0f, 1.0f));
    }

    Rot Quat::toRot() const noexcept { return Rot(toMatrix()); }

    Quat Quat::Nlerp(const Quat& start, const Quat& end, float t) noexcept
    {
        return Interpolate(start, end, t, false);
    }

    Quat Quat::Slerp(const Quat& start, const Quat& end, float t) noexcept
    {
        return Interpolate(start, end, t, true);
    }

    bool Quat::isIdentity(float epsilon) const noexcept { return isSameRotation(Quat(), epsilon); }

    bool Quat::isNormalized(float epsilon) const noexcept
    {
        const float length = len();
        return std::isfinite(length) && std::isfinite(epsilon) && Util::isOne(length, epsilon);
    }

    bool Quat::isEqual(const Quat& rhs, float epsilon) const noexcept
    {
        return Util::isEqual(_x, rhs._x, epsilon) && Util::isEqual(_y, rhs._y, epsilon) &&
            Util::isEqual(_z, rhs._z, epsilon) && Util::isEqual(_w, rhs._w, epsilon);
    }

    bool Quat::isSameRotation(const Quat& rhs, float epsilon) const noexcept
    {
        const double lhsScale = Detail::InverseLength(_x, _y, _z, _w);
        const double rhsScale = Detail::InverseLength(rhs._x, rhs._y, rhs._z, rhs._w);
        if (lhsScale == 0.0 || rhsScale == 0.0)
            return false;
        const Quat a = FromDouble(_x * lhsScale, _y * lhsScale, _z * lhsScale, _w * lhsScale);
        const Quat b = FromDouble(rhs._x * rhsScale, rhs._y * rhsScale, rhs._z * rhsScale, rhs._w * rhsScale);
        return a.isEqual(b, epsilon) || a.isEqual(-b, epsilon);
    }
}
