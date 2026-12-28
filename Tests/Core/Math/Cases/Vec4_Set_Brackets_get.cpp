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

MATH_TEST(Vec4_Set_Brackets_get)
{

	Vec4 A(2.0f, 3.0f, 4.0f, 5.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);

	float tx, ty, tz, tw;

	tx = A[x];
	ty = A[y];
	tz = A[z];
	tw = A[w];

	MATH_CHECK(tx == 2.0f);
	MATH_CHECK(ty == 3.0f);
	MATH_CHECK(tz == 4.0f);
	MATH_CHECK(tw == 5.0f);

}

// ---  End of File ---------------
