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

MATH_TEST(Combo_VectCrossAddSub)
{
	Vec3 A(1.0f, 2.0f, 3.0f);
	Vec3 B(10.0f, 11.0f, 12.0f);
	Vec3 C;

	MATH_CHECK(A[x] == 1.0f);
	MATH_CHECK(A[y] == 2.0f);
	MATH_CHECK(A[z] == 3.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 11.0f);
	MATH_CHECK(B[z] == 12.0f);

	C = A + (A - B).cross(B);

	MATH_CHECK(C[x] == -8.0f);
	MATH_CHECK(C[y] == 20.0f);
	MATH_CHECK(C[z] == -6.0f);

	MATH_CHECK(A[x] == 1.0f);
	MATH_CHECK(A[y] == 2.0f);
	MATH_CHECK(A[z] == 3.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 11.0f);
	MATH_CHECK(B[z] == 12.0f);

}

// ---  End of File ---
