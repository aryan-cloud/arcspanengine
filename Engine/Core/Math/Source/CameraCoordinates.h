#pragma once

#include "Arcspan/Math/Viewport.h"

namespace Arcspan::Math { struct OrthographicDesc; }

namespace Arcspan::Math::Detail
{
    struct Coordinates
    {
        double x, y, z;
    };

    inline Coordinates Widen(const Vec3& value) noexcept
    {
        return {value.x(), value.y(), value.z()};
    }

    inline Coordinates Eye(const Mat4& cameraWorld) noexcept
    {
        return {cameraWorld.m12(), cameraWorld.m13(), cameraWorld.m14()};
    }

    inline Coordinates RotateToWorld(const Coordinates& v, const Mat4& pose) noexcept
    {
        return {
            v.x * pose.m0() + v.y * pose.m4() + v.z * pose.m8(),
            v.x * pose.m1() + v.y * pose.m5() + v.z * pose.m9(),
            v.x * pose.m2() + v.y * pose.m6() + v.z * pose.m10()
        };
    }

    inline double Dot(const Coordinates& a, const Coordinates& b) noexcept
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    bool ValidProjection(const Mat4& projection) noexcept;
    bool ValidOrthographic(const OrthographicDesc& projection) noexcept;
    bool ValidCameraWorld(const Mat4& pose) noexcept;
    Coordinates ScreenToNdc(const Vec2& screen, const Viewport& viewport, double depth) noexcept;
    bool TryHomogeneous(const Coordinates& point, const Mat4& matrix, Coordinates& out) noexcept;
    bool TryNarrow(const Coordinates& point, Vec3& out) noexcept;
}
