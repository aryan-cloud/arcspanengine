#pragma once

#include <Arcspan/Math.h>
#include <benchmark/benchmark.h>

#include "SIMD/Mat4Representation.h"

#include <cstddef>
#include <cstdint>
#include <random>
#include <type_traits>
#include <vector>

namespace Arcspan::Benchmarks
{
    using namespace Math;

    inline constexpr std::size_t microSize = 64;

    template<class T>
    struct Pair
    {
        T first, second;
    };

    class Random
    {
    public:
        float range(float low, float high)
        {
            const float fraction = static_cast<float>(_engine() >> 8) / 16777216.0f;
            return low + (high - low) * fraction;
        }

        unsigned index(unsigned count)
        {
            return static_cast<unsigned>((static_cast<std::uint64_t>(_engine()) * count) >> 32);
        }

        Vec3 vector(float low = -8.0f, float high = 8.0f)
        {
            const float x = range(low, high), y = range(low, high), z = range(low, high);
            return Vec3(x, y, z);
        }

        Vec4 vector4()
        {
            const Vec3 xyz = vector();
            return Vec4(xyz, range(-8, 8));
        }

        Quat rotation()
        {
            const Vec3 angles = vector(-2.5f, 2.5f);
            return Quat(Rot3::XYZ, angles.x(), angles.y(), angles.z());
        }

        Transform transform()
        {
            const Vec3 position = vector();
            const Quat orientation = rotation();
            return Transform(position, orientation, vector(0.65f, 1.5f));
        }

        Mat4 matrix() { return transform().toMatrix(); }

    private:
        std::mt19937 _engine{0x41726373u};
    };

    template<class Generate>
    auto MakeInputs(std::size_t count, Generate generate)
    {
        using Input = std::invoke_result_t<Generate, Random&, std::size_t>;
        std::vector<Input> inputs;
        inputs.reserve(count);
        Random random;
        for (std::size_t index = 0; index < count; ++index)
            inputs.push_back(generate(random, index));
        return inputs;
    }

    inline void RecordWork(benchmark::State& state, std::size_t itemsPerIteration)
    {
        const auto items = state.iterations() * static_cast<benchmark::IterationCount>(itemsPerIteration);
        state.SetItemsProcessed(items);
        state.counters["s/op"] = benchmark::Counter(static_cast<double>(items),
            benchmark::Counter::kIsRate | benchmark::Counter::kInvert);
    }

    // Each pass consumes independent inputs and writes a native result array.
    // Escape both buffers once per pass so iteration overhead is amortized.
    template<class Input, class Operation>
    void Measure(benchmark::State& state, const std::vector<Input>& inputs, Operation operation)
    {
        using Output = std::invoke_result_t<Operation, const Input&>;
        std::vector<Output> outputs(inputs.size());
        const Input* source = inputs.data();
        Output* destination = outputs.data();
        const auto size = inputs.size();
        for (auto iteration : state)
        {
            benchmark::DoNotOptimize(source);
            for (std::size_t index = 0; index < size; ++index)
                destination[index] = operation(source[index]);
            benchmark::DoNotOptimize(destination);
            benchmark::ClobberMemory();
        }
        RecordWork(state, size);
    }

    template<auto Multiply>
    struct Mat4Product
    {
        // Both direct kernels must reach the timed loop through the same boundary.
        ARCSPAN_MATH_INLINE_KERNEL Mat4 operator()(const Pair<Mat4>& pair) const
        {
            return Multiply(pair.first, pair.second);
        }
    };

    template<auto Multiply>
    void MeasureMat4Products(benchmark::State& state, std::size_t count)
    {
        const auto inputs = MakeInputs(count, [](Random& random, std::size_t) {
            return Pair<Mat4>{random.matrix(), random.matrix()};
        });
        Measure(state, inputs, Mat4Product<Multiply>{});
    }

    inline constexpr Viewport viewport{32, 24, 1920, 1080, 0.1f, 0.95f};

    struct OrientedVector { Quat orientation; Vec3 vector; };
    struct TransformedPoint { Transform transform; Vec3 point; };
    struct Sphere { Vec3 center; float radius; };
    struct Box { Vec3 minimum, maximum; };

    // Stable face and containment mix. Bounds vary independently of whether
    // they are comfortably inside, crossing a face, or separated from it.
    inline Vec3 CullingCenter(Random& random, const Vec3& halfExtent)
    {
        const float x = random.range(-40, 40), y = random.range(-24, 24), z = random.range(8, 110);
        const unsigned classification = random.index(3);
        if (classification == 0)
            return Vec3(x, y, z);
        const unsigned face = random.index(6);
        const float direction = face % 2 == 0 ? -1.0f : 1.0f;
        const float offset = classification == 1 ? random.range(-0.6f, 0.6f) : random.range(1.4f, 3.0f);
        switch (face / 2)
        {
        case 0: return Vec3(direction * (48 + offset * halfExtent.x()), y, z);
        case 1: return Vec3(x, direction * (32 + offset * halfExtent.y()), z);
        default: return Vec3(x, y, (face == 4 ? 1.0f : 120.0f) + direction * offset * halfExtent.z());
        }
    }

    inline Sphere MakeSphere(Random& random, std::size_t)
    {
        const float radius = random.range(0.5f, 2.5f);
        return {CullingCenter(random, Vec3(radius, radius, radius)), radius};
    }

    inline Box MakeBox(Random& random, std::size_t)
    {
        const Vec3 extent = random.vector(0.5f, 2.5f);
        const Vec3 center = CullingCenter(random, extent);
        return {center - extent, center + extent};
    }

    inline bool MakeCullingFrustum(Frustum& out)
    {
        const OrthographicDesc desc{-48, 48, -32, 32, 1, 120};
        Mat4 projection, pose;
        return TryOrthographic(desc, projection) && TryCameraWorld(Vec3(), Quat(), pose) &&
            Frustum::TryFromCamera(projection, pose, desc.nearPlane, desc.farPlane, desc.depthMode, false,
                {desc.left, desc.right, desc.bottom, desc.top}, out);
    }
}
