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

float constTest(const Vec3 &t)
{
	return (t[x] + t[y] + t[z] );
}

MATH_TEST(Vec3_Get_Brackets_const)
{
	Vec3 A(2.0f, 3.0f, 4.0f);

	const float sum = constTest(A);

	MATH_CHECK(sum == 9.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);

}

// ---  End of File ---------------
