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

MATH_TEST(Mat3_Det)
{

	Vec3 v0(1.0f, 2.0f, 3.0f);
	Vec3 v1(5.0f, 6.0f, 7.0f);
	Vec3 v2(-0.8f, -7.0f, -0.6f);

	Mat3 A(v0, v1, v2);

	MATH_CHECK(A[m0] == 1.0f);
	MATH_CHECK(A[m1] == 2.0f);
	MATH_CHECK(A[m2] == 3.0f);

	MATH_CHECK(A[m4] == 5.0f);
	MATH_CHECK(A[m5] == 6.0f);
	MATH_CHECK(A[m6] == 7.0f);

	MATH_CHECK(A[m8] == -0.8f);
	MATH_CHECK(A[m9] == -7.0f);
	MATH_CHECK(A[m10] == -0.60f);

	const float value = A.det();

	MATH_CHECK(A[m0] == 1.0f);
	MATH_CHECK(A[m1] == 2.0f);
	MATH_CHECK(A[m2] == 3.0f);

	MATH_CHECK(A[m4] == 5.0f);
	MATH_CHECK(A[m5] == 6.0f);
	MATH_CHECK(A[m6] == 7.0f);

	MATH_CHECK(A[m8] == -0.8f);
	MATH_CHECK(A[m9] == -7.0f);
	MATH_CHECK(A[m10] == -0.60f);

	MATH_CHECK(EqualFloat(value, -50.4f));

}

// --- End of File ---
