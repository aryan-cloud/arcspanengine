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

MATH_TEST(Mat3_Special_Matrix_Identity)
{

	Mat3 A(Identity);

	MATH_CHECK(A[m0] == 1.0f);
	MATH_CHECK(A[m1] == 0.0f);
	MATH_CHECK(A[m2] == 0.0f);

	MATH_CHECK(A[m4] == 0.0f);
	MATH_CHECK(A[m5] == 1.0f);
	MATH_CHECK(A[m6] == 0.0f);

	MATH_CHECK(A[m8] == 0.0f);
	MATH_CHECK(A[m9] == 0.0f);
	MATH_CHECK(A[m10] == 1.0f);

}

// --- End of File ---
