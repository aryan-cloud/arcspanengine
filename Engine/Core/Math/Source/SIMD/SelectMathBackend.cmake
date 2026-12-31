set(ARCSPAN_MATH_BACKEND "AUTO" CACHE STRING "Mat4 multiplication backend (AUTO, SCALAR, or SSE2)")
set_property(CACHE ARCSPAN_MATH_BACKEND PROPERTY STRINGS AUTO SCALAR SSE2)
if(NOT ARCSPAN_MATH_BACKEND MATCHES "^(AUTO|SCALAR|SSE2)$")
    message(FATAL_ERROR "Invalid ARCSPAN_MATH_BACKEND='${ARCSPAN_MATH_BACKEND}'. Choose AUTO, SCALAR, or SSE2.")
endif()

include(CheckCXXSourceCompiles)
block(SCOPE_FOR VARIABLES)
    # Check compiler target macros without linking or running a target executable.
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    check_cxx_source_compiles([=[
        #if (!defined(_M_X64) && !defined(__x86_64__)) || defined(_M_ARM64EC) || defined(__arm64ec__)
        #error SSE2 backend requires an x86-64 target
        #endif
        #include <emmintrin.h>
        __m128i TestSSE2(__m128i a, __m128i b) { return _mm_add_epi32(a, b); }
    ]=] ARCSPAN_MATH_SSE2_AVAILABLE)
endblock()

set(ARCSPAN_MATH_SELECTED_BACKEND "SCALAR")
if(ARCSPAN_MATH_BACKEND STREQUAL "SSE2")
    if(NOT ARCSPAN_MATH_SSE2_AVAILABLE)
        message(FATAL_ERROR "ARCSPAN_MATH_BACKEND=SSE2 requires an x86-64 compilation target with SSE2 intrinsics.")
    endif()
    set(ARCSPAN_MATH_SELECTED_BACKEND "SSE2")
elseif(ARCSPAN_MATH_BACKEND STREQUAL "AUTO" AND ARCSPAN_MATH_SSE2_AVAILABLE)
    set(ARCSPAN_MATH_SELECTED_BACKEND "SSE2")
endif()
message(STATUS "Arcspan Mat4 backend: ${ARCSPAN_MATH_SELECTED_BACKEND} (requested ${ARCSPAN_MATH_BACKEND})")
