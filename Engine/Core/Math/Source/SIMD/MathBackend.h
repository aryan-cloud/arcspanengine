#pragma once

#include "Scalar/BatchScalar.h"

#include "Scalar/QuatScalar.h"
#include "Scalar/TransformScalar.h"
#include "Scalar/Vec3Scalar.h"
#include "Scalar/Vec4Scalar.h"

#ifdef ARCSPAN_MATH_USE_SSE2
#include "SSE2/BatchSSE2.h"
#include "SSE2/Mat4SSE2.h"
#include "SSE2/QuatSSE2.h"
#include "SSE2/TransformSSE2.h"
#include "SSE2/Vec3SSE2.h"
#include "SSE2/Vec4SSE2.h"
#else
#include "Scalar/Mat4Scalar.h"
#endif

namespace Arcspan::Math::Detail::MathBackend
{
#ifdef ARCSPAN_MATH_USE_SSE2
    struct BatchKernel : SSE2::BatchKernel
    {
        // Independent transforms still favor the Phase 4 scalar application.
        using Scalar::BatchKernel::TransformPairwise;
    };
    using Mat4Kernel = SSE2::Mat4Kernel;
    // Point and vector application use the shared scalar path. Packed XY
    // accumulation did not consistently beat it at the public API boundary.
    struct TransformKernel : Scalar::TransformKernel
    {
        static ARCSPAN_MATH_INLINE_KERNEL Mat4 ToMatrix(const Transform& transform) noexcept
        {
            return SSE2::TransformKernel::ToMatrix(transform);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Mat4 Compose(const Transform& local, const Transform& parent) noexcept
        {
            return SSE2::TransformKernel::Compose(local, parent);
        }
    };

    // Keep the scalar reduction and vector rotation where packed arithmetic
    // did not improve the public API timings.
    struct QuatKernel : Scalar::QuatKernel
    {
        static ARCSPAN_MATH_INLINE_KERNEL Quat Multiply(const Quat& left, const Quat& right) noexcept
        {
            return SSE2::QuatKernel::Multiply(left, right);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Quat Normalize(const Quat& q) noexcept
        {
            return SSE2::QuatKernel::Normalize(q);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Mat4 ToMatrix(const Quat& q) noexcept
        {
            return SSE2::QuatKernel::ToMatrix(q);
        }
    };

    // Use packed kernels where the public API benefits. Vec3 packing and
    // horizontal reductions can offset the arithmetic savings elsewhere.
    struct Vec3Kernel : Scalar::Vec3Kernel
    {
        static ARCSPAN_MATH_INLINE_KERNEL void TransformInPlace(Vec3& v, const Mat3& m) noexcept
        {
            SSE2::Vec3Kernel::TransformInPlace(v, m);
        }
    };

    struct Vec4Kernel : Scalar::Vec4Kernel
    {
        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Normalize(const Vec4& v) noexcept
        {
            return SSE2::Vec4Kernel::Normalize(v);
        }

        static ARCSPAN_MATH_INLINE_KERNEL Vec4 Transform(const Vec4& v, const Mat4& m) noexcept
        {
            return SSE2::Vec4Kernel::Transform(v, m);
        }
    };

    using Vec4Assignments = SSE2::Vec4Kernel;
#else
    using BatchKernel = Scalar::BatchKernel;
    using Mat4Kernel = Scalar::Mat4Kernel;
    using TransformKernel = Scalar::TransformKernel;
    using QuatKernel = Scalar::QuatKernel;
    using Vec3Kernel = Scalar::Vec3Kernel;
    using Vec4Kernel = Scalar::Vec4Kernel;
    using Vec4Assignments = Scalar::Vec4Kernel;
#endif
}
