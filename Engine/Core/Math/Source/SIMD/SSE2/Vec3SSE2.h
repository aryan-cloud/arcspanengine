#pragma once

#include "../VectorRepresentation.h"
#include "../../VectorLength.h"
#include "Arcspan/Math/Mat3.h"
#include "VectorOps.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace Arcspan::Math::Detail::SSE2
{
    struct Vec3Kernel
    {
    private:
        static ARCSPAN_MATH_INLINE_KERNEL __m128 Load3(const Vec3& v) noexcept
        {
            static_assert(offsetof(Vec3, _vx) == 0 && offsetof(Vec3, _vy) == 4 && offsetof(Vec3, _vz) == 8);
            std::int64_t xy;
            std::memcpy(&xy, &v, sizeof(xy));
            return _mm_movelh_ps(_mm_castsi128_ps(_mm_cvtsi64_si128(xy)), _mm_set_ss(v._vz));
        }

        static ARCSPAN_MATH_INLINE_KERNEL void Store3(Vec3& result, __m128 v) noexcept
        {
            const std::int64_t xy = _mm_cvtsi128_si64(_mm_castps_si128(v));
            std::memcpy(static_cast<void*>(&result), &xy, sizeof(xy));
            result._vz = _mm_cvtss_f32(Broadcast<2>(v));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Result3(__m128 v) noexcept
        {
            Vec3 result(Vec3::Components{}, 0, 0, 0);
            Store3(result, v);
            return result;
        }

        template<int Lane>
        static inline __m128 Broadcast3(__m128 row) noexcept
        {
            // Keep lane three zero even if the broadcast value is infinite.
            return _mm_shuffle_ps(row, row, _MM_SHUFFLE(3, Lane, Lane, Lane));
        }

        static inline float LengthRegister(__m128 a) noexcept
        {
            return std::sqrt(SumProducts<3>(_mm_mul_ps(a, a)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL __m128 TransformRegister(const Vec3& v, const Mat3& m) noexcept
        {
            const __m128 a = Load3(v);
            const __m128 row0 = _mm_setr_ps(m._m0, m._m1, m._m2, 0.0f);
            const __m128 row1 = _mm_setr_ps(m._m4, m._m5, m._m6, 0.0f);
            const __m128 row2 = _mm_setr_ps(m._m8, m._m9, m._m10, 0.0f);
            const __m128 xy = _mm_add_ps(_mm_mul_ps(Broadcast3<0>(a), row0), _mm_mul_ps(Broadcast3<1>(a), row1));
            return _mm_add_ps(xy, _mm_mul_ps(Broadcast3<2>(a), row2));
        }

    public:
        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Add(const Vec3& a, const Vec3& b) noexcept
        {
            return Result3(_mm_add_ps(Load3(a), Load3(b)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Subtract(const Vec3& a, const Vec3& b) noexcept
        {
            return Result3(_mm_sub_ps(Load3(a), Load3(b)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Scale(const Vec3& v, float scale) noexcept
        {
            return Result3(_mm_mul_ps(Load3(v), Broadcast3<0>(_mm_set_ss(scale))));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 ScaleLeft(const Vec3& v, float scale) noexcept
        {
            return Result3(_mm_mul_ps(Broadcast3<0>(_mm_set_ss(scale)), Load3(v)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Negate(const Vec3& v) noexcept
        {
            return Result3(_mm_xor_ps(Load3(v), _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0.0f)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Dot(const Vec3& a, const Vec3& b) noexcept
        {
            return SumProducts<3>(_mm_mul_ps(Load3(a), Load3(b)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Cross(const Vec3& a, const Vec3& b) noexcept
        {
            constexpr int yzx = _MM_SHUFFLE(3, 0, 2, 1);
            const __m128 left = Load3(a), right = Load3(b);
            const __m128 zxy = _mm_sub_ps(_mm_mul_ps(left, _mm_shuffle_ps(right, right, yzx)),
                _mm_mul_ps(_mm_shuffle_ps(left, left, yzx), right));
            return Result3(_mm_shuffle_ps(zxy, zxy, yzx));
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Length(float x, float y, float z) noexcept
        {
            return LengthRegister(_mm_setr_ps(x, y, z, 0.0f));
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Length(const Vec3& v) noexcept
        {
            return LengthRegister(Load3(v));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Normalize(const Vec3& v) noexcept
        {
            const double inverse = InverseLength(v._vx, v._vy, v._vz);
            if (inverse == 0.0)
                return Vec3(Vec3::Components{}, 0, 0, 0);
            return Result3(ApplyInverseLength(Load3(v), inverse));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Transform(const Vec3& v, const Mat3& m) noexcept
        {
            return Result3(TransformRegister(v, m));
        }

        static ARCSPAN_MATH_INLINE_KERNEL void TransformInPlace(Vec3& v, const Mat3& m) noexcept
        {
            Store3(v, TransformRegister(v, m));
        }
    };
}
