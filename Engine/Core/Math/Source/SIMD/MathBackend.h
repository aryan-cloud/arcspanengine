#pragma once

#ifdef ARCSPAN_MATH_USE_SSE2
#include "SSE2/Mat4SSE2.h"
namespace Arcspan::Math::Detail { using MathBackend = SSE2::Mat4Kernel; }
#else
#include "Scalar/Mat4Scalar.h"
namespace Arcspan::Math::Detail { using MathBackend = Scalar::Mat4Kernel; }
#endif
