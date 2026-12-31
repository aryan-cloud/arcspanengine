#include "BenchmarkData.h"
#include "SIMD/Scalar/Mat4Scalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/Mat4SSE2.h"
#endif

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
            });
        }
        BENCHMARK(TransformPoints)->Name("Arcspan/Batch/TransformPoints")->ArgsProduct(batchSizes);

        constexpr auto publicMat4Multiply = [](const Mat4& a, const Mat4& b) { return a * b; };

        template<auto Multiply>
        void MultiplyMatrices(benchmark::State& state)
        {
            MeasureMat4Products<Multiply>(state, static_cast<std::size_t>(state.range(0)));
        }
        BENCHMARK_TEMPLATE(MultiplyMatrices, publicMat4Multiply)->Name("Arcspan/Batch/MultiplyMatrices")->ArgsProduct(batchSizes);
        BENCHMARK_TEMPLATE(MultiplyMatrices, Math::Detail::Scalar::Mat4Kernel::Multiply)
            ->Name("ArcspanScalar/Batch/MultiplyMatrices")->ArgsProduct(batchSizes);
#ifdef ARCSPAN_MATH_HAS_SSE2
        BENCHMARK_TEMPLATE(MultiplyMatrices, Math::Detail::SSE2::Mat4Kernel::Multiply)
            ->Name("ArcspanSSE2/Batch/MultiplyMatrices")->ArgsProduct(batchSizes);
#endif

        void RotateVectors(benchmark::State& state)
        {
            const auto inputs = MakeInputs(static_cast<std::size_t>(state.range(0)), [](Random& random, std::size_t) {
                return OrientedVector{random.rotation(), random.vector()};
            });
            Measure(state, inputs, [](const OrientedVector& input) {
                return input.orientation.rotate(input.vector);
            });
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
            });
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
            });
        }
        BENCHMARK(CullAabbs)->Name("Arcspan/Batch/CullAabbs")->ArgsProduct(batchSizes);
    }
}
