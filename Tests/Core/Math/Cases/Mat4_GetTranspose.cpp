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

MATH_TEST(Mat4_GetTranspose)
{

	Vec4 v0(1.0f, 2.0f, 3.0f, 4.0f);
	Vec4 v1(5.0f, 6.0f, 7.0f, 8.0f);
	Vec4 v2(9.0f, 10.0f, 11.0f, 12.0f);
	Vec4 v3(13.0f, 14.0f, 15.0f, 16.0f);

	Mat4 A(v0, v1, v2, v3);

	MATH_CHECK(A[m0] == 1.0f);
	MATH_CHECK(A[m1] == 2.0f);
	MATH_CHECK(A[m2] == 3.0f);
	MATH_CHECK(A[m3] == 4.0f);
	MATH_CHECK(A[m4] == 5.0f);
	MATH_CHECK(A[m5] == 6.0f);
	MATH_CHECK(A[m6] == 7.0f);
	MATH_CHECK(A[m7] == 8.0f);
	MATH_CHECK(A[m8] == 9.0f);
	MATH_CHECK(A[m9] == 10.0f);
	MATH_CHECK(A[m10] == 11.0f);
	MATH_CHECK(A[m11] == 12.0f);
	MATH_CHECK(A[m12] == 13.0f);
	MATH_CHECK(A[m13] == 14.0f);
	MATH_CHECK(A[m14] == 15.0f);
	MATH_CHECK(EqualFloat(A[m15],16.0f));

	Mat4 B;

	B = A.getT();

	MATH_CHECK(A[m0] == 1.0f);
	MATH_CHECK(A[m1] == 2.0f);
	MATH_CHECK(A[m2] == 3.0f);
	MATH_CHECK(A[m3] == 4.0f);
	MATH_CHECK(A[m4] == 5.0f);
	MATH_CHECK(A[m5] == 6.0f);
	MATH_CHECK(A[m6] == 7.0f);
	MATH_CHECK(A[m7] == 8.0f);
	MATH_CHECK(A[m8] == 9.0f);
	MATH_CHECK(A[m9] == 10.0f);
	MATH_CHECK(A[m10] == 11.0f);
	MATH_CHECK(A[m11] == 12.0f);
	MATH_CHECK(A[m12] == 13.0f);
	MATH_CHECK(A[m13] == 14.0f);
	MATH_CHECK(A[m14] == 15.0f);
	MATH_CHECK(EqualFloat(A[m15],16.0f));

	MATH_CHECK(B[m0] == 1.0f);
	MATH_CHECK(B[m1] == 5.0f);
	MATH_CHECK(B[m2] == 9.0f);
	MATH_CHECK(B[m3] == 13.0f);
	MATH_CHECK(B[m4] == 2.0f);
	MATH_CHECK(B[m5] == 6.0f);
	MATH_CHECK(B[m6] == 10.0f);
	MATH_CHECK(B[m7] == 14.0f);
	MATH_CHECK(B[m8] == 3.0f);
	MATH_CHECK(B[m9] == 7.0f);
	MATH_CHECK(B[m10] == 11.0f);
	MATH_CHECK(B[m11] == 15.0f);
	MATH_CHECK(B[m12] == 4.0f);
	MATH_CHECK(B[m13] == 8.0f);
	MATH_CHECK(B[m14] == 12.0f);
	MATH_CHECK(EqualFloat(B[m15],16.0f));

}

// --- End of File ---
