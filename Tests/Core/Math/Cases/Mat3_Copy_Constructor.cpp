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

MATH_TEST(Mat3_Copy_Constructor)
{

	Vec3 V0(1.0f, 2.0f, 3.0f);
	Vec3 V1(7.0f, 6.0f, 5.0f);
	Vec3 V2(-4.0f, -2.0f, -1.0f);

	MATH_CHECK(V0[x] == 1.0f);
	MATH_CHECK(V0[y] == 2.0f);
	MATH_CHECK(V0[z] == 3.0f);

	MATH_CHECK(V1[x] == 7.0f);
	MATH_CHECK(V1[y] == 6.0f);
	MATH_CHECK(V1[z] == 5.0f);

	MATH_CHECK(V2[x] == -4.0f);
	MATH_CHECK(V2[y] == -2.0f);
	MATH_CHECK(V2[z] == -1.0f);

	Mat3 M(V0, V1, V2);

	Mat3 N(M);

	MATH_CHECK(N[m0] == 1.0f);
	MATH_CHECK(N[m1] == 2.0f);
	MATH_CHECK(N[m2] == 3.0f);

	MATH_CHECK(N[m4] == 7.0f);
	MATH_CHECK(N[m5] == 6.0f);
	MATH_CHECK(N[m6] == 5.0f);

	MATH_CHECK(N[m8] == -4.0f);
	MATH_CHECK(N[m9] == -2.0f);
	MATH_CHECK(N[m10] == -1.0f);

	MATH_CHECK(M[m0] == 1.0f);
	MATH_CHECK(M[m1] == 2.0f);
	MATH_CHECK(M[m2] == 3.0f);

	MATH_CHECK(M[m4] == 7.0f);
	MATH_CHECK(M[m5] == 6.0f);
	MATH_CHECK(M[m6] == 5.0f);

	MATH_CHECK(M[m8] == -4.0f);
	MATH_CHECK(M[m9] == -2.0f);
	MATH_CHECK(M[m10] == -1.0f);

}

// --- End of File ---
