set(scene_test_cases TransformHierarchyTests.cpp TransformHierarchyStressTests.cpp CameraTests.cpp CameraPrecisionTests.cpp)

add_executable(ArcspanSceneTests ../Core/Math/TestMain.cpp ${scene_test_cases})
target_include_directories(ArcspanSceneTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../Core/Math")
target_link_libraries(ArcspanSceneTests PRIVATE Arcspan::Scene)

foreach(case_source IN LISTS scene_test_cases)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${case_source}")
    file(STRINGS "${case_source}" declarations REGEX "^MATH_TEST\\([A-Za-z_][A-Za-z_0-9]*\\)$")
    foreach(declaration IN LISTS declarations)
        string(REGEX REPLACE "^MATH_TEST\\((.*)\\)$" "\\1" case_name "${declaration}")
        add_test(NAME "Scene.${case_name}" COMMAND ArcspanSceneTests "${case_name}")
    endforeach()
endforeach()
