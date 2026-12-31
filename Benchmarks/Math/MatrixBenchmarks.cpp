#include "BenchmarkData.h"
#include "SIMD/Scalar/Mat4Scalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/Mat4SSE2.h"
#endif

namespace Arcspan::Benchmarks
{
    namespace
    {
        void Mat3Multiply(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return Pair<Mat3>{Mat3(random.matrix()), Mat3(random.matrix())};
            });
            Measure(state, inputs, [](const auto& pair) { return pair.first * pair.second; });
        }
        BENCHMARK(Mat3Multiply)->Name("Arcspan/Mat3/Multiply");

        template<auto Multiply>
        void Mat4Multiply(benchmark::State& state)
        {
            MeasureMat4Products<Multiply>(state, microSize);
        }
        BENCHMARK_TEMPLATE(Mat4Multiply, Math::Detail::Scalar::Mat4Kernel::Multiply)->Name("ArcspanScalar/Mat4/Multiply");
#ifdef ARCSPAN_MATH_HAS_SSE2
        BENCHMARK_TEMPLATE(Mat4Multiply, Math::Detail::SSE2::Mat4Kernel::Multiply)->Name("ArcspanSSE2/Mat4/Multiply");
#endif

        void Mat4Transpose(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) { return random.matrix(); });
            Measure(state, inputs, [](const Mat4& matrix) { return matrix.getT(); });
        }
        BENCHMARK(Mat4Transpose)->Name("Arcspan/Mat4/Transpose");
    }
}
