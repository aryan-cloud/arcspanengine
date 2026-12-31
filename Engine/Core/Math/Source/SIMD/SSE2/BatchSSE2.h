#pragma once

#include "../Scalar/BatchScalar.h"
#include "TransformSSE2.h"

namespace Arcspan::Math::Detail::SSE2
{
    struct BatchKernel : Scalar::BatchKernel
    {
    private:
        struct VectorPair
        {
            __m128d x, y, z;
        };

        static ARCSPAN_MATH_INLINE_KERNEL __m128d Pair(const float& a, const float& b) noexcept
        {
            return _mm_cvtps_pd(_mm_unpacklo_ps(_mm_load_ss(&a), _mm_load_ss(&b)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL VectorPair LoadPair(const Vec3& a, const Vec3& b) noexcept
        {
            return {Pair(a._vx, b._vx), Pair(a._vy, b._vy), Pair(a._vz, b._vz)};
        }

        template<bool IsRotation = false>
        static ARCSPAN_MATH_INLINE_KERNEL __m128 NarrowPair(__m128d value) noexcept
        {
            const __m128d sign = _mm_set1_pd(-0.0);
            // Compare only ordered magnitudes. The conversion still receives the original NaN.
            const __m128d ordered = _mm_andnot_pd(_mm_cmpunord_pd(value, value), value);
            const __m128d magnitude = _mm_andnot_pd(sign, ordered);
            const __m128d limit = _mm_set1_pd(std::numeric_limits<float>::max());
            const __m128d overflow = _mm_cmpgt_pd(magnitude, limit);
            __m128d clamped = _mm_set1_pd(std::numeric_limits<double>::infinity());
            if constexpr (IsRotation)
            {
                const __m128d roundsToLimit = _mm_cmplt_pd(magnitude, _mm_set1_pd(RotatedOverflowMidpoint()));
                clamped = _mm_or_pd(_mm_and_pd(roundsToLimit, limit), _mm_andnot_pd(roundsToLimit, clamped));
            }
            clamped = _mm_or_pd(_mm_and_pd(sign, value), clamped);
            return _mm_cvtpd_ps(_mm_or_pd(_mm_and_pd(overflow, clamped), _mm_andnot_pd(overflow, value)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL void StorePair(__m128 x, __m128 y, __m128 z, Vec3& a, Vec3& b) noexcept
        {
            a._vx = _mm_cvtss_f32(x);
            a._vy = _mm_cvtss_f32(y);
            a._vz = _mm_cvtss_f32(z);
            b._vx = _mm_cvtss_f32(Broadcast<1>(x));
            b._vy = _mm_cvtss_f32(Broadcast<1>(y));
            b._vz = _mm_cvtss_f32(Broadcast<1>(z));
        }

    public:
        template<bool IsPoint>
        static void TransformShared(const Transform& transform, std::span<const Vec3> input,
            std::span<Vec3> output) noexcept
        {
            const auto rows = PrepareTransform<IsPoint>(transform);
            std::size_t i = 0;
            for (; input.size() - i >= 2; i += 2)
            {
                const auto [x, y, z] = LoadPair(input[i], input[i + 1]);
                const auto component = [&](std::size_t column) {
                    const __m128d xy = _mm_add_pd(_mm_mul_pd(x, _mm_set1_pd(rows.r0[column])),
                        _mm_mul_pd(y, _mm_set1_pd(rows.r1[column])));
                    const __m128d xyz = _mm_add_pd(xy, _mm_mul_pd(z, _mm_set1_pd(rows.r2[column])));
                    return NarrowPair(_mm_add_pd(xyz, _mm_set1_pd(rows.translation[column])));
                };
                StorePair(component(0), component(1), component(2), output[i], output[i + 1]);
            }
            if (i < input.size())
                output[i] = Apply(rows, input[i]);
        }

        static void RotateShared(const Quat& q, std::span<const Vec3> input, std::span<Vec3> output) noexcept
        {
            const Rotation rotation = PrepareRotation(q);
            if (rotation.returnsInput())
                return CopyVectors(input, output);
            const __m128d x = _mm_set1_pd(rotation.x), y = _mm_set1_pd(rotation.y);
            const __m128d z = _mm_set1_pd(rotation.z), w = _mm_set1_pd(rotation.w);
            const __m128d length = _mm_set1_pd(rotation.squaredLength), two = _mm_set1_pd(2.0);
            std::size_t i = 0;
            for (; input.size() - i >= 2; i += 2)
            {
                const auto [vx, vy, vz] = LoadPair(input[i], input[i + 1]);
                const __m128d tx = _mm_mul_pd(two, _mm_sub_pd(_mm_mul_pd(y, vz), _mm_mul_pd(z, vy)));
                const __m128d ty = _mm_mul_pd(two, _mm_sub_pd(_mm_mul_pd(z, vx), _mm_mul_pd(x, vz)));
                const __m128d tz = _mm_mul_pd(two, _mm_sub_pd(_mm_mul_pd(x, vy), _mm_mul_pd(y, vx)));
                const auto component = [&](__m128d v, __m128d t, __m128d a, __m128d b, __m128d c, __m128d d) {
                    const __m128d cross = _mm_sub_pd(_mm_mul_pd(a, b), _mm_mul_pd(c, d));
                    return NarrowPair<true>(_mm_add_pd(v, _mm_div_pd(_mm_add_pd(_mm_mul_pd(w, t), cross), length)));
                };
                StorePair(component(vx, tx, y, tz, z, ty), component(vy, ty, z, tx, x, tz),
                    component(vz, tz, x, ty, y, tx), output[i], output[i + 1]);
            }
            if (i < input.size())
                output[i] = Apply(rotation, input[i]);
        }

        static void TransformPairwise(std::span<const Transform> transforms, std::span<const Vec3> input,
            std::span<Vec3> output) noexcept
        {
            for (std::size_t i = 0; i < input.size(); ++i)
                output[i] = TransformKernel::Apply<true>(transforms[i], input[i]);
        }

        static void MultiplyMatrices(std::span<const Mat4> left, std::span<const Mat4> right,
            std::span<Mat4> output) noexcept
        {
            for (std::size_t i = 0; i < output.size(); ++i)
                output[i] = Mat4Kernel::Multiply(left[i], right[i]);
        }
    };
}
