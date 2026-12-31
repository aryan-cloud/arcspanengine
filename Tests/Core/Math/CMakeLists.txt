file(GLOB math_test_cases CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Cases/*.cpp")

add_executable(ArcspanMathTests TestMain.cpp ${math_test_cases})
target_include_directories(ArcspanMathTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/Engine/Core/Math/Source")
target_link_libraries(ArcspanMathTests PRIVATE Arcspan::Math)
if(ARCSPAN_MATH_SSE2_AVAILABLE)
    target_compile_definitions(ArcspanMathTests PRIVATE ARCSPAN_MATH_HAS_SSE2=1)
endif()

foreach(case_source IN LISTS math_test_cases)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${case_source}")
    file(STRINGS "${case_source}" declarations REGEX "^MATH_TEST\\([A-Za-z_][A-Za-z_0-9]*\\)$")
    if(NOT declarations)
        message(FATAL_ERROR "Expected a MATH_TEST declaration in ${case_source}")
    endif()

    foreach(declaration IN LISTS declarations)
        string(REGEX REPLACE "^MATH_TEST\\((.*)\\)$" "\\1" case_name "${declaration}")
        add_test(NAME "Math.${case_name}" COMMAND ArcspanMathTests "${case_name}")
    endforeach()
endforeach()
