#include "BenchmarkData.h"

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

        void Mat4Transpose(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) { return random.matrix(); });
            Measure(state, inputs, [](const Mat4& matrix) { return matrix.getT(); });
        }
        BENCHMARK(Mat4Transpose)->Name("Arcspan/Mat4/Transpose");
    }
}
