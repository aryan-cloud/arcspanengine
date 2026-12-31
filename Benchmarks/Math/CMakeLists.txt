add_executable(ArcspanMathBenchmarks
    BenchmarkMain.cpp
    ComparisonBenchmarks.cpp
    VectorBenchmarks.cpp
    MatrixBenchmarks.cpp
    QuaternionBenchmarks.cpp
    TransformBenchmarks.cpp
    CameraBenchmarks.cpp
    FrustumBenchmarks.cpp
    BatchBenchmarks.cpp
)
target_compile_features(ArcspanMathBenchmarks PRIVATE cxx_std_23)
target_link_libraries(ArcspanMathBenchmarks PRIVATE Arcspan::Math Arcspan::Scene benchmark::benchmark)
target_include_directories(ArcspanMathBenchmarks PRIVATE "${PROJECT_SOURCE_DIR}/Engine/Core/Math/Source")
target_compile_definitions(ArcspanMathBenchmarks PRIVATE NOMINMAX)
if(ARCSPAN_MATH_SSE2_AVAILABLE)
    target_compile_definitions(ArcspanMathBenchmarks PRIVATE ARCSPAN_MATH_HAS_SSE2=1)
endif()

if(ARCSPAN_BENCHMARK_DIRECTXMATH)
    target_include_directories(ArcspanMathBenchmarks SYSTEM PRIVATE "${directxmath_SOURCE_DIR}/Inc")
    target_compile_definitions(ArcspanMathBenchmarks PRIVATE ARCSPAN_BENCHMARK_DIRECTXMATH=1)
endif()

if(ARCSPAN_BENCHMARK_GLM)
    target_link_libraries(ArcspanMathBenchmarks PRIVATE glm::glm)
    target_compile_definitions(ArcspanMathBenchmarks PRIVATE ARCSPAN_BENCHMARK_GLM=1)
endif()

find_package(Git QUIET)
set(ARCSPAN_BENCHMARK_REVISION "unknown")
if(Git_FOUND)
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        OUTPUT_VARIABLE revision
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE git_result
        ERROR_QUIET
    )
    if(git_result EQUAL 0)
        set(ARCSPAN_BENCHMARK_REVISION "${revision}")
    endif()
endif()

set(benchmark_architecture "${CMAKE_SYSTEM_PROCESSOR}")
if(CMAKE_GENERATOR_PLATFORM)
    set(benchmark_architecture "${CMAKE_GENERATOR_PLATFORM}")
elseif(CMAKE_CXX_COMPILER_ARCHITECTURE_ID)
    set(benchmark_architecture "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}")
endif()

target_compile_definitions(ArcspanMathBenchmarks PRIVATE
    ARCSPAN_BENCHMARK_REVISION="${ARCSPAN_BENCHMARK_REVISION}"
    ARCSPAN_BENCHMARK_COMPILER="${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}"
    ARCSPAN_BENCHMARK_CONFIGURATION="$<CONFIG>"
    ARCSPAN_BENCHMARK_ARCHITECTURE="${benchmark_architecture}"
    ARCSPAN_BENCHMARK_MATH_BACKEND="${ARCSPAN_MATH_SELECTED_BACKEND}"
    ARCSPAN_BENCHMARK_VERSION="${ARCSPAN_BENCHMARK_VERSION}"
    ARCSPAN_DIRECTXMATH_VERSION="${ARCSPAN_DIRECTXMATH_VERSION}"
    ARCSPAN_GLM_VERSION="${ARCSPAN_GLM_VERSION}"
)
