#include "BenchmarkData.h"

#include <cstdint>

namespace Arcspan::Benchmarks
{
    namespace
    {
        void ContainsPoint(benchmark::State& state)
        {
            Frustum frustum;
            if (!MakeCullingFrustum(frustum))
                return state.SkipWithError("Could not build culling frustum");
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t index) {
                return MakeSphere(random, index).center;
            });
            Measure(state, inputs, [&](const Vec3& point) {
                return static_cast<std::uint8_t>(frustum.containsPoint(point));
            });
        }
        BENCHMARK(ContainsPoint)->Name("Arcspan/Frustum/ContainsPoint");

        void ClassifySphere(benchmark::State& state)
        {
            Frustum frustum;
            if (!MakeCullingFrustum(frustum))
                return state.SkipWithError("Could not build culling frustum");
            Measure(state, MakeInputs(microSize, MakeSphere), [&](const Sphere& sphere) {
                return frustum.classifySphere(sphere.center, sphere.radius);
            });
        }
        BENCHMARK(ClassifySphere)->Name("Arcspan/Frustum/ClassifySphere");

        void ClassifyAabb(benchmark::State& state)
        {
            Frustum frustum;
            if (!MakeCullingFrustum(frustum))
                return state.SkipWithError("Could not build culling frustum");
            Measure(state, MakeInputs(microSize, MakeBox), [&](const Box& box) {
                return frustum.classifyAabb(box.minimum, box.maximum);
            });
        }
        BENCHMARK(ClassifyAabb)->Name("Arcspan/Frustum/ClassifyAabb");
    }
}
