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

MATH_TEST(Vec4_Mult_Scale)
{

	Vec4 A(2.0f, 3.0f, 4.0f, 5.0f);
	const float s = 5.0f;
	Vec4 C;

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);

	C = A * s;

	MATH_CHECK(C[x] == 10.0f);
	MATH_CHECK(C[y] == 15.0f);
	MATH_CHECK(C[z] == 20.0f);
	MATH_CHECK(C[w] == 25.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);

}

// ---  End of File ---------------
