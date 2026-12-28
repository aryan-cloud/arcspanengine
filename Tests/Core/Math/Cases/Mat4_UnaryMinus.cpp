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

MATH_TEST(Mat4_UnaryMinus)
{

	Vec4 V0(30.0f, 29.0f, 28.0f, 27.0f);
	Vec4 V1(26.0f, 25.0f, 24.0f, 23.0f);
	Vec4 V2(22.0f, 21.0f, 20.0f, 19.0f);
	Vec4 V3(18.0f, 17.0f, 16.0f, 15.0f);

	Mat4 A(V0, V1, V2, V3);

	MATH_CHECK(A[m0] == 30.0f);
	MATH_CHECK(A[m1] == 29.0f);
	MATH_CHECK(A[m2] == 28.0f);
	MATH_CHECK(A[m3] == 27.0f);
	MATH_CHECK(A[m4] == 26.0f);
	MATH_CHECK(A[m5] == 25.0f);
	MATH_CHECK(A[m6] == 24.0f);
	MATH_CHECK(A[m7] == 23.0f);
	MATH_CHECK(A[m8] == 22.0f);
	MATH_CHECK(A[m9] == 21.0f);
	MATH_CHECK(A[m10] == 20.0f);
	MATH_CHECK(A[m11] == 19.0f);
	MATH_CHECK(A[m12] == 18.0f);
	MATH_CHECK(A[m13] == 17.0f);
	MATH_CHECK(A[m14] == 16.0f);
	MATH_CHECK(EqualFloat(A[m15],15.0f));

	-A;

	MATH_CHECK(A[m0] == 30.0f);
	MATH_CHECK(A[m1] == 29.0f);
	MATH_CHECK(A[m2] == 28.0f);
	MATH_CHECK(A[m3] == 27.0f);
	MATH_CHECK(A[m4] == 26.0f);
	MATH_CHECK(A[m5] == 25.0f);
	MATH_CHECK(A[m6] == 24.0f);
	MATH_CHECK(A[m7] == 23.0f);
	MATH_CHECK(A[m8] == 22.0f);
	MATH_CHECK(A[m9] == 21.0f);
	MATH_CHECK(A[m10] == 20.0f);
	MATH_CHECK(A[m11] == 19.0f);
	MATH_CHECK(A[m12] == 18.0f);
	MATH_CHECK(A[m13] == 17.0f);
	MATH_CHECK(A[m14] == 16.0f);
	MATH_CHECK(EqualFloat(A[m15], 15.0f));

	Mat4 M;
	M = -A;

	MATH_CHECK(M[m0] == -30.0f);
	MATH_CHECK(M[m1] == -29.0f);
	MATH_CHECK(M[m2] == -28.0f);
	MATH_CHECK(M[m3] == -27.0f);
	MATH_CHECK(M[m4] == -26.0f);
	MATH_CHECK(M[m5] == -25.0f);
	MATH_CHECK(M[m6] == -24.0f);
	MATH_CHECK(M[m7] == -23.0f);
	MATH_CHECK(M[m8] == -22.0f);
	MATH_CHECK(M[m9] == -21.0f);
	MATH_CHECK(M[m10] == -20.0f);
	MATH_CHECK(M[m11] == -19.0f);
	MATH_CHECK(M[m12] == -18.0f);
	MATH_CHECK(M[m13] == -17.0f);
	MATH_CHECK(M[m14] == -16.0f);
	MATH_CHECK(EqualFloat(M[m15], -15.0f));

}

// ---  End of File ---
