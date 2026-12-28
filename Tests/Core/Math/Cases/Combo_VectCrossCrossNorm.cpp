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

MATH_TEST(Combo_VectCrossCrossNorm)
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

	C = (A - B).cross(B);
	Vec3 D = C.cross(B);
	D.norm();

	MATH_CHECK(EqualFloat(D[x], 0.74790420f));
	MATH_CHECK(EqualFloat(D[y], 0.04273730f));
	MATH_CHECK(EqualFloat(D[z], -0.6624290f));

	MATH_CHECK(C[x] == -9.0f);
	MATH_CHECK(C[y] == 18.0f);
	MATH_CHECK(C[z] == -9.0f);

	MATH_CHECK(A[x] == 1.0f);
	MATH_CHECK(A[y] == 2.0f);
	MATH_CHECK(A[z] == 3.0f);

	MATH_CHECK(B[x] == 10.0f);
	MATH_CHECK(B[y] == 11.0f);
	MATH_CHECK(B[z] == 12.0f);

}

// ---  End of File ---
