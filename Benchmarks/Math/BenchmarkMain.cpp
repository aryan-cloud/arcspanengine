#include <benchmark/benchmark.h>

#include <string_view>

namespace Arcspan::Benchmarks
{
    bool CheckComparisons();
}

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view(argv[1]) == "--check-comparisons")
        return Arcspan::Benchmarks::CheckComparisons() ? 0 : 1;

    benchmark::Initialize(&argc, argv);
    if (benchmark::ReportUnrecognizedArguments(argc, argv))
    {
        benchmark::Shutdown();
        return 1;
    }

    benchmark::AddCustomContext("git_commit", ARCSPAN_BENCHMARK_REVISION);
    benchmark::AddCustomContext("compiler", ARCSPAN_BENCHMARK_COMPILER);
    benchmark::AddCustomContext("build_config", ARCSPAN_BENCHMARK_CONFIGURATION);
    benchmark::AddCustomContext("architecture", ARCSPAN_BENCHMARK_ARCHITECTURE);
    benchmark::AddCustomContext("math_backend", ARCSPAN_BENCHMARK_MATH_BACKEND);
    benchmark::AddCustomContext("google_benchmark", ARCSPAN_BENCHMARK_VERSION);
    benchmark::AddCustomContext("directxmath", ARCSPAN_DIRECTXMATH_VERSION);
    benchmark::AddCustomContext("glm", ARCSPAN_GLM_VERSION);
    const auto matched = benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
    return matched == 0 ? 1 : 0;
}
