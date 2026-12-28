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

MATH_TEST(Mat3_Special_isIdentity_true)
{

	Vec3 V0(1.0f, 0.0f, 0.0f);
	Vec3 V1(0.0f, 1.0f, 0.0f);
	Vec3 V2(0.0f, 0.0f, 1.0f);


	Mat3 A(V0, V1, V2);

	MATH_CHECK(A[m0] == 1.0f);
	MATH_CHECK(A[m1] == 0.0f);
	MATH_CHECK(A[m2] == 0.0f);

	MATH_CHECK(A[m4] == 0.0f);
	MATH_CHECK(A[m5] == 1.0f);
	MATH_CHECK(A[m6] == 0.0f);

	MATH_CHECK(A[m8] == 0.0f);
	MATH_CHECK(A[m9] == 0.0f);
	MATH_CHECK(A[m10] == 1.0f);

	const bool value = A.isIdentity();

	MATH_CHECK(value == true);

}


// ---  End of File ---
