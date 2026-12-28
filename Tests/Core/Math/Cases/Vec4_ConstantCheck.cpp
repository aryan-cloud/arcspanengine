//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#include "TestSupport.h"
#include "Arcspan/Math.h"
using namespace Arcspan::Math;

//---------------------------------------------------------------------------
// Sample TESTS:
//---------------------------------------------------------------------------

MATH_TEST(Vec4_ConstantCheck)
{

	MATH_CHECK(Util::isEqual(MATH_PI2, 1.570796f, MATH_TOLERANCE) == true);

}

// ---  End of File ---------------
