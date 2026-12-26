cmake_minimum_required(VERSION 3.25)

project(ArcspanEngine LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(Engine)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(Tests/Core/Memory)
endif()
