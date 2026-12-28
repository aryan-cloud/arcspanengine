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


bool Mat4_SubEqual_Mat4_REF_TEST(Mat4 &r)
{
	static_cast<void>(r);
	return true;
}


MATH_TEST(Mat4_SubEqual_Mat4)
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

	//A -= B;
	bool status = Mat4_SubEqual_Mat4_REF_TEST(A -= B);
	MATH_CHECK(status == true);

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

	MATH_CHECK(A[m0] == 10.0f);
	MATH_CHECK(A[m1] == 8.0f);
	MATH_CHECK(A[m2] == 6.0f);
	MATH_CHECK(A[m3] == 4.0f);
	MATH_CHECK(A[m4] == 2.0f);
	MATH_CHECK(A[m5] == 0.0f);
	MATH_CHECK(A[m6] == -2.0f);
	MATH_CHECK(A[m7] == -4.0f);
	MATH_CHECK(A[m8] == -6.0f);
	MATH_CHECK(A[m9] == -8.0f);
	MATH_CHECK(A[m10] == -10.0f);
	MATH_CHECK(A[m11] == -12.0f);
	MATH_CHECK(A[m12] == -14.0f);
	MATH_CHECK(A[m13] == -16.0f);
	MATH_CHECK(A[m14] == -18.0f);
	MATH_CHECK(EqualFloat(A[m15],-20.0f));

}

// ---  End of File ---
