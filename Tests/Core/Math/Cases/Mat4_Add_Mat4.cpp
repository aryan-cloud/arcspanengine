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

MATH_TEST(Mat4_Add_Mat4)
{
	Vec4 V0(1.0f, 2.0f, 3.0f, 4.0f);
	Vec4 V1(5.0f, 6.0f, 7.0f, 8.0f);
	Vec4 V2(9.0f, 10.0f, 11.0f, 12.0f);
	Vec4 V3(13.0f, 14.0f, 15.0f, 16.0f);

	Mat4 A(V0, V1, V2, V3);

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

	Vec4 V4(20.0f, 21.0f, 22.0f, 23.0f);
	Vec4 V5(24.0f, 25.0f, 26.0f, 27.0f);
	Vec4 V6(28.0f, 29.0f, 30.0f, 31.0f);
	Vec4 V7(32.0f, 33.0f, 34.0f, 35.0f);

	Mat4 B(V4, V5, V6, V7);

	MATH_CHECK(B[m0] == 20.0f);
	MATH_CHECK(B[m1] == 21.0f);
	MATH_CHECK(B[m2] == 22.0f);
	MATH_CHECK(B[m3] == 23.0f);
	MATH_CHECK(B[m4] == 24.0f);
	MATH_CHECK(B[m5] == 25.0f);
	MATH_CHECK(B[m6] == 26.0f);
	MATH_CHECK(B[m7] == 27.0f);
	MATH_CHECK(B[m8] == 28.0f);
	MATH_CHECK(B[m9] == 29.0f);
	MATH_CHECK(B[m10] == 30.0f);
	MATH_CHECK(B[m11] == 31.0f);
	MATH_CHECK(B[m12] == 32.0f);
	MATH_CHECK(B[m13] == 33.0f);
	MATH_CHECK(B[m14] == 34.0f);
	MATH_CHECK(EqualFloat(B[m15],35.0f));

	Mat4 C;

	C = A + B;

	MATH_CHECK(B[m0] == 20.0f);
	MATH_CHECK(B[m1] == 21.0f);
	MATH_CHECK(B[m2] == 22.0f);
	MATH_CHECK(B[m3] == 23.0f);
	MATH_CHECK(B[m4] == 24.0f);
	MATH_CHECK(B[m5] == 25.0f);
	MATH_CHECK(B[m6] == 26.0f);
	MATH_CHECK(B[m7] == 27.0f);
	MATH_CHECK(B[m8] == 28.0f);
	MATH_CHECK(B[m9] == 29.0f);
	MATH_CHECK(B[m10] == 30.0f);
	MATH_CHECK(B[m11] == 31.0f);
	MATH_CHECK(B[m12] == 32.0f);
	MATH_CHECK(B[m13] == 33.0f);
	MATH_CHECK(B[m14] == 34.0f);
	MATH_CHECK(EqualFloat(B[m15],35.0f));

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

	MATH_CHECK(C[m0] == 21.0f);
	MATH_CHECK(C[m1] == 23.0f);
	MATH_CHECK(C[m2] == 25.0f);
	MATH_CHECK(C[m3] == 27.0f);
	MATH_CHECK(C[m4] == 29.0f);
	MATH_CHECK(C[m5] == 31.0f);
	MATH_CHECK(C[m6] == 33.0f);
	MATH_CHECK(C[m7] == 35.0f);
	MATH_CHECK(C[m8] == 37.0f);
	MATH_CHECK(C[m9] == 39.0f);
	MATH_CHECK(C[m10] == 41.0f);
	MATH_CHECK(C[m11] == 43.0f);
	MATH_CHECK(C[m12] == 45.0f);
	MATH_CHECK(C[m13] == 47.0f);
	MATH_CHECK(C[m14] == 49.0f);
	MATH_CHECK(EqualFloat(C[m15],51.0f));

}

// --- End of File ---
