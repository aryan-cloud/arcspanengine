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

MATH_TEST(Vec4_IsEqualFalse_default)
{

	Vec4 v1(1.0f, 2.0f, 3.0f, 4.0f);
	Vec4 v2(9.0f, -3.0f, 5.0f, 6.0f);
	bool bvalue1;

	MATH_CHECK(v1[x] == 1.0f);
	MATH_CHECK(v1[y] == 2.0f);
	MATH_CHECK(v1[z] == 3.0f);
	MATH_CHECK(v1[w] == 4.0f);

	MATH_CHECK(v2[x] == 9.0f);
	MATH_CHECK(v2[y] == -3.0f);
	MATH_CHECK(v2[z] == 5.0f);
	MATH_CHECK(v2[w] == 6.0f);

	bvalue1 = v1.isEqual(v2);

	MATH_CHECK(bvalue1 == false);

	MATH_CHECK(v1[x] == 1.0f);
	MATH_CHECK(v1[y] == 2.0f);
	MATH_CHECK(v1[z] == 3.0f);
	MATH_CHECK(v1[w] == 4.0f);

	MATH_CHECK(v2[x] == 9.0f);
	MATH_CHECK(v2[y] == -3.0f);
	MATH_CHECK(v2[z] == 5.0f);
	MATH_CHECK(v2[w] == 6.0f);

}

// ---  End of File ---------------
