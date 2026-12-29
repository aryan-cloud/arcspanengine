#pragma once

#include "Rot.h"

namespace Arcspan::Math
{
    class alignas(16) Quat final
    {
    public:
        constexpr Quat() noexcept = default;
        explicit constexpr Quat(Identity_enum) noexcept {}
        explicit constexpr Quat(float x, float y, float z, float w) noexcept : _x(x), _y(y), _z(z), _w(w) {}
        Quat(const Vec3& vector, float scalar) noexcept;
        Quat(Rot1 axis, float angle) noexcept;
        Quat(Rot3 order, float xAngle, float yAngle, float zAngle) noexcept;

        [[nodiscard]] static Quat FromAxisAngle(const Vec3& axis, float angle) noexcept;
        // Accepts a pure proper rotation within 1e-5f. Leaves out unchanged on failure.
        [[nodiscard]] static bool tryFromMatrix(const Mat4& matrix, Quat& out) noexcept;

        constexpr float x() const noexcept { return _x; }
        constexpr float y() const noexcept { return _y; }
        constexpr float z() const noexcept { return _z; }
        constexpr float w() const noexcept { return _w; }
        constexpr void x(float value) noexcept { _x = value; }
        constexpr void y(float value) noexcept { _y = value; }
        constexpr void z(float value) noexcept { _z = value; }
        constexpr void w(float value) noexcept { _w = value; }
        constexpr void set(float x, float y, float z, float w) noexcept { *this = Quat(x, y, z, w); }

        [[nodiscard]] float dot(const Quat& rhs) const noexcept;
        [[nodiscard]] float len() const noexcept;
        [[nodiscard]] float lenSqr() const noexcept;
        // Zero and non-finite inputs normalize to identity.
        Quat& norm() noexcept;
        [[nodiscard]] Quat getNorm() const noexcept;
        [[nodiscard]] constexpr Quat conjugate() const noexcept { return Quat(-_x, -_y, -_z, _w); }
        // Input and output may alias. Failure leaves out unchanged.
        [[nodiscard]] bool tryInverse(Quat& out) const noexcept;
        // Throws std::domain_error on failure.
        [[nodiscard]] Quat getInv() const;
        Quat& inv();

        // For rotations, lhs * rhs applies lhs first. Arithmetic never normalizes.
        [[nodiscard]] Quat operator*(const Quat& rhs) const noexcept;
        Quat& operator*=(const Quat& rhs) noexcept { return *this = *this * rhs; }
        constexpr Quat operator*(float scale) const noexcept { return Quat(_x * scale, _y * scale, _z * scale, _w * scale); }
        friend constexpr Quat operator*(float scale, const Quat& q) noexcept { return q * scale; }
        constexpr Quat& operator*=(float scale) noexcept { return *this = *this * scale; }
        constexpr Quat operator+(const Quat& rhs) const noexcept { return Quat(_x + rhs._x, _y + rhs._y, _z + rhs._z, _w + rhs._w); }
        constexpr Quat operator-(const Quat& rhs) const noexcept { return Quat(_x - rhs._x, _y - rhs._y, _z - rhs._z, _w - rhs._w); }
        constexpr Quat operator-() const noexcept { return Quat(-_x, -_y, -_z, -_w); }

        // Rotation operations normalize finite nonzero inputs and use identity otherwise.
        [[nodiscard]] Vec3 rotate(const Vec3& vector) const noexcept;
        [[nodiscard]] Mat4 toMatrix() const noexcept;
        [[nodiscard]] Rot toRot() const noexcept;
        // Both use the shortest path and clamp finite t to [0, 1]. Non-finite t selects start.
        [[nodiscard]] static Quat Nlerp(const Quat& start, const Quat& end, float t) noexcept;
        [[nodiscard]] static Quat Slerp(const Quat& start, const Quat& end, float t) noexcept;

        [[nodiscard]] bool isIdentity(float epsilon = MATH_TOLERANCE) const noexcept;
        [[nodiscard]] bool isNormalized(float epsilon = MATH_TOLERANCE) const noexcept;
        [[nodiscard]] bool isEqual(const Quat& rhs, float epsilon = MATH_TOLERANCE) const noexcept;
        // Compares normalized components up to sign. Invalid inputs have no equivalent rotation.
        [[nodiscard]] bool isSameRotation(const Quat& rhs, float epsilon = MATH_TOLERANCE) const noexcept;

    private:
        float _x = 0.0f;
        float _y = 0.0f;
        float _z = 0.0f;
        float _w = 1.0f;
    };
}
