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

MATH_TEST(Vec3_Unary_Minus)
{

	Vec3 A(-2.0f, -3.0f, -4.0f);
	Vec3 B(0, 0, 0);

	MATH_CHECK(A[x] == -2.0f);
	MATH_CHECK(A[y] == -3.0f);
	MATH_CHECK(A[z] == -4.0f);

	MATH_CHECK(B[x] == 0.0f);
	MATH_CHECK(B[y] == 0.0f);
	MATH_CHECK(B[z] == 0.0f);

	B = -A;

	MATH_CHECK(A[x] == -2.0f);
	MATH_CHECK(A[y] == -3.0f);
	MATH_CHECK(A[z] == -4.0f);

	MATH_CHECK(B[x] == 2.0f);
	MATH_CHECK(B[y] == 3.0f);
	MATH_CHECK(B[z] == 4.0f);

}

// ---  End of File ---------------
