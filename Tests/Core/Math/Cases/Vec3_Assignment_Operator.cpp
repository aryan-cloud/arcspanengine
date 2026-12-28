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

MATH_TEST(Vec3_Assignment_Operator)
{

	Vec3 A(2.0f, 3.0f, 4.0f);
	Vec3 B(10.0f, 11.0f, 12.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 11.0f);
	MATH_CHECK(B[z] == 12.0f);

	B = A;

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);

	MATH_CHECK(B[x] == A[x]);
	MATH_CHECK(B[y] == A[y]);
	MATH_CHECK(B[z] == A[z]);

}

// ---  End of File ---------------
