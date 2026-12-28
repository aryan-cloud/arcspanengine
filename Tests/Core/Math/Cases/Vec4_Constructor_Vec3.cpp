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

MATH_TEST(Vec4_Constructor_Vec3)
{

	Vec3 A(2.0f, 3.0f, 4.0f);
	Vec4 B(A,1);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);

	MATH_CHECK(B[x] == A[x]);
	MATH_CHECK(B[y] == A[y]);
	MATH_CHECK(B[z] == A[z]);
	MATH_CHECK(B[w] == 1.0f);

	Vec4 C(A,5.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);

	MATH_CHECK(C[x] == A[x]);
	MATH_CHECK(C[y] == A[y]);
	MATH_CHECK(C[z] == A[z]);
	MATH_CHECK(C[w] == 5.0f);

	Vec4 D(A, 0.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);

	MATH_CHECK(D[x] == A[x]);
	MATH_CHECK(D[y] == A[y]);
	MATH_CHECK(D[z] == A[z]);
	MATH_CHECK(D[w] == 0.0f);


}

// ---  End of File ---------------
