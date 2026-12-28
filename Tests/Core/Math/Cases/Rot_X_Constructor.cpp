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

MATH_TEST(Rot_X_Constructor)
{

	// Rot_X Type Constructor:
	Rot Rx(Rot1::X, 1.0471975512f);

	MATH_CHECK(Rx[m0] == 1.0f);
	MATH_CHECK(Rx[m1] == 0.0f);
	MATH_CHECK(Rx[m2] == 0.0f);
	MATH_CHECK(Rx[m3] == 0.0f);
	MATH_CHECK(Rx[m4] == 0.0f);
	MATH_CHECK(EqualFloat(Rx[m5], 0.5f));
	MATH_CHECK(EqualFloat(Rx[m6], 0.866f));
	MATH_CHECK(Rx[m7] == 0.0f);
	MATH_CHECK(Rx[m8] == 0.0f);
	MATH_CHECK(EqualFloat(Rx[m9], -0.866f));
	MATH_CHECK(EqualFloat(Rx[m10], 0.5f));
	MATH_CHECK(Rx[m11] == 0.0f);
	MATH_CHECK(Rx[m12] == 0.0f);
	MATH_CHECK(Rx[m13] == 0.0f);
	MATH_CHECK(Rx[m14] == 0.0f);
	MATH_CHECK(EqualFloat(Rx[m15],1.0f));

}

// --- End of File ---
