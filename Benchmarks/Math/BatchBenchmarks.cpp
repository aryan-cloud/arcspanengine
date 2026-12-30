#include "BenchmarkData.h"

namespace Arcspan::Benchmarks
{
    namespace
    {
        const std::vector<std::vector<std::int64_t>> batchSizes{{1024, 16384, 65536}};

        void TransformPoints(benchmark::State& state)
        {
            const auto inputs = MakeInputs(static_cast<std::size_t>(state.range(0)), [](Random& random, std::size_t) {
                return TransformedPoint{random.transform(), random.vector()};
            });
            Measure(state, inputs, [](const TransformedPoint& input) {
                return input.transform.transformPoint(input.point);
            }, "s/element");
        }
        BENCHMARK(TransformPoints)->Name("Arcspan/Batch/TransformPoints")->ArgsProduct(batchSizes);

        void MultiplyMatrices(benchmark::State& state)
        {
            const auto inputs = MakeInputs(static_cast<std::size_t>(state.range(0)), [](Random& random, std::size_t) {
                return Pair<Mat4>{random.matrix(), random.matrix()};
            });
            Measure(state, inputs, [](const auto& pair) { return pair.first * pair.second; }, "s/element");
        }
        BENCHMARK(MultiplyMatrices)->Name("Arcspan/Batch/MultiplyMatrices")->ArgsProduct(batchSizes);

        void RotateVectors(benchmark::State& state)
        {
            const auto inputs = MakeInputs(static_cast<std::size_t>(state.range(0)), [](Random& random, std::size_t) {
                return OrientedVector{random.rotation(), random.vector()};
            });
            Measure(state, inputs, [](const OrientedVector& input) {
                return input.orientation.rotate(input.vector);
            }, "s/element");
        }
        BENCHMARK(RotateVectors)->Name("Arcspan/Batch/RotateVectors")->ArgsProduct(batchSizes);

        void CullSpheres(benchmark::State& state)
        {
            Frustum frustum;
            if (!MakeCullingFrustum(frustum))
                return state.SkipWithError("Could not build culling frustum");
            const auto inputs = MakeInputs(static_cast<std::size_t>(state.range(0)), MakeSphere);
            Measure(state, inputs, [&](const Sphere& sphere) {
                return frustum.classifySphere(sphere.center, sphere.radius);
            }, "s/element");
        }
        BENCHMARK(CullSpheres)->Name("Arcspan/Batch/CullSpheres")->ArgsProduct(batchSizes);

        void CullAabbs(benchmark::State& state)
        {
            Frustum frustum;
            if (!MakeCullingFrustum(frustum))
                return state.SkipWithError("Could not build culling frustum");
            const auto inputs = MakeInputs(static_cast<std::size_t>(state.range(0)), MakeBox);
            Measure(state, inputs, [&](const Box& box) {
                return frustum.classifyAabb(box.minimum, box.maximum);
            }, "s/element");
        }
        BENCHMARK(CullAabbs)->Name("Arcspan/Batch/CullAabbs")->ArgsProduct(batchSizes);
    }
}
