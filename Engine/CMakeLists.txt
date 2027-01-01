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

add_library(ArcspanMath STATIC
    Core/Math/Source/Batch.cpp
    Core/Math/Source/Mat3.cpp
    Core/Math/Source/Mat4.cpp
    Core/Math/Source/Mat4Proxy.cpp
    Core/Math/Source/Frustum.cpp
    Core/Math/Source/Plane.cpp
    Core/Math/Source/Quat.cpp
    Core/Math/Source/Projection.cpp
    Core/Math/Source/Ray.cpp
    Core/Math/Source/ScreenRay.cpp
    Core/Math/Source/Rot.cpp
    Core/Math/Source/Scale.cpp
    Core/Math/Source/Trans.cpp
    Core/Math/Source/Transform.cpp
    Core/Math/Source/Trig.cpp
    Core/Math/Source/Util.cpp
    Core/Math/Source/Vec2.cpp
    Core/Math/Source/Vec3.cpp
    Core/Math/Source/Vec3App.cpp
    Core/Math/Source/Vec3Proxy.cpp
    Core/Math/Source/Vec4.cpp
    Core/Math/Source/Vec4Proxy.cpp
    Core/Math/Source/View.cpp
    Core/Math/Source/Viewport.cpp
)
add_library(Arcspan::Math ALIAS ArcspanMath)
target_compile_features(ArcspanMath PUBLIC cxx_std_23)
target_include_directories(ArcspanMath PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Core/Math/Include")
if(ARCSPAN_MATH_SELECTED_BACKEND STREQUAL "SSE2")
    target_compile_definitions(ArcspanMath PRIVATE ARCSPAN_MATH_USE_SSE2=1)
endif()

add_library(ArcspanScene STATIC Scene/Source/TransformHierarchy.cpp Scene/Source/Camera.cpp)
add_library(Arcspan::Scene ALIAS ArcspanScene)
target_compile_features(ArcspanScene PUBLIC cxx_std_23)
target_include_directories(ArcspanScene PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Scene/Include")
target_link_libraries(ArcspanScene PUBLIC Arcspan::Math)

add_library(ArcspanFileSystem STATIC
    Core/FileSystem/FileSystem.cpp
    Core/FileSystem/Windows/File.cpp
)
add_library(Arcspan::FileSystem ALIAS ArcspanFileSystem)
target_compile_features(ArcspanFileSystem PUBLIC cxx_std_23)
target_include_directories(ArcspanFileSystem PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Core/FileSystem/Include")
target_compile_definitions(ArcspanFileSystem PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

add_library(ArcspanPlatform STATIC Platform/Windows/Window.cpp)
add_library(Arcspan::Platform ALIAS ArcspanPlatform)
target_compile_features(ArcspanPlatform PUBLIC cxx_std_23)
target_include_directories(ArcspanPlatform PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Include")
target_compile_definitions(ArcspanPlatform PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_link_libraries(ArcspanPlatform PRIVATE user32)

add_library(ArcspanGraphics STATIC Graphics/D3D12/GraphicsDevice.cpp)
add_library(Arcspan::Graphics ALIAS ArcspanGraphics)
target_compile_features(ArcspanGraphics PUBLIC cxx_std_23)
target_include_directories(ArcspanGraphics PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Graphics/Include")
target_compile_definitions(ArcspanGraphics PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(ArcspanGraphics PRIVATE d3d12 dxgi)
