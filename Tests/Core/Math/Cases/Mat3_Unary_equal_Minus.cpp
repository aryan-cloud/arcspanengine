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

MATH_TEST(Mat3_Unary_equal_Minus)
{

	Vec3 V0(30.0f, 29.0f, 28.0f);
	Vec3 V1(26.0f, 25.0f, 24.0f);
	Vec3 V2(22.0f, 21.0f, 20.0f);

	Mat3 A(V0, V1, V2);

	MATH_CHECK(A[m0] == 30.0f);
	MATH_CHECK(A[m1] == 29.0f);
	MATH_CHECK(A[m2] == 28.0f);

	MATH_CHECK(A[m4] == 26.0f);
	MATH_CHECK(A[m5] == 25.0f);
	MATH_CHECK(A[m6] == 24.0f);

	MATH_CHECK(A[m8] == 22.0f);
	MATH_CHECK(A[m9] == 21.0f);
	MATH_CHECK(A[m10] == 20.0f);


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

	B = -A;

	MATH_CHECK(A[m0] == 30.0f);
	MATH_CHECK(A[m1] == 29.0f);
	MATH_CHECK(A[m2] == 28.0f);

	MATH_CHECK(A[m4] == 26.0f);
	MATH_CHECK(A[m5] == 25.0f);
	MATH_CHECK(A[m6] == 24.0f);

	MATH_CHECK(A[m8] == 22.0f);
	MATH_CHECK(A[m9] == 21.0f);
	MATH_CHECK(A[m10] == 20.0f);


	MATH_CHECK(B[m0] == -30.0f);
	MATH_CHECK(B[m1] == -29.0f);
	MATH_CHECK(B[m2] == -28.0f);

	MATH_CHECK(B[m4] == -26.0f);
	MATH_CHECK(B[m5] == -25.0f);
	MATH_CHECK(B[m6] == -24.0f);

	MATH_CHECK(B[m8] == -22.0f);
	MATH_CHECK(B[m9] == -21.0f);
	MATH_CHECK(B[m10] == -20.0f);


}


// ---  End of File ---
