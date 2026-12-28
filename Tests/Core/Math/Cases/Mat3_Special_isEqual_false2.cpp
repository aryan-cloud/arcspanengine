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

MATH_TEST(Mat3_Special_isEqual_false2)
{

	Vec3 V0(1.0f, 2.0f, 3.0f);
	Vec3 V1(5.0f, 6.0f, 7.0f);
	Vec3 V2(9.0f, 10.0f, 11.0f);

	Mat3 A(V0, V1, V2);

	MATH_CHECK(A[m0] == 1.0f);
	MATH_CHECK(A[m1] == 2.0f);
	MATH_CHECK(A[m2] == 3.0f);

	MATH_CHECK(A[m4] == 5.0f);
	MATH_CHECK(A[m5] == 6.0f);
	MATH_CHECK(A[m6] == 7.0f);

	MATH_CHECK(A[m8] == 9.0f);
	MATH_CHECK(A[m9] == 10.0f);
	MATH_CHECK(A[m10] == 11.0f);

	Vec3 V4(20.0f, 21.0f, 22.0f);
	Vec3 V5(24.0f, 25.0f, 26.0f);
	Vec3 V6(28.0f, 29.0f, 30.0f);

	Mat3 B(V4, V5, V6);

	MATH_CHECK(B[m0] == 20.0f);
	MATH_CHECK(B[m1] == 21.0f);
	MATH_CHECK(B[m2] == 22.0f);

	MATH_CHECK(B[m4] == 24.0f);
	MATH_CHECK(B[m5] == 25.0f);
	MATH_CHECK(B[m6] == 26.0f);

	MATH_CHECK(B[m8] == 28.0f);
	MATH_CHECK(B[m9] == 29.0f);
	MATH_CHECK(B[m10] == 30.0f);

	const bool value = A.isEqual(B);

	MATH_CHECK(value == false);

}

// --- End of File ---
