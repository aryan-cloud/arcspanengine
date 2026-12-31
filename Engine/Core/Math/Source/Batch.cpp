#include "Arcspan/Math/Batch.h"
#include "SIMD/MathBackend.h"

#include <cstdint>

namespace Arcspan::Math::Batch
{
    namespace
    {
        using Kernel = Detail::MathBackend::BatchKernel;

        template<class Input, class Output>
        bool Overlaps(std::span<const Input> input, std::span<Output> output) noexcept
        {
            if (input.empty() || output.empty())
                return false;
            const auto first = reinterpret_cast<std::uintptr_t>(input.data());
            const auto second = reinterpret_cast<std::uintptr_t>(output.data());
            // Ordered subtraction and division avoid forming a byte end address.
            if (first <= second)
                return (second - first) / sizeof(Input) < input.size();
            return (first - second) / sizeof(Output) < output.size();
        }

        template<class T>
        bool Compatible(std::span<const T> input, std::span<T> output) noexcept
        {
            return input.size() == output.size() &&
                (input.data() == output.data() || !Overlaps(input, output));
        }

        template<bool IsPoint>
        bool TransformShared(const Transform& transform, std::span<const Vec3> input,
            std::span<Vec3> output) noexcept
        {
            if (!Compatible(input, output))
                return false;
            if (!input.empty())
                Kernel::TransformShared<IsPoint>(transform, input, output);
            return true;
        }
    }

    bool TransformPoints(const Transform& transform, std::span<const Vec3> input,
        std::span<Vec3> output) noexcept
    {
        return TransformShared<true>(transform, input, output);
    }

    bool TransformVectors(const Transform& transform, std::span<const Vec3> input,
        std::span<Vec3> output) noexcept
    {
        return TransformShared<false>(transform, input, output);
    }

    bool TransformDirections(const Transform& transform, std::span<const Vec3> input,
        std::span<Vec3> output) noexcept
    {
        return RotateVectors(transform.rotation, input, output);
    }

    bool RotateVectors(const Quat& rotation, std::span<const Vec3> input, std::span<Vec3> output) noexcept
    {
        if (!Compatible(input, output))
            return false;
        if (!input.empty())
            Kernel::RotateShared(rotation, input, output);
        return true;
    }

    bool TransformPoints(std::span<const Transform> transforms, std::span<const Vec3> input,
        std::span<Vec3> output) noexcept
    {
        if (transforms.size() != input.size() || !Compatible(input, output) || Overlaps(transforms, output))
            return false;
        Kernel::TransformPairwise(transforms, input, output);
        return true;
    }

    bool MultiplyMatrices(std::span<const Mat4> left, std::span<const Mat4> right,
        std::span<Mat4> output) noexcept
    {
        if (!Compatible(left, output) || !Compatible(right, output))
            return false;
        Kernel::MultiplyMatrices(left, right, output);
        return true;
    }
}
