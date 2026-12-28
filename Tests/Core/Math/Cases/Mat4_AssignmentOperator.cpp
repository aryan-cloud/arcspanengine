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

MATH_TEST(Mat4_AssignmentOperator)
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

	Vec4 v4(10.0f, 20.0f, 30.0f, 40.0f);
	Vec4 v5(50.0f, 60.0f, 70.0f, 80.0f);
	Vec4 v6(90.0f, 100.0f, 110.0f, 120.0f);
	Vec4 v7(130.0f, 140.0f, 150.0f, 160.0f);

	Mat4 B(v4, v5, v6, v7);

	MATH_CHECK((B[m0] == 10.0f));
	MATH_CHECK((B[m1] == 20.0f));
	MATH_CHECK((B[m2] == 30.0f));
	MATH_CHECK((B[m3] == 40.0f));
	MATH_CHECK((B[m4] == 50.0f));
	MATH_CHECK((B[m5] == 60.0f));
	MATH_CHECK((B[m6] == 70.0f));
	MATH_CHECK((B[m7] == 80.0f));
	MATH_CHECK((B[m8] == 90.0f));
	MATH_CHECK((B[m9] == 100.0f));
	MATH_CHECK((B[m10] == 110.0f));
	MATH_CHECK((B[m11] == 120.0f));
	MATH_CHECK((B[m12] == 130.0f));
	MATH_CHECK((B[m13] == 140.0f));
	MATH_CHECK((B[m14] == 150.0f));
	MATH_CHECK(EqualFloat(B[m15],160.0f));

	B = A;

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
	MATH_CHECK(B[m1] == 2.0f);
	MATH_CHECK(B[m2] == 3.0f);
	MATH_CHECK(B[m3] == 4.0f);
	MATH_CHECK(B[m4] == 5.0f);
	MATH_CHECK(B[m5] == 6.0f);
	MATH_CHECK(B[m6] == 7.0f);
	MATH_CHECK(B[m7] == 8.0f);
	MATH_CHECK(B[m8] == 9.0f);
	MATH_CHECK(B[m9] == 10.0f);
	MATH_CHECK(B[m10] == 11.0f);
	MATH_CHECK(B[m11] == 12.0f);
	MATH_CHECK(B[m12] == 13.0f);
	MATH_CHECK(B[m13] == 14.0f);
	MATH_CHECK(B[m14] == 15.0f);
	MATH_CHECK(EqualFloat(B[m15],16.0f));

}


// ---  End of File ---
