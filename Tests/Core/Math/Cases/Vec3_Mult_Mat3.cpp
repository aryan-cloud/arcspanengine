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

MATH_TEST(Vec3_Mult_Mat3)
{

	Vec3 vA(2.0f, 3.0f, 4.0f);
	Vec3 vOut;

	MATH_CHECK(vA[x] == 2.0f);
	MATH_CHECK(vA[y] == 3.0f);
	MATH_CHECK(vA[z] == 4.0f);

	Vec3 V0(1.0f, 2.0f, 3.0f);
	Vec3 V1(7.0f, 6.0f, 5.0f);
	Vec3 V2(-4.0f, -2.0f, -1.0f);

	Mat3 M(V0, V1, V2);

	MATH_CHECK(M[m0] == 1.0f);
	MATH_CHECK(M[m1] == 2.0f);
	MATH_CHECK(M[m2] == 3.0f);
	MATH_CHECK(M[m4] == 7.0f);
	MATH_CHECK(M[m5] == 6.0f);
	MATH_CHECK(M[m6] == 5.0f);
	MATH_CHECK(M[m8] == -4.0f);
	MATH_CHECK(M[m9] == -2.0f);
	MATH_CHECK(M[m10] == -1.0f);

	vOut = vA * M;

	MATH_CHECK(M[m0] == 1.0f);
	MATH_CHECK(M[m1] == 2.0f);
	MATH_CHECK(M[m2] == 3.0f);
	MATH_CHECK(M[m4] == 7.0f);
	MATH_CHECK(M[m5] == 6.0f);
	MATH_CHECK(M[m6] == 5.0f);
	MATH_CHECK(M[m8] == -4.0f);
	MATH_CHECK(M[m9] == -2.0f);
	MATH_CHECK(M[m10] == -1.0f);

	MATH_CHECK(vA[x] == 2.0f);
	MATH_CHECK(vA[y] == 3.0f);
	MATH_CHECK(vA[z] == 4.0f);

	MATH_CHECK(EqualFloat(vOut[x],  7.0f));
	MATH_CHECK(EqualFloat(vOut[y], 14.0f));
	MATH_CHECK(EqualFloat(vOut[z], 17.0f));

}

// ---  End of File ---------------
