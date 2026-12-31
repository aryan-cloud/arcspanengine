#pragma once

// Keep a private kernel at the same call boundary as the original body.
#if defined(_MSC_VER)
#define ARCSPAN_MATH_INLINE_KERNEL __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define ARCSPAN_MATH_INLINE_KERNEL inline __attribute__((always_inline))
#else
#define ARCSPAN_MATH_INLINE_KERNEL inline
#endif
