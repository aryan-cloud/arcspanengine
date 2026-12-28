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

MATH_TEST(Combo_VectLine)
{
	Vec3 A(0.0f, 50.0f, 300.0f);
	Vec3 B(10.0f, 100.0f, 1000.0f);
	Vec3 C;

	MATH_CHECK(A[x] == 0.0f);
	MATH_CHECK(A[y] == 50.0f);
	MATH_CHECK(A[z] == 300.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 100.0f);
	MATH_CHECK(B[z] == 1000.0f);

	Vec3 Line;
	float t;

	t = 0.0f;
	Line = A + t * (B - A);

	MATH_CHECK(Line[x] == 0.0f);
	MATH_CHECK(Line[y] == 50.0f);
	MATH_CHECK(Line[z] == 300.0f);

	MATH_CHECK(A[x] == 0.0f);
	MATH_CHECK(A[y] == 50.0f);
	MATH_CHECK(A[z] == 300.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 100.0f);
	MATH_CHECK(B[z] == 1000.0f);

	t = 1.0f;
	Line = A + t * (B - A);

	MATH_CHECK(Line[x] == 10.0f);
	MATH_CHECK(Line[y] == 100.0f);
	MATH_CHECK(Line[z] == 1000.0f);

	MATH_CHECK(A[x] == 0.0f);
	MATH_CHECK(A[y] == 50.0f);
	MATH_CHECK(A[z] == 300.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 100.0f);
	MATH_CHECK(B[z] == 1000.0f);

	t = 0.5f;
	Line = A + t * (B - A);

	MATH_CHECK(Line[x] == 5.0f);
	MATH_CHECK(Line[y] == 75.0f);
	MATH_CHECK(Line[z] == 650.0f);

	MATH_CHECK(A[x] == 0.0f);
	MATH_CHECK(A[y] == 50.0f);
	MATH_CHECK(A[z] == 300.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 100.0f);
	MATH_CHECK(B[z] == 1000.0f);

}


// ---  End of File ---
