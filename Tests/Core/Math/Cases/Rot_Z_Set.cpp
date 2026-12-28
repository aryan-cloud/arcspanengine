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

MATH_TEST(Rot_Z_Set)
{

	Rot Rz(Rot1::X, 0.5f);

	MATH_CHECK(Rz[m0] == 1.0f);
	MATH_CHECK(Rz[m1] == 0.0f);
	MATH_CHECK(Rz[m2] == 0.0f);
	MATH_CHECK(Rz[m3] == 0.0f);
	MATH_CHECK(Rz[m4] == 0.0f);
	MATH_CHECK(EqualFloat(Rz[m5], 0.87758f));
	MATH_CHECK(EqualFloat(Rz[m6], 0.47942f));
	MATH_CHECK(Rz[m7] == 0.0f);
	MATH_CHECK(Rz[m8] == 0.0f);
	MATH_CHECK(EqualFloat(Rz[m9], -0.47942f));
	MATH_CHECK(EqualFloat(Rz[m10], 0.87758f));
	MATH_CHECK(Rz[m11] == 0.0f);
	MATH_CHECK(Rz[m12] == 0.0f);
	MATH_CHECK(Rz[m13] == 0.0f);
	MATH_CHECK(Rz[m14] == 0.0f);
	MATH_CHECK(EqualFloat(Rz[m15], 1.0f));

	Rz.set(Rot1::Z, 1.0471975512f);

	MATH_CHECK(EqualFloat(Rz[m0], 0.5f));
	MATH_CHECK(EqualFloat(Rz[m1], 0.866f));
	MATH_CHECK(Rz[m2] == 0.0f);
	MATH_CHECK(Rz[m3] == 0.0f);
	MATH_CHECK(EqualFloat(Rz[m4], -0.866f));
	MATH_CHECK(EqualFloat(Rz[m5], 0.5f));
	MATH_CHECK(Rz[m6] == 0.0f);
	MATH_CHECK(Rz[m7] == 0.0f);
	MATH_CHECK(Rz[m8] == 0.0f);
	MATH_CHECK(Rz[m9] == 0.0f);
	MATH_CHECK(Rz[m10] == 1.0f);
	MATH_CHECK(Rz[m11] == 0.0f);
	MATH_CHECK(Rz[m12] == 0.0f);
	MATH_CHECK(Rz[m13] == 0.0f);
	MATH_CHECK(Rz[m14] == 0.0f);
	MATH_CHECK(EqualFloat(Rz[m15],1.0f));

}

// --- End of File ---
