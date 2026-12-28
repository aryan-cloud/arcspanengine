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

MATH_TEST(Vec4_Add_Vec4)
{

	Vec4 A(2.0f, 3.0f, 4.0f, 5.0f);
	Vec4 B(21.0f, 31.0f, 41.0f, 51.0f);
	Vec4 C;

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);

	MATH_CHECK(B[x] == 21.0f);
	MATH_CHECK(B[y] == 31.0f);
	MATH_CHECK(B[z] == 41.0f);
	MATH_CHECK(B[w] == 51.0f);

	C = A + B;

	MATH_CHECK(C[x] == 23.0f);
	MATH_CHECK(C[y] == 34.0f);
	MATH_CHECK(C[z] == 45.0f);
	MATH_CHECK(C[w] == 56.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);

	MATH_CHECK(B[x] == 21.0f);
	MATH_CHECK(B[y] == 31.0f);
	MATH_CHECK(B[z] == 41.0f);
	MATH_CHECK(B[w] == 51.0f);

}

// ---  End of File ---------------
