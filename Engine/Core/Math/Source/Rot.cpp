//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#include "Arcspan/Math/Rot.h"
#include "VectorLength.h"

#include <cmath>
#include <limits>

namespace Arcspan::Math
{
    namespace
    {
        constexpr float orientationSineFloor = 32.0f * std::numeric_limits<float>::epsilon();
        constexpr double unitAxisTolerance = 8.0 * std::numeric_limits<float>::epsilon();

        Vec3 LeastAlignedAxis(const Vec3& direction)
        {
            const float x = std::abs(direction.x());
            const float y = std::abs(direction.y());
            const float z = std::abs(direction.z());
            if (x <= y && x <= z)
                return Vec3(1.0f, 0.0f, 0.0f);
            if (y <= z)
                return Vec3(0.0f, 1.0f, 0.0f);
            return Vec3(0.0f, 0.0f, 1.0f);
        }
    }

    Rot::Rot() : Mat4(Identity) {}

    Rot::Rot(Identity_enum) : Mat4(Identity) {}

    Rot::Rot(const Mat4& matrix) : Mat4(matrix) {}

    Rot::Rot(Rot1 axis, float angle)
    {
        set(axis, angle);
    }

    Rot::Rot(Rot3 order, float xAngle, float yAngle, float zAngle)
    {
        set(order, xAngle, yAngle, zAngle);
    }

    Rot::Rot(Axis mode, const Vec3& axis, float angle)
    {
        set(mode, axis, angle);
    }

    Rot::Rot(Orient mode, const Vec3& forward, const Vec3& up)
    {
        set(mode, forward, up);
    }

    void Rot::set(Identity_enum)
    {
        Mat4::set(Identity);
    }

    void Rot::set(const Rot& rotation)
    {
        Mat4::set(rotation);
    }

    void Rot::set(Rot1 axis, float angle)
    {
        set(Identity);
        if (!std::isfinite(angle))
            return;

        const float cosine = std::cos(angle);
        const float sine = std::sin(angle);
        switch (axis)
        {
        case Rot1::X:
            _m5 = cosine; _m6 = sine;
            _m9 = -sine;  _m10 = cosine;
            break;
        case Rot1::Y:
            _m0 = cosine; _m2 = -sine;
            _m8 = sine;   _m10 = cosine;
            break;
        case Rot1::Z:
            _m0 = cosine; _m1 = sine;
            _m4 = -sine;  _m5 = cosine;
            break;
        }
    }

    void Rot::set(Rot3 order, float xAngle, float yAngle, float zAngle)
    {
        if (!std::isfinite(xAngle) || !std::isfinite(yAngle) || !std::isfinite(zAngle))
        {
            set(Identity);
            return;
        }
        const Rot x(Rot1::X, xAngle);
        const Rot y(Rot1::Y, yAngle);
        const Rot z(Rot1::Z, zAngle);
        switch (order)
        {
        case Rot3::XYZ: Mat4::set(x * y * z); break;
        case Rot3::XZY: Mat4::set(x * z * y); break;
        case Rot3::YXZ: Mat4::set(y * x * z); break;
        case Rot3::YZX: Mat4::set(y * z * x); break;
        case Rot3::ZXY: Mat4::set(z * x * y); break;
        case Rot3::ZYX: Mat4::set(z * y * x); break;
        default: set(Identity); break;
        }
    }

    void Rot::set(Axis mode, const Vec3& axis, float angle)
    {
        const double inverseLength = Detail::InverseLength(axis.x(), axis.y(), axis.z());
        if (!std::isfinite(angle) || inverseLength == 0.0 ||
            (mode != Axis::AxisAngle && mode != Axis::UnitAxisAngle) ||
            (mode == Axis::UnitAxisAngle && std::abs(1.0 / inverseLength - 1.0) > unitAxisTolerance))
        {
            set(Identity);
            return;
        }

        const double x = axis.x() * inverseLength;
        const double y = axis.y() * inverseLength;
        const double z = axis.z() * inverseLength;
        const double c = std::cos(static_cast<double>(angle));
        const double s = std::sin(static_cast<double>(angle));
        const double t = 1.0 - c;

        // Rodrigues' formula in the row-vector convention.
        Mat4::set(
            Vec4(static_cast<float>(c + x*x*t), static_cast<float>(x*y*t + z*s), static_cast<float>(x*z*t - y*s), 0.0f),
            Vec4(static_cast<float>(x*y*t - z*s), static_cast<float>(c + y*y*t), static_cast<float>(y*z*t + x*s), 0.0f),
            Vec4(static_cast<float>(x*z*t + y*s), static_cast<float>(y*z*t - x*s), static_cast<float>(c + z*z*t), 0.0f),
            Vec4(0.0f, 0.0f, 0.0f, 1.0f));
    }

    void Rot::set(Orient mode, const Vec3& forward, const Vec3& up)
    {
        const Vec3 unitForward = forward.getNorm();
        if (unitForward.isZero(0.0f) ||
            (mode != Orient::LocalToWorld && mode != Orient::WorldToLocal))
        {
            set(Identity);
            return;
        }

        Vec3 right = up.getNorm().cross(unitForward);
        if (right.dot(right) <= orientationSineFloor * orientationSineFloor)
            right = LeastAlignedAxis(unitForward).cross(unitForward);
        right.norm();
        const Vec3 correctedUp = unitForward.cross(right).getNorm();
        // The first cross product can lose precision when up is nearly collinear with forward.
        right = correctedUp.cross(unitForward).getNorm();
        Mat4::set(Vec4(right, 0.0f), Vec4(correctedUp, 0.0f), Vec4(unitForward, 0.0f),
            Vec4(0.0f, 0.0f, 0.0f, 1.0f));
        if (mode == Orient::WorldToLocal)
            T();
    }
}
