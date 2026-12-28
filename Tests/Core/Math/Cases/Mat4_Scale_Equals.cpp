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


bool Mat4_Scale_Equals_REF_TEST(Mat4 &r)
{
	static_cast<void>(r);
	return true;
}


MATH_TEST(Mat4_Scale_Equals)
{

	Vec4 V0(1.0f, 2.0f, 3.0f, 4.0f);
	Vec4 V1(5.0f, 6.0f, 7.0f, 8.0f);
	Vec4 V2(9.0f, 10.0f, 11.0f, 12.0f);
	Vec4 V3(13.0f, 14.0f, 15.0f, 16.0f);

	Mat4 A(V0, V1, V2, V3);
	const float scale = 10.0f;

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

	//A *= scale;
	bool status = Mat4_Scale_Equals_REF_TEST(A *= scale);
	MATH_CHECK(status == true);

	MATH_CHECK(A[m0] == 10.0f);
	MATH_CHECK(A[m1] == 20.0f);
	MATH_CHECK(A[m2] == 30.0f);
	MATH_CHECK(A[m3] == 40.0f);
	MATH_CHECK(A[m4] == 50.0f);
	MATH_CHECK(A[m5] == 60.0f);
	MATH_CHECK(A[m6] == 70.0f);
	MATH_CHECK(A[m7] == 80.0f);
	MATH_CHECK(A[m8] == 90.0f);
	MATH_CHECK(A[m9] == 100.0f);
	MATH_CHECK(A[m10] == 110.0f);
	MATH_CHECK(A[m11] == 120.0f);
	MATH_CHECK(A[m12] == 130.0f);
	MATH_CHECK(A[m13] == 140.0f);
	MATH_CHECK(A[m14] == 150.0f);
	MATH_CHECK(EqualFloat(A[m15],160.0f));

}

// ---  End of File ---
