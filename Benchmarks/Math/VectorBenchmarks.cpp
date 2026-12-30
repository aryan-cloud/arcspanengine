#include "BenchmarkData.h"

namespace Arcspan::Benchmarks
{
    namespace
    {
        void Vec3Add(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return Pair<Vec3>{random.vector(), random.vector()};
            });
            Measure(state, inputs, [](const auto& pair) { return pair.first + pair.second; });
        }
        BENCHMARK(Vec3Add)->Name("Arcspan/Vec3/Add");

        void Vec3Scale(benchmark::State& state)
        {
            struct Input { Vec3 vector; float scale; };
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return Input{random.vector(), random.range(0.4f, 3.0f)};
            });
            Measure(state, inputs, [](const Input& input) { return input.vector * input.scale; });
        }
        BENCHMARK(Vec3Scale)->Name("Arcspan/Vec3/Scale");

        auto Vec4Pairs()
        {
            return MakeInputs(microSize, [](Random& random, std::size_t) {
                return Pair<Vec4>{random.vector4(), random.vector4()};
            });
        }

        void Vec4Add(benchmark::State& state)
        {
            Measure(state, Vec4Pairs(), [](const auto& pair) { return pair.first + pair.second; });
        }
        BENCHMARK(Vec4Add)->Name("Arcspan/Vec4/Add");

        void Vec4Dot(benchmark::State& state)
        {
            Measure(state, Vec4Pairs(), [](const auto& pair) { return pair.first.dot(pair.second); });
        }
        BENCHMARK(Vec4Dot)->Name("Arcspan/Vec4/Dot");
    }
}
