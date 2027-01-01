#include "BenchmarkData.h"
#include "SIMD/Scalar/BatchScalar.h"
#include "SIMD/Scalar/Mat4Scalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/BatchSSE2.h"
#include "SIMD/SSE2/Mat4SSE2.h"
#endif

#include <span>
#include <string>
#include <utility>

namespace Arcspan::Benchmarks
{
    namespace
    {
        const std::vector<std::vector<std::int64_t>> batchSizes{{1024, 16384, 65536}};
        const std::vector<std::vector<std::int64_t>> sharedSizes{{16, 17, 256, 1024, 16384, 65536}};
        const std::vector<std::vector<std::int64_t>> pairwiseSizes{{16, 256, 1024, 16384, 65536}};

        template<class T, class Work>
        void MeasureBatch(benchmark::State& state, std::span<const T> input, Work work)
        {
            std::vector<T> results(input.size());
            const std::span<T> output(results);
            for (auto iteration : state)
            {
                benchmark::DoNotOptimize(input.data());
                work(input, output);
                benchmark::DoNotOptimize(output.data());
                benchmark::ClobberMemory();
            }
            RecordWork(state, input.size());
        }

        template<class Shared, class Work>
        void SharedInputs(benchmark::State& state, Work work)
        {
            const Shared shared = [] {
                if constexpr (std::is_same_v<Shared, Quat>)
                    return Quat(2, -3, 7, 5);
                else
                    return Transform(Vec3(2, 3, -7), Quat(2, -3, 7, 5), Vec3(-2, 0.5f, 1.25f));
            }();
            const auto input = MakeInputs(static_cast<std::size_t>(state.range(0)),
                [](Random& random, std::size_t) { return random.vector(); });
            MeasureBatch(state, std::span<const Vec3>(input), [&](auto in, auto out) {
                work(shared, in, out);
            });
        }

        template<auto Operation>
        void SharedLoop(benchmark::State& state)
        {
            using Shared = std::conditional_t<std::is_same_v<decltype(Operation), decltype(&Quat::rotate)>,
                Quat, Transform>;
            SharedInputs<Shared>(state, [](const auto& shared, auto in, auto out) {
                for (std::size_t i = 0; i < in.size(); ++i)
                    out[i] = (shared.*Operation)(in[i]);
            });
        }

        template<class Left, class Right, class Work>
        void PairwiseInputs(benchmark::State& state, Work work)
        {
            const auto count = static_cast<std::size_t>(state.range(0));
            const auto left = MakeInputs(count, [](Random& random, std::size_t) {
                if constexpr (std::is_same_v<Left, Mat4>)
                    return random.matrix();
                else
                    return random.transform();
            });
            const auto right = MakeInputs(count, [](Random& random, std::size_t) {
                if constexpr (std::is_same_v<Right, Mat4>)
                {
                    // Advance past the first matrix of each deterministic pair.
                    (void)random.transform();
                    return random.matrix();
                }
                else
                    return random.vector();
            });
            MeasureBatch(state, std::span<const Right>(right), [&](auto in, auto out) {
                benchmark::DoNotOptimize(left.data());
                work(std::span<const Left>(left), in, out);
            });
        }

        template<class Left, class Right>
        void PairwiseLoop(benchmark::State& state)
        {
            PairwiseInputs<Left, Right>(state, [](auto left, auto right, auto out) {
                for (std::size_t i = 0; i < out.size(); ++i)
                {
                    if constexpr (std::is_same_v<Left, Mat4>)
                        out[i] = left[i] * right[i];
                    else
                        out[i] = left[i].transformPoint(right[i]);
                }
            });
        }

        BENCHMARK_TEMPLATE(SharedLoop, &Transform::transformPoint)
            ->Name("ArcspanLoop/Batch/TransformPointsShared")->ArgsProduct(sharedSizes);
        BENCHMARK_TEMPLATE(SharedLoop, &Transform::transformVector)
            ->Name("ArcspanLoop/Batch/TransformVectorsShared")->ArgsProduct(sharedSizes);
        BENCHMARK_TEMPLATE(SharedLoop, &Transform::transformDirection)
            ->Name("ArcspanLoop/Batch/TransformDirectionsShared")->ArgsProduct(sharedSizes);
        BENCHMARK_TEMPLATE(SharedLoop, &Quat::rotate)
            ->Name("ArcspanLoop/Batch/RotateVectorsShared")->ArgsProduct(sharedSizes);
        BENCHMARK_TEMPLATE(PairwiseLoop, Transform, Vec3)
            ->Name("ArcspanLoop/Batch/TransformPointsPairwise")->ArgsProduct(pairwiseSizes);
        BENCHMARK_TEMPLATE(PairwiseLoop, Mat4, Mat4)
            ->Name("ArcspanLoop/Batch/MultiplyMatricesPairwise")->ArgsProduct(pairwiseSizes);

        template<auto Operation, class... Args>
        void InvokeBatch(Args&&... args)
        {
            if constexpr (std::is_same_v<std::invoke_result_t<decltype(Operation), Args...>, bool>)
                benchmark::DoNotOptimize(Operation(std::forward<Args>(args)...));
            else
                Operation(std::forward<Args>(args)...);
        }

        template<class Shared, auto Operation>
        void SharedBatch(benchmark::State& state)
        {
            SharedInputs<Shared>(state, [](const auto& shared, auto in, auto out) {
                InvokeBatch<Operation>(shared, in, out);
            });
        }

        template<class Left, class Right, auto Operation>
        void PairwiseBatch(benchmark::State& state)
        {
            PairwiseInputs<Left, Right>(state, [](auto left, auto right, auto out) {
                InvokeBatch<Operation>(left, right, out);
            });
        }

        struct PublicBatch
        {
            using SharedTransform = bool (*)(const Transform&, std::span<const Vec3>, std::span<Vec3>) noexcept;
            using PairwiseTransform = bool (*)(std::span<const Transform>, std::span<const Vec3>, std::span<Vec3>) noexcept;
            template<bool IsPoint>
            static constexpr SharedTransform TransformShared = IsPoint
                ? static_cast<SharedTransform>(Batch::TransformPoints) : Batch::TransformVectors;
            static constexpr auto RotateShared = Batch::RotateVectors;
            static constexpr auto TransformPairwise = static_cast<PairwiseTransform>(Batch::TransformPoints);
            static constexpr auto MultiplyMatrices = Batch::MultiplyMatrices;
        };

        template<class Kernel>
        void RegisterBatches(const std::string& prefix)
        {
            benchmark::RegisterBenchmark(prefix + "TransformPointsShared",
                SharedBatch<Transform, Kernel::template TransformShared<true>>)->ArgsProduct(sharedSizes);
            benchmark::RegisterBenchmark(prefix + "TransformVectorsShared",
                SharedBatch<Transform, Kernel::template TransformShared<false>>)->ArgsProduct(sharedSizes);
            benchmark::RegisterBenchmark(prefix + "RotateVectorsShared",
                SharedBatch<Quat, Kernel::RotateShared>)->ArgsProduct(sharedSizes);
            benchmark::RegisterBenchmark(prefix + "TransformPointsPairwise",
                PairwiseBatch<Transform, Vec3, Kernel::TransformPairwise>)->ArgsProduct(pairwiseSizes);
            benchmark::RegisterBenchmark(prefix + "MultiplyMatricesPairwise",
                PairwiseBatch<Mat4, Mat4, Kernel::MultiplyMatrices>)->ArgsProduct(pairwiseSizes);
        }

        template<class Kernel>
        void KernelDirections(const Transform& shared, std::span<const Vec3> input, std::span<Vec3> output)
        {
            Kernel::RotateShared(shared.rotation, input, output);
        }

        const bool batchesRegistered = [] {
            RegisterBatches<PublicBatch>("Arcspan/Batch/");
            benchmark::RegisterBenchmark("Arcspan/Batch/TransformDirectionsShared",
                SharedBatch<Transform, Batch::TransformDirections>)->ArgsProduct(sharedSizes);
            using Scalar = Math::Detail::Scalar::BatchKernel;
            RegisterBatches<Scalar>("ArcspanScalar/Batch/");
            benchmark::RegisterBenchmark("ArcspanScalar/Batch/TransformDirectionsShared",
                SharedBatch<Transform, KernelDirections<Scalar>>)->ArgsProduct(sharedSizes);
#ifdef ARCSPAN_MATH_HAS_SSE2
            using SSE2 = Math::Detail::SSE2::BatchKernel;
            RegisterBatches<SSE2>("ArcspanSSE2/Batch/");
            benchmark::RegisterBenchmark("ArcspanSSE2/Batch/TransformDirectionsShared",
                SharedBatch<Transform, KernelDirections<SSE2>>)->ArgsProduct(sharedSizes);
#endif
            return true;
        }();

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
