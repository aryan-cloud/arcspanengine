#pragma once

#include "Arcspan/Math/Transform.h"
#include "QuatSSE2.h"

namespace Arcspan::Math::Detail::SSE2
{
    struct TransformKernel
    {
    private:
        static ARCSPAN_MATH_INLINE_KERNEL __m128 ScaleRow(__m128 row, float scale) noexcept
        {
            // Multiply the structural zero by one even if scale is infinite.
            return _mm_mul_ps(row, _mm_setr_ps(scale, scale, scale, 1.0f));
        }

        static ARCSPAN_MATH_INLINE_KERNEL RotationRows LinearRows(const Transform& transform) noexcept
        {
            const auto [r0, r1, r2] = QuatKernel::ToRotationRows(transform.rotation);
            return {ScaleRow(r0, transform.scale._vx), ScaleRow(r1, transform.scale._vy),
                ScaleRow(r2, transform.scale._vz)};
        }

        static ARCSPAN_MATH_INLINE_KERNEL float Z(__m128 row) noexcept
        {
            return _mm_cvtss_f32(_mm_movehl_ps(row, row));
        }

    public:
        static ARCSPAN_MATH_INLINE_KERNEL Mat4 ToMatrix(const Transform& transform) noexcept
        {
            const auto [r0, r1, r2] = LinearRows(transform);
            const auto& position = transform.position;
            return std::bit_cast<Mat4>(Rows{r0, r1, r2, _mm_setr_ps(position._vx, position._vy, position._vz, 1.0f)});
        }

        template<bool IsPoint>
        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Apply(const Transform& transform, const Vec3& value) noexcept
        {
            const auto [r0, r1, r2] = LinearRows(transform);
            const double x = value._vx, y = value._vy, z = value._vz;
            const auto& position = transform.position;
            const __m128d translation = IsPoint ? _mm_setr_pd(position._vx, position._vy) : _mm_setzero_pd();
            // Accumulate the X and Y outputs side by side. Evaluate Z alone
            // so the fourth lane never participates in non-finite arithmetic.
            const __m128d xy01 = _mm_add_pd(_mm_mul_pd(_mm_set1_pd(x), _mm_cvtps_pd(r0)),
                _mm_mul_pd(_mm_set1_pd(y), _mm_cvtps_pd(r1)));
            const __m128d xy = _mm_add_pd(_mm_add_pd(xy01, _mm_mul_pd(_mm_set1_pd(z), _mm_cvtps_pd(r2))),
                translation);
            const double outZ = x * Z(r0) + y * Z(r1) + z * Z(r2) + (IsPoint ? position._vz : 0.0);
            return Vec3(Vec3::Components{}, NarrowFloat(_mm_cvtsd_f64(xy)),
                NarrowFloat(_mm_cvtsd_f64(_mm_unpackhi_pd(xy, xy))), NarrowFloat(outZ));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Mat4 Compose(const Transform& local, const Transform& parent) noexcept
        {
            return Mat4Kernel::Multiply(ToMatrix(local), ToMatrix(parent));
        }
    };
}
