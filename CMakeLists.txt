cmake_minimum_required(VERSION 3.25)

project(ArcspanEngine LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

include(Engine/Core/Math/Source/SIMD/SelectMathBackend.cmake)
add_subdirectory(Engine)
add_subdirectory(Sandbox)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(Tests/Core/Memory)
    add_subdirectory(Tests/Core/FileSystem)
    add_subdirectory(Tests/Core/Math)
    add_subdirectory(Tests/Scene)
endif()

option(ARCSPAN_BUILD_BENCHMARKS "Build the Arcspan performance benchmarks" OFF)
if(ARCSPAN_BUILD_BENCHMARKS)
    add_subdirectory(Benchmarks)
endif()
