file(GLOB memory_test_cases CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Cases/*.cpp")

add_executable(ArcspanMemoryTests
    TestMain.cpp
    Dog.cpp
    HeapTest.cpp
    MemTest.cpp
    ${memory_test_cases}
)
target_include_directories(ArcspanMemoryTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(ArcspanMemoryTests PRIVATE Arcspan::Memory)

foreach(case_source IN LISTS memory_test_cases)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${case_source}")
    file(STRINGS "${case_source}" declarations REGEX "^MEMORY_TEST\\([A-Za-z_][A-Za-z_0-9]*\\)$")
    list(LENGTH declarations declaration_count)
    if(NOT declaration_count EQUAL 1)
        message(FATAL_ERROR "Expected one MEMORY_TEST declaration in ${case_source}")
    endif()

    string(REGEX REPLACE "^MEMORY_TEST\\((.*)\\)$" "\\1" case_name "${declarations}")
    add_test(NAME "Memory.${case_name}" COMMAND ArcspanMemoryTests "${case_name}")
endforeach()
