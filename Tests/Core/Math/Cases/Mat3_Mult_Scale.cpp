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

MATH_TEST(Mat3_Mult_Scale)
{

	Vec3 V0(1.0f, 2.0f, 3.0f);
	Vec3 V1(5.0f, 6.0f, 7.0f);
	Vec3 V2(9.0f, 10.0f, 11.0f);
	Vec3 V3(13.0f, 14.0f, 15.0f);

	Mat3 A(V0, V1, V2);
	Mat3 C;
	const float scale = 10.0f;

	MATH_CHECK(A[m0] == 1.0f);
	MATH_CHECK(A[m1] == 2.0f);
	MATH_CHECK(A[m2] == 3.0f);

	MATH_CHECK(A[m4] == 5.0f);
	MATH_CHECK(A[m5] == 6.0f);
	MATH_CHECK(A[m6] == 7.0f);

	MATH_CHECK(A[m8] == 9.0f);
	MATH_CHECK(A[m9] == 10.0f);
	MATH_CHECK(A[m10] == 11.0f);

	C = A * scale;

	MATH_CHECK(A[m0] == 1.0f);
	MATH_CHECK(A[m1] == 2.0f);
	MATH_CHECK(A[m2] == 3.0f);

	MATH_CHECK(A[m4] == 5.0f);
	MATH_CHECK(A[m5] == 6.0f);
	MATH_CHECK(A[m6] == 7.0f);

	MATH_CHECK(A[m8] == 9.0f);
	MATH_CHECK(A[m9] == 10.0f);
	MATH_CHECK(A[m10] == 11.0f);

	MATH_CHECK(C[m0] == 10.0f);
	MATH_CHECK(C[m1] == 20.0f);
	MATH_CHECK(C[m2] == 30.0f);

	MATH_CHECK(C[m4] == 50.0f);
	MATH_CHECK(C[m5] == 60.0f);
	MATH_CHECK(C[m6] == 70.0f);

	MATH_CHECK(C[m8] == 90.0f);
	MATH_CHECK(C[m9] == 100.0f);
	MATH_CHECK(C[m10] == 110.0f);

}

// ---  End of File ---
