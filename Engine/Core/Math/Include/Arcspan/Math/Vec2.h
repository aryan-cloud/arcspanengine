#pragma once

#include "Constants.h"
#include "Enum.h"

namespace Arcspan::Math
{
    class Vec2 final
    {
    public:
        constexpr Vec2() noexcept = default;
        constexpr Vec2(float x, float y) noexcept : _x(x), _y(y) {}

        constexpr float x() const noexcept { return _x; }
        constexpr float y() const noexcept { return _y; }
        constexpr void x(float value) noexcept { _x = value; }
        constexpr void y(float value) noexcept { _y = value; }
        constexpr void set(float x, float y) noexcept { _x = x; _y = y; }

        constexpr float& operator[](x_enum) noexcept { return _x; }
        constexpr float& operator[](y_enum) noexcept { return _y; }
        constexpr float operator[](x_enum) const noexcept { return _x; }
        constexpr float operator[](y_enum) const noexcept { return _y; }

        constexpr Vec2 operator+() const noexcept { return *this; }
        constexpr Vec2 operator-() const noexcept { return Vec2(-_x, -_y); }
        constexpr Vec2 operator+(const Vec2& rhs) const noexcept { return Vec2(_x + rhs._x, _y + rhs._y); }
        constexpr Vec2 operator-(const Vec2& rhs) const noexcept { return Vec2(_x - rhs._x, _y - rhs._y); }
        constexpr Vec2 operator*(float scale) const noexcept { return Vec2(_x * scale, _y * scale); }
        friend constexpr Vec2 operator*(float scale, const Vec2& vector) noexcept { return vector * scale; }
        constexpr Vec2& operator+=(const Vec2& rhs) noexcept { return *this = *this + rhs; }
        constexpr Vec2& operator-=(const Vec2& rhs) noexcept { return *this = *this - rhs; }
        constexpr Vec2& operator*=(float scale) noexcept { return *this = *this * scale; }

        [[nodiscard]] float dot(const Vec2& rhs) const noexcept;
        [[nodiscard]] float cross(const Vec2& rhs) const noexcept;
        [[nodiscard]] float len() const noexcept;
        [[nodiscard]] float lenSqr() const noexcept;
        [[nodiscard]] float distance(const Vec2& rhs) const noexcept;
        [[nodiscard]] float distanceSqr(const Vec2& rhs) const noexcept;

        // A zero or non-finite input normalizes to zero.
        Vec2& norm() noexcept;
        [[nodiscard]] Vec2 getNorm() const noexcept;
        // Returns the unsigned angle in radians, or zero for an undefined angle.
        [[nodiscard]] float getAngle(const Vec2& rhs) const noexcept;
        [[nodiscard]] static Vec2 Lerp(const Vec2& start, const Vec2& end, float t) noexcept;

        [[nodiscard]] bool isEqual(const Vec2& rhs, float epsilon = MATH_TOLERANCE) const noexcept;
        [[nodiscard]] bool isZero(float epsilon = MATH_TOLERANCE) const noexcept;

    private:
        float _x = 0.0f;
        float _y = 0.0f;
    };
}
