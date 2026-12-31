#pragma once

#include "../Scalar/QuatScalar.h"
#include "Mat4SSE2.h"
#include "VectorOps.h"

namespace Arcspan::Math::Detail::SSE2
{
    struct RotationRows
    {
        __m128 r0, r1, r2;
    };

    struct QuatKernel
    {
    private:
        static ARCSPAN_MATH_INLINE_KERNEL __m128d Low(__m128 q) noexcept { return _mm_cvtps_pd(q); }
        static ARCSPAN_MATH_INLINE_KERNEL __m128d High(__m128 q) noexcept { return _mm_cvtps_pd(_mm_movehl_ps(q, q)); }

        static ARCSPAN_MATH_INLINE_KERNEL __m128 NarrowProduct(__m128d value) noexcept
        {
            // Match NarrowFloat even between FLT_MAX and the overflow midpoint.
            const __m128d signBit = _mm_set1_pd(-0.0);
            const __m128d magnitude = _mm_andnot_pd(signBit, value);
            const __m128d overflow = _mm_cmpgt_pd(magnitude, _mm_set1_pd(std::numeric_limits<float>::max()));
            const __m128d infinity = _mm_or_pd(_mm_and_pd(signBit, value),
                _mm_set1_pd(std::numeric_limits<double>::infinity()));
            return _mm_cvtpd_ps(_mm_or_pd(_mm_andnot_pd(overflow, value), _mm_and_pd(overflow, infinity)));
        }

    public:
        static ARCSPAN_MATH_INLINE_KERNEL double Dot(const Quat& a, const Quat& b) noexcept
        {
            const auto left = std::bit_cast<__m128>(a), right = std::bit_cast<__m128>(b);
            const __m128d xy = _mm_mul_pd(Low(left), Low(right));
            const __m128d zw = _mm_mul_pd(High(left), High(right));
            const __m128d sumXY = _mm_add_sd(xy, _mm_unpackhi_pd(xy, xy));
            return _mm_cvtsd_f64(_mm_add_sd(_mm_add_sd(sumXY, zw), _mm_unpackhi_pd(zw, zw)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Quat Multiply(const Quat& a, const Quat& b) noexcept
        {
            const auto left = std::bit_cast<__m128>(a), right = std::bit_cast<__m128>(b);
            const __m128d aXY = Low(left), aZW = High(left);
            const __m128d bXY = Low(right), bZW = High(right);
            const __m128d bX = _mm_unpacklo_pd(bXY, bXY), bY = _mm_unpackhi_pd(bXY, bXY);
            const __m128d bZ = _mm_unpacklo_pd(bZW, bZW), bW = _mm_unpackhi_pd(bZW, bZW);
            const __m128d negateLow = _mm_setr_pd(-0.0, 0.0);
            const __m128d negateHigh = _mm_setr_pd(0.0, -0.0);

            // Each pair accumulates the original bw, bx, by, bz terms in order.
            // Sign flips turn mixed lane subtractions into additions.
            __m128d xy = _mm_mul_pd(bW, aXY);
            xy = _mm_add_pd(xy, _mm_xor_pd(_mm_mul_pd(bX, _mm_shuffle_pd(aZW, aZW, 1)), negateHigh));
            xy = _mm_add_pd(xy, _mm_mul_pd(bY, aZW));
            xy = _mm_add_pd(xy, _mm_xor_pd(_mm_mul_pd(bZ, _mm_shuffle_pd(aXY, aXY, 1)), negateLow));

            __m128d zw = _mm_mul_pd(bW, aZW);
            zw = _mm_add_pd(zw, _mm_xor_pd(_mm_mul_pd(bX, _mm_shuffle_pd(aXY, aXY, 1)), negateHigh));
            zw = _mm_sub_pd(zw, _mm_mul_pd(bY, aXY));
            zw = _mm_add_pd(zw, _mm_xor_pd(_mm_mul_pd(bZ, _mm_shuffle_pd(aZW, aZW, 1)), negateHigh));
            return std::bit_cast<Quat>(_mm_movelh_ps(NarrowProduct(xy), NarrowProduct(zw)));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Quat Normalize(const Quat& q) noexcept
        {
            const double scale = InverseLength(q.x(), q.y(), q.z(), q.w());
            if (scale == 0.0)
                return Quat();
            // Once scaled, all four components are bounded by one.
            return std::bit_cast<Quat>(ApplyInverseLength(std::bit_cast<__m128>(q), scale));
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec3 Rotate(const Quat& q, const Vec3& v) noexcept
        {
            const double squaredLength = Dot(q, q);
            if (!std::isfinite(squaredLength) || (q.x() == 0.0f && q.y() == 0.0f && q.z() == 0.0f))
                return v;

            const double x = q.x(), y = q.y(), z = q.z(), w = q.w();
            const double vx = v._vx, vy = v._vy, vz = v._vz;
            const __m128d yz = _mm_setr_pd(y, z), zx = _mm_setr_pd(z, x);
            const __m128d two = _mm_set1_pd(2.0);
            const __m128d tXY = _mm_mul_pd(two, _mm_sub_pd(
                _mm_mul_pd(yz, _mm_setr_pd(vz, vx)), _mm_mul_pd(zx, _mm_setr_pd(vy, vz))));
            const double tz = 2.0 * (x * vy - y * vx);

            const __m128d secondCross = _mm_sub_pd(
                _mm_mul_pd(yz, _mm_unpacklo_pd(_mm_set_sd(tz), tXY)),
                _mm_mul_pd(zx, _mm_shuffle_pd(tXY, _mm_set_sd(tz), 1)));
            const __m128d xy = _mm_add_pd(_mm_setr_pd(vx, vy), _mm_div_pd(
                _mm_add_pd(_mm_mul_pd(_mm_set1_pd(w), tXY), secondCross), _mm_set1_pd(squaredLength)));
            const double ty = _mm_cvtsd_f64(_mm_unpackhi_pd(tXY, tXY));
            const double tx = _mm_cvtsd_f64(tXY);
            const double rotatedZ = vz + (w * tz + (x * ty - y * tx)) / squaredLength;
            return Vec3(Vec3::Components{}, NarrowRotatedComponent(_mm_cvtsd_f64(xy)),
                NarrowRotatedComponent(_mm_cvtsd_f64(_mm_unpackhi_pd(xy, xy))), NarrowRotatedComponent(rotatedZ));
        }

        static ARCSPAN_MATH_INLINE_KERNEL RotationRows ToRotationRows(const Quat& q) noexcept
        {
            const double scale = InverseLength(q.x(), q.y(), q.z(), q.w());
            if (scale == 0.0)
                return {_mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
                    _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)};

            const auto raw = std::bit_cast<__m128>(q);
            const __m128d factor = _mm_set1_pd(scale);
            const __m128d xy = _mm_mul_pd(Low(raw), factor), zw = _mm_mul_pd(High(raw), factor);
            const __m128d z = _mm_unpacklo_pd(zw, zw), w = _mm_unpackhi_pd(zw, zw);
            const __m128d one = _mm_set1_pd(1.0), two = _mm_set1_pd(2.0);
            const __m128d xxYY = _mm_mul_pd(xy, xy);
            const __m128d yyXX = _mm_shuffle_pd(xxYY, xxYY, 1);
            const __m128d diag01 = _mm_sub_pd(one, _mm_mul_pd(two, _mm_add_pd(yyXX, _mm_mul_pd(z, z))));
            const __m128d diag2 = _mm_sub_sd(one, _mm_mul_sd(two, _mm_add_sd(xxYY, yyXX)));
            const __m128d xyProduct = _mm_mul_pd(_mm_unpacklo_pd(xy, xy), _mm_unpackhi_pd(xy, xy));
            const __m128d wzProduct = _mm_mul_pd(w, z);
            const __m128d offDiagonal = _mm_mul_pd(two, _mm_add_pd(xyProduct, _mm_xor_pd(wzProduct, _mm_setr_pd(0.0, -0.0))));
            const __m128d xzYZ = _mm_mul_pd(xy, z);
            const __m128d wyWX = _mm_mul_pd(w, _mm_shuffle_pd(xy, xy, 1));
            const __m128d col2 = _mm_mul_pd(two, _mm_add_pd(xzYZ, _mm_xor_pd(wyWX, _mm_setr_pd(-0.0, 0.0))));
            const __m128d row2 = _mm_mul_pd(two, _mm_add_pd(xzYZ, _mm_xor_pd(wyWX, _mm_setr_pd(0.0, -0.0))));

            const __m128d zero = _mm_setzero_pd();
            return {
                _mm_movelh_ps(_mm_cvtpd_ps(_mm_unpacklo_pd(diag01, offDiagonal)), _mm_cvtpd_ps(_mm_unpacklo_pd(col2, zero))),
                _mm_movelh_ps(_mm_cvtpd_ps(_mm_unpackhi_pd(offDiagonal, diag01)), _mm_cvtpd_ps(_mm_unpackhi_pd(col2, zero))),
                _mm_movelh_ps(_mm_cvtpd_ps(row2), _mm_cvtpd_ps(_mm_unpacklo_pd(diag2, zero)))
            };
        }

        static ARCSPAN_MATH_INLINE_KERNEL Mat4 ToMatrix(const Quat& q) noexcept
        {
            const auto [r0, r1, r2] = ToRotationRows(q);
            return std::bit_cast<Mat4>(Rows{r0, r1, r2, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)});
        }
    };
}
