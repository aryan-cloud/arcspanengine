#include "BenchmarkData.h"
#include "SIMD/Scalar/TransformScalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/TransformSSE2.h"
#endif

#include <utility>

namespace Arcspan::Benchmarks
{
    namespace
    {
        auto MatrixInputs()
        {
            return MakeInputs(microSize, [](Random& random, std::size_t) { return random.transform(); });
        }

        void ToMatrix(benchmark::State& state)
        {
            Measure(state, MatrixInputs(), [](const Transform& transform) { return transform.toMatrix(); });
        }
        BENCHMARK(ToMatrix)->Name("Arcspan/Transform/ToMatrix");

        auto TransformInputs()
        {
            return MakeInputs(microSize, [](Random& random, std::size_t) {
                return TransformedPoint{random.transform(), random.vector()};
            });
        }

        void TransformPoint(benchmark::State& state)
        {
            Measure(state, TransformInputs(), [](const TransformedPoint& input) {
                return input.transform.transformPoint(input.point);
            });
        }
        BENCHMARK(TransformPoint)->Name("Arcspan/Transform/Point");

        void TransformDirection(benchmark::State& state)
        {
            Measure(state, TransformInputs(), [](const TransformedPoint& input) {
                return input.transform.transformDirection(input.point);
            });
        }
        BENCHMARK(TransformDirection)->Name("Arcspan/Transform/Direction");

        void TransformVector(benchmark::State& state)
        {
            Measure(state, TransformInputs(), [](const TransformedPoint& input) {
                return input.transform.transformVector(input.point);
            });
        }
        BENCHMARK(TransformVector)->Name("Arcspan/Transform/Vector");

        template<auto Operation>
        void CheckedVector(benchmark::State& state)
        {
            Measure(state, TransformInputs(), [](const TransformedPoint& input) {
                Vec3 output;
                const bool success = (input.transform.*Operation)(input.point, output);
                return std::pair{output, success};
            });
        }
        BENCHMARK_TEMPLATE(CheckedVector, &Transform::tryTransformNormal)->Name("Arcspan/Transform/Normal");
        BENCHMARK_TEMPLATE(CheckedVector, &Transform::tryInverseTransformPoint)->Name("Arcspan/Transform/InversePoint");
        BENCHMARK_TEMPLATE(CheckedVector, &Transform::tryInverseTransformVector)->Name("Arcspan/Transform/InverseVector");

        void InverseMatrix(benchmark::State& state)
        {
            Measure(state, MatrixInputs(), [](const Transform& input) {
                Mat4 output;
                const bool success = input.tryInverseMatrix(output);
                return std::pair{output, success};
            });
        }
        BENCHMARK(InverseMatrix)->Name("Arcspan/Transform/InverseMatrix");

        void Interpolate(benchmark::State& state)
        {
            struct Sample { Transform start, end; float t; };
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return Sample{random.transform(), random.transform(), random.range(0.0f, 1.0f)};
            });
            Measure(state, inputs, [](const Sample& input) {
                return Transform::Interpolate(input.start, input.end, input.t);
            });
        }
        BENCHMARK(Interpolate)->Name("Arcspan/Transform/Interpolate");

        auto ComposeInputs()
        {
            return MakeInputs(microSize, [](Random& random, std::size_t) {
                return Pair<Transform>{random.transform(), random.transform()};
            });
        }

        void Compose(benchmark::State& state)
        {
            Measure(state, ComposeInputs(), [](const auto& pair) { return Transform::Compose(pair.first, pair.second); });
        }
        BENCHMARK(Compose)->Name("Arcspan/Transform/Compose");

        template<class Kernel>
        void KernelToMatrix(benchmark::State& state)
        {
            Measure(state, MatrixInputs(), [](const Transform& input) { return Kernel::ToMatrix(input); });
        }

        template<class Kernel, bool IsPoint>
        void KernelApply(benchmark::State& state)
        {
            Measure(state, TransformInputs(), [](const TransformedPoint& input) {
                return Kernel::template Apply<IsPoint>(input.transform, input.point);
            });
        }

        template<class Kernel>
        void KernelCompose(benchmark::State& state)
        {
            Measure(state, ComposeInputs(), [](const Pair<Transform>& input) {
                return Kernel::Compose(input.first, input.second);
            });
        }

        using ScalarKernel = Math::Detail::Scalar::TransformKernel;
        BENCHMARK_TEMPLATE(KernelToMatrix, ScalarKernel)->Name("ArcspanScalar/Transform/ToMatrix");
        BENCHMARK_TEMPLATE(KernelApply, ScalarKernel, true)->Name("ArcspanScalar/Transform/Point");
        BENCHMARK_TEMPLATE(KernelApply, ScalarKernel, false)->Name("ArcspanScalar/Transform/Vector");
        BENCHMARK_TEMPLATE(KernelCompose, ScalarKernel)->Name("ArcspanScalar/Transform/Compose");

#ifdef ARCSPAN_MATH_HAS_SSE2
        using SSE2Kernel = Math::Detail::SSE2::TransformKernel;
        BENCHMARK_TEMPLATE(KernelToMatrix, SSE2Kernel)->Name("ArcspanSSE2/Transform/ToMatrix");
        BENCHMARK_TEMPLATE(KernelApply, SSE2Kernel, true)->Name("ArcspanSSE2/Transform/Point");
        BENCHMARK_TEMPLATE(KernelApply, SSE2Kernel, false)->Name("ArcspanSSE2/Transform/Vector");
        BENCHMARK_TEMPLATE(KernelCompose, SSE2Kernel)->Name("ArcspanSSE2/Transform/Compose");
#endif
    }
}
