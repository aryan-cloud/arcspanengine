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

MATH_TEST(Rot_Y_Set)
{

	Rot Ry(Rot1::X, 0.5f);

	MATH_CHECK(Ry[m0] == 1.0f);
	MATH_CHECK(Ry[m1] == 0.0f);
	MATH_CHECK(Ry[m2] == 0.0f);
	MATH_CHECK(Ry[m3] == 0.0f);
	MATH_CHECK(Ry[m4] == 0.0f);
	MATH_CHECK(EqualFloat(Ry[m5], 0.87758f));
	MATH_CHECK(EqualFloat(Ry[m6], 0.47942f));
	MATH_CHECK(Ry[m7] == 0.0f);
	MATH_CHECK(Ry[m8] == 0.0f);
	MATH_CHECK(EqualFloat(Ry[m9], -0.47942f));
	MATH_CHECK(EqualFloat(Ry[m10], 0.87758f));
	MATH_CHECK(Ry[m11] == 0.0f);
	MATH_CHECK(Ry[m12] == 0.0f);
	MATH_CHECK(Ry[m13] == 0.0f);
	MATH_CHECK(Ry[m14] == 0.0f);
	MATH_CHECK(EqualFloat(Ry[m15], 1.0f));

	Ry.set(Rot1::Y, 1.0471975512f);

	MATH_CHECK(EqualFloat(Ry[m0], 0.5f));
	MATH_CHECK(Ry[m1] == 0.0f);
	MATH_CHECK(EqualFloat(Ry[m2], -0.866f));
	MATH_CHECK(Ry[m3] == 0.0f);
	MATH_CHECK(Ry[m4] == 0.0f);
	MATH_CHECK(Ry[m5] == 1.0f);
	MATH_CHECK(Ry[m6] == 0.0f);
	MATH_CHECK(Ry[m7] == 0.0f);
	MATH_CHECK(EqualFloat(Ry[m8], 0.866f));
	MATH_CHECK(Ry[m9] == 0.0f);
	MATH_CHECK(EqualFloat(Ry[m10], 0.5f));
	MATH_CHECK(Ry[m11] == 0.0f);
	MATH_CHECK(Ry[m12] == 0.0f);
	MATH_CHECK(Ry[m13] == 0.0f);
	MATH_CHECK(Ry[m14] == 0.0f);
	MATH_CHECK(EqualFloat(Ry[m15],1.0f));

}

// --- End of File ---
