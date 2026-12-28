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

MATH_TEST(Vec4_Set_Vec4)
{

	Vec4 A(2.0f, 3.0f, 4.0f, 5.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);

	Vec4 B(10.0f, 20.0f, 30.0f, 50.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 20.0f);
	MATH_CHECK(B[z] == 30.0f);
	MATH_CHECK(B[w] == 50.0f);

	A.set(B);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 20.0f);
	MATH_CHECK(B[z] == 30.0f);
	MATH_CHECK(B[w] == 50.0f);

	MATH_CHECK(A[x] == 10.0f);
	MATH_CHECK(A[y] == 20.0f);
	MATH_CHECK(A[z] == 30.0f);
	MATH_CHECK(A[W] == 50.0f);

}

// ---  End of File ---------------
