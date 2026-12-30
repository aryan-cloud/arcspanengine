include(FetchContent)

option(ARCSPAN_BENCHMARK_DIRECTXMATH "Compare against DirectXMath" ON)
option(ARCSPAN_BENCHMARK_GLM "Compare against GLM" ON)

# Keep dependency tests and installation out of engine builds.
set(BUILD_TESTING OFF)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(BENCHMARK_ENABLE_TESTING OFF)
set(BENCHMARK_ENABLE_INSTALL OFF)
set(BENCHMARK_ENABLE_WERROR OFF)
set(ARCSPAN_BENCHMARK_VERSION "1.9.4")
FetchContent_Declare(googlebenchmark
    URL "https://codeload.github.com/google/benchmark/tar.gz/refs/tags/v${ARCSPAN_BENCHMARK_VERSION}"
    URL_HASH SHA256=b334658edd35efcf06a99d9be21e4e93e092bd5f95074c1673d5c8705d95c104
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)
FetchContent_MakeAvailable(googlebenchmark)

set(ARCSPAN_DIRECTXMATH_VERSION "disabled")
if(ARCSPAN_BENCHMARK_DIRECTXMATH)
    set(ARCSPAN_DIRECTXMATH_VERSION "3.20 (oct2024)")
    FetchContent_Declare(directxmath
        URL "https://codeload.github.com/microsoft/DirectXMath/tar.gz/refs/tags/oct2024"
        URL_HASH SHA256=69af50e165e8458b0422068cff24dbdaf7d649c3174f140acbb71c39f3c93716
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE
        SOURCE_SUBDIR Inc
    )
    FetchContent_MakeAvailable(directxmath)
endif()

set(ARCSPAN_GLM_VERSION "disabled")
if(ARCSPAN_BENCHMARK_GLM)
    set(ARCSPAN_GLM_VERSION "1.0.1")
    set(GLM_BUILD_LIBRARY OFF)
    set(GLM_BUILD_TESTS OFF)
    set(GLM_BUILD_INSTALL OFF)
    FetchContent_Declare(glm
        URL "https://codeload.github.com/g-truc/glm/tar.gz/refs/tags/${ARCSPAN_GLM_VERSION}"
        URL_HASH SHA256=9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    )
    FetchContent_MakeAvailable(glm)
endif()

add_subdirectory(Math)
