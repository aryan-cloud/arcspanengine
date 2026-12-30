#include "BenchmarkData.h"

namespace Arcspan::Benchmarks
{
    namespace
    {
        void Normalize(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                const Quat orientation = random.rotation();
                return orientation * random.range(0.5f, 3.0f);
            });
            Measure(state, inputs, [](const Quat& q) { return q.getNorm(); });
        }
        BENCHMARK(Normalize)->Name("Arcspan/Quat/Normalize");

        void RotateVector(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return OrientedVector{random.rotation(), random.vector()};
            });
            Measure(state, inputs, [](const OrientedVector& input) { return input.orientation.rotate(input.vector); });
        }
        BENCHMARK(RotateVector)->Name("Arcspan/Quat/RotateVector");

        void RotateVectorDependent(benchmark::State& state)
        {
            Random random;
            const Vec3 seed = random.vector();
            const auto rotations = MakeInputs(microSize, [](Random& rng, std::size_t) { return rng.rotation(); });
            const Quat* source = rotations.data();
            for (auto iteration : state)
            {
                Vec3 result = seed;
                benchmark::DoNotOptimize(result);
                benchmark::DoNotOptimize(source);
                for (std::size_t index = 0; index < rotations.size(); ++index)
                    result = source[index].rotate(result);
                benchmark::DoNotOptimize(result);
            }
            RecordWork(state, rotations.size(), "s/op");
        }
        BENCHMARK(RotateVectorDependent)->Name("Arcspan/Quat/RotateVectorDependent");

        void ToMatrix(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) { return random.rotation(); });
            Measure(state, inputs, [](const Quat& q) { return q.toMatrix(); });
        }
        BENCHMARK(ToMatrix)->Name("Arcspan/Quat/ToMatrix");

        void Slerp(benchmark::State& state)
        {
            struct Input { Quat start, end; float t; };
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return Input{random.rotation(), random.rotation(), random.range(0.05f, 0.95f)};
            });
            Measure(state, inputs, [](const Input& input) { return Quat::Slerp(input.start, input.end, input.t); });
        }
        BENCHMARK(Slerp)->Name("Arcspan/Quat/Slerp");
    }
}
