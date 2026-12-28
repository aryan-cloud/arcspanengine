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

MATH_TEST(Mat4_SET_Vectors)
{

	Vec4 V0(1.0f, 2.0f, 3.0f, 4.0f);
	Vec4 V1(5.0f, 6.0f, 7.0f, 8.0f);
	Vec4 V2(9.0f, 10.0f, 11.0f, 12.0f);
	Vec4 V3(13.0f, 14.0f, 15.0f, 16.0f);

	Mat4 A( Vec4(0,0,0,0),
		   Vec4(0, 0, 0, 0),
		   Vec4(0, 0, 0, 0),
		   Vec4(0, 0, 0, 0));

	MATH_CHECK(A[m0] == 0.0f);
	MATH_CHECK(A[m1] == 0.0f);
	MATH_CHECK(A[m2] == 0.0f);
	MATH_CHECK(A[m3] == 0.0f);
	MATH_CHECK(A[m4] == 0.0f);
	MATH_CHECK(A[m5] == 0.0f);
	MATH_CHECK(A[m6] == 0.0f);
	MATH_CHECK(A[m7] == 0.0f);
	MATH_CHECK(A[m8] == 0.0f);
	MATH_CHECK(A[m9] == 0.0f);
	MATH_CHECK(A[m10] == 0.0f);
	MATH_CHECK(A[m11] == 0.0f);
	MATH_CHECK(A[m12] == 0.0f);
	MATH_CHECK(A[m13] == 0.0f);
	MATH_CHECK(A[m14] == 0.0f);
	MATH_CHECK(EqualFloat(A[m15],0.0f));

	A.set(V0, V1, V2, V3);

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

}

// ---  End of File ---------------
