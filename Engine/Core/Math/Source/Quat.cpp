#include "Arcspan/Math/Quat.h"
#include "Arcspan/Math/Util.h"
#include "SIMD/MathBackend.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Arcspan::Math
{
    namespace
    {
        using Detail::QuatFromDouble;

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
            const double dot = Detail::Scalar::QuatKernel::Dot(a, b);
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
            return QuatFromDouble(x * scale, y * scale, z * scale, w * scale);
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
        return QuatFromDouble(axis.x() * scale, axis.y() * scale, axis.z() * scale, std::cos(halfAngle));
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
            result = QuatFromDouble((yz - zy) / scale, (zx - xz) / scale, (xy - yx) / scale, scale / 4.0);
        }
        else if (xx >= yy && xx >= zz)
        {
            const double scale = 2.0 * std::sqrt(1.0 + xx - yy - zz);
            result = QuatFromDouble(scale / 4.0, (xy + yx) / scale, (xz + zx) / scale, (yz - zy) / scale);
        }
        else if (yy >= zz)
        {
            const double scale = 2.0 * std::sqrt(1.0 + yy - xx - zz);
            result = QuatFromDouble((xy + yx) / scale, scale / 4.0, (yz + zy) / scale, (zx - xz) / scale);
        }
        else
        {
            const double scale = 2.0 * std::sqrt(1.0 + zz - xx - yy);
            result = QuatFromDouble((xz + zx) / scale, (yz + zy) / scale, scale / 4.0, (xy - yx) / scale);
        }
        out = result.getNorm();
        return true;
    }

    float Quat::dot(const Quat& rhs) const noexcept { return Detail::NarrowFloat(Detail::MathBackend::QuatKernel::Dot(*this, rhs)); }
    float Quat::len() const noexcept { return Detail::NarrowFloat(std::sqrt(Detail::MathBackend::QuatKernel::Dot(*this, *this))); }
    float Quat::lenSqr() const noexcept { return dot(*this); }

    Quat& Quat::norm() noexcept { return *this = getNorm(); }

    Quat Quat::getNorm() const noexcept
    {
        return Detail::MathBackend::QuatKernel::Normalize(*this);
    }

    bool Quat::tryInverse(Quat& out) const noexcept
    {
        const double squaredLength = Detail::MathBackend::QuatKernel::Dot(*this, *this);
        if (squaredLength == 0.0 || !std::isfinite(squaredLength))
            return false;
        const double x = -_x / squaredLength, y = -_y / squaredLength;
        const double z = -_z / squaredLength, w = _w / squaredLength;
        constexpr double limit = std::numeric_limits<float>::max();
        if (std::max({std::abs(x), std::abs(y), std::abs(z), std::abs(w)}) > limit)
            return false;
        out = QuatFromDouble(x, y, z, w);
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
        return Detail::MathBackend::QuatKernel::Multiply(*this, rhs);
    }

    Vec3 Quat::rotate(const Vec3& vector) const noexcept
    {
        return Detail::MathBackend::QuatKernel::Rotate(*this, vector);
    }

    Mat4 Quat::toMatrix() const noexcept
    {
        return Detail::MathBackend::QuatKernel::ToMatrix(*this);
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
        const Quat a = QuatFromDouble(_x * lhsScale, _y * lhsScale, _z * lhsScale, _w * lhsScale);
        const Quat b = QuatFromDouble(rhs._x * rhsScale, rhs._y * rhsScale, rhs._z * rhsScale, rhs._w * rhsScale);
        return a.isEqual(b, epsilon) || a.isEqual(-b, epsilon);
    }
}
