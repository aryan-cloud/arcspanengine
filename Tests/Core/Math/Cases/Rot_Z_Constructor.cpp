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

MATH_TEST(Rot_Z_Constructor)
{

	Rot Rz(Rot1::Z, 1.0471975512f);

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
