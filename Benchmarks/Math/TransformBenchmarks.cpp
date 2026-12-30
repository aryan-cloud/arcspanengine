#include "BenchmarkData.h"

namespace Arcspan::Benchmarks
{
    namespace
    {
        void ToMatrix(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) { return random.transform(); });
            Measure(state, inputs, [](const Transform& transform) { return transform.toMatrix(); });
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

        void Compose(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return Pair<Transform>{random.transform(), random.transform()};
            });
            Measure(state, inputs, [](const auto& pair) { return Transform::Compose(pair.first, pair.second); });
        }
        BENCHMARK(Compose)->Name("Arcspan/Transform/Compose");
    }
}
