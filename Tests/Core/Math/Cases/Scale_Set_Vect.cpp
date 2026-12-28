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

MATH_TEST(Scale_SET_Vect)
{

	Scale A(10, 11, 12);

	MATH_CHECK(A[m0] == 10.0f);
	MATH_CHECK(A[m1] == 0.0f);
	MATH_CHECK(A[m2] == 0.0f);
	MATH_CHECK(A[m3] == 0.0f);

	MATH_CHECK(A[m4] == 0.0f);
	MATH_CHECK(A[m5] == 11.0f);
	MATH_CHECK(A[m6] == 0.0f);
	MATH_CHECK(A[m7] == 0.0f);

	MATH_CHECK(A[m8] == 0.0f);
	MATH_CHECK(A[m9] == 0.0f);
	MATH_CHECK(A[m10] == 12.0f);
	MATH_CHECK(A[m11] == 0.0f);

	MATH_CHECK(A[m12] == 0.0f);
	MATH_CHECK(A[m13] == 0.0f);
	MATH_CHECK(A[m14] == 0.0f);
	MATH_CHECK(EqualFloat(A[m15], 1.0f));

	Vec3 vScale(2.0f, 3.0f, 4.0f);
	A.set(vScale);

	MATH_CHECK(A[m0] == 2.0f);
	MATH_CHECK(A[m1] == 0.0f);
	MATH_CHECK(A[m2] == 0.0f);
	MATH_CHECK(A[m3] == 0.0f);
	MATH_CHECK(A[m4] == 0.0f);
	MATH_CHECK(A[m5] == 3.0f);
	MATH_CHECK(A[m6] == 0.0f);
	MATH_CHECK(A[m7] == 0.0f);
	MATH_CHECK(A[m8] == 0.0f);
	MATH_CHECK(A[m9] == 0.0f);
	MATH_CHECK(A[m10] == 4.0f);
	MATH_CHECK(A[m11] == 0.0f);
	MATH_CHECK(A[m12] == 0.0f);
	MATH_CHECK(A[m13] == 0.0f);
	MATH_CHECK(A[m14] == 0.0f);
	MATH_CHECK(EqualFloat(A[m15],1.0f));

}

// --- End of File ---
