//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

//---------------------------------------------------------------
// HEADER FILES:
//---------------------------------------------------------------

#include "TestSupport.h"
#include "Arcspan/Math.h"

using namespace Arcspan::Math;

//---------------------------------------------------------------
// TESTS:
//---------------------------------------------------------------


float constTestAccessor(const Mat3 &t)
{

	return (t.m0() + t.m1() + t.m2()
		+ t.m4() + t.m5() + t.m6()
		+ t.m8() + t.m9() + t.m10()
		);
}

MATH_TEST(Mat3_Accessor_Get_Const)
{
	Mat3 M;
	M.m0( 1.0f);
	M.m1( 2.0f);
	M.m2( 3.0f);

	M.m4( 7.0f);
	M.m5( 6.0f);
	M.m6( 5.0f);

	M.m8(-4.0f);
	M.m9(-2.0f);
	M.m10(-1.0f);

	MATH_CHECK(M.m0() == 1.0f);
	MATH_CHECK(M.m1() == 2.0f);
	MATH_CHECK(M.m2() == 3.0f);

	MATH_CHECK(M.m4() == 7.0f);
	MATH_CHECK(M.m5() == 6.0f);
	MATH_CHECK(M.m6() == 5.0f);

	MATH_CHECK(M.m8() == -4.0f);
	MATH_CHECK(M.m9() == -2.0f);
	MATH_CHECK(M.m10() == -1.0f);

	const float sum = constTestAccessor(M);

	MATH_CHECK(sum == 17.0f);

}

// --- End of File ---
