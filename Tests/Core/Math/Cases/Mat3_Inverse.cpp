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

MATH_TEST(Mat3_Inverse)
{

	Rot Rx(Rot1::X, 0.23f);
	Rot Ry(Rot1::Y, -1.23f);
	Trans T(3.4f, 2.9f, -9.0f);

	Mat4 M0	= Rx * Ry * T;
	Mat3 M(M0);

	Mat3 N(M);

	M.inv();

	Mat3 C;
	C = N * M;

	// verify C is identity

	const bool flag = C.isIdentity(MATH_TOLERANCE);

	MATH_CHECK(flag == true);

}

// ---  End of File ---
