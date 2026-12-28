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

MATH_TEST(Vec4_IsZeroFalse_default)
{

	bool bvalue1;
	Vec4 v1(0.023f, 0.0f, 0.0f, 0.05f);

	MATH_CHECK(v1[x] == 0.023f);
	MATH_CHECK(v1[y] == 0.0f);
	MATH_CHECK(v1[z] == 0.0f);
	MATH_CHECK(v1[w] == 0.05f);

	bvalue1 = v1.isZero();

	MATH_CHECK(bvalue1 == false);

	MATH_CHECK(v1[x] == 0.023f);
	MATH_CHECK(v1[y] == 0.0f);
	MATH_CHECK(v1[z] == 0.0f);
	MATH_CHECK(v1[w] == 0.05f);

}


// ---  End of File ---------------
