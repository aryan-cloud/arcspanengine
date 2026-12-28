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

MATH_TEST(Vec4_Set_Vec3)
{

	Vec4 A(2.0f, 3.0f, 4.0f, 5.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);

	Vec3 B(10.0f, 20.0f, 30.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 20.0f);
	MATH_CHECK(B[z] == 30.0f);

	A.set(B, 1.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 20.0f);
	MATH_CHECK(B[z] == 30.0f);

	MATH_CHECK(A[x] == 10.0f);
	MATH_CHECK(A[y] == 20.0f);
	MATH_CHECK(A[z] == 30.0f);
	MATH_CHECK(A[w] == 1.0f);

	A.set(B,4);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 20.0f);
	MATH_CHECK(B[z] == 30.0f);

	MATH_CHECK(A[x] == 10.0f);
	MATH_CHECK(A[y] == 20.0f);
	MATH_CHECK(A[z] == 30.0f);
	MATH_CHECK(A[w] == 4.0f);

	A.set(B, 0.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 20.0f);
	MATH_CHECK(B[z] == 30.0f);

	MATH_CHECK(A[x] == 10.0f);
	MATH_CHECK(A[y] == 20.0f);
	MATH_CHECK(A[z] == 30.0f);
	MATH_CHECK(A[w] == 0.0f);

}

// ---  End of File ---------------
