//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

//---------------------------------------------------------------------------
// HEADER FILES:
//---------------------------------------------------------------------------

#include "TestSupport.h"
#include "Arcspan/Math.h"

using namespace Arcspan::Math;

//---------------------------------------------------------------------------
// TESTS:
//---------------------------------------------------------------------------

MATH_TEST(Mat4_Default_Constructor)
{

	Mat4 M;

	MATH_CHECK(M[m0] == 0.0f);
	MATH_CHECK(M[m1] == 0.0f);
	MATH_CHECK(M[m2] == 0.0f);
	MATH_CHECK(M[m3] == 0.0f);
	MATH_CHECK(M[m4] == 0.0f);
	MATH_CHECK(M[m5] == 0.0f);
	MATH_CHECK(M[m6] == 0.0f);
	MATH_CHECK(M[m7] == 0.0f);
	MATH_CHECK(M[m8] == 0.0f);
	MATH_CHECK(M[m9] == 0.0f);
	MATH_CHECK(M[m10] == 0.0f);
	MATH_CHECK(M[m11] == 0.0f);
	MATH_CHECK(M[m12] == 0.0f);
	MATH_CHECK(M[m13] == 0.0f);
	MATH_CHECK(M[m14] == 0.0f);
	MATH_CHECK(EqualFloat(M[m15],0.0f));

}

// --- End of File ---
