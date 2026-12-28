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

MATH_TEST(Mat4_GetInverse)
{

	Rot Rx(Rot1::X, 0.23f);
	Rot Ry(Rot1::Y, -1.23f);
	Scale S(4.0f, 5.0f, 2.0f);
	Trans T(-2.3f, 7.9f, 9.03f);

	Mat4 M = S * T * Rx * Ry * S;
	Mat4 N;

	N = M.getInv();

	Mat4 C;
	C = N * M;

	// verify C is identity
	const bool flag = C.isIdentity(MATH_TOLERANCE);

	MATH_CHECK(flag == true);

}

// ---  End of File ---
