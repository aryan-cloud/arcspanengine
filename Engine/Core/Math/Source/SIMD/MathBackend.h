#pragma once

#ifdef ARCSPAN_MATH_USE_SSE2
#include "SSE2/Mat4SSE2.h"
#include "SSE2/Vec3SSE2.h"
#include "SSE2/Vec4SSE2.h"
namespace Arcspan::Math::Detail { namespace MathBackend = SSE2; }
#else
#include "Scalar/Mat4Scalar.h"
#include "Scalar/Vec3Scalar.h"
#include "Scalar/Vec4Scalar.h"
namespace Arcspan::Math::Detail { namespace MathBackend = Scalar; }
#endif
