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


bool Mat3_Scale_Equals_REF_TEST(Mat3 &r)
{
	static_cast<void>(r);
	return true;
}


MATH_TEST(Mat3_Scale_Equals)
{

	Vec3 V0(1.0f, 2.0f, 3.0f);
	Vec3 V1(5.0f, 6.0f, 7.0f);
	Vec3 V2(9.0f, 10.0f, 11.0f);

	Mat3 A(V0, V1, V2);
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

	//A *= scale;
	bool status = Mat3_Scale_Equals_REF_TEST(A *= scale);
	MATH_CHECK(status == true);

	MATH_CHECK(A[m0] == 10.0f);
	MATH_CHECK(A[m1] == 20.0f);
	MATH_CHECK(A[m2] == 30.0f);

	MATH_CHECK(A[m4] == 50.0f);
	MATH_CHECK(A[m5] == 60.0f);
	MATH_CHECK(A[m6] == 70.0f);

	MATH_CHECK(A[m8] == 90.0f);
	MATH_CHECK(A[m9] == 100.0f);
	MATH_CHECK(A[m10] == 110.0f);

}

// ---  End of File ---
