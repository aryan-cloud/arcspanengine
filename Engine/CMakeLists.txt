add_library(ArcspanMemory STATIC
    Core/Memory/Block.cpp
    Core/Memory/GlobalNew.cpp
    Core/Memory/Heap.cpp
    Core/Memory/HeapFixed.cpp
    Core/Memory/Mem.cpp
)

add_library(Arcspan::Memory ALIAS ArcspanMemory)

target_compile_features(ArcspanMemory PUBLIC cxx_std_23)
target_include_directories(ArcspanMemory PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Core/Memory")
target_compile_definitions(ArcspanMemory PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX)
