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

MATH_TEST(Vec4_IsEqualTrue_default)
{

	bool bvalue1;
	Vec4 v1(1.0f, 2.0f, 3.0f, 4.0f);
	Vec4 v2(1.0f, 2.0f, 3.05f, 4.0f);

	MATH_CHECK(v1[x] == 1.0f);
	MATH_CHECK(v1[y] == 2.0f);
	MATH_CHECK(v1[z] == 3.0f);
	MATH_CHECK(v1[w] == 4.0f);

	MATH_CHECK(v2[x] == 1.0f);
	MATH_CHECK(v2[y] == 2.0f);
	MATH_CHECK(v2[z] == 3.05f);
	MATH_CHECK(v2[w] == 4.0f);

	bvalue1 = v1.isEqual(v2);

	MATH_CHECK(bvalue1 == false);

	MATH_CHECK(v1[x] == 1.0f);
	MATH_CHECK(v1[y] == 2.0f);
	MATH_CHECK(v1[z] == 3.0f);
	MATH_CHECK(v1[w] == 4.0f);

	MATH_CHECK(v2[x] == 1.0f);
	MATH_CHECK(v2[y] == 2.0f);
	MATH_CHECK(v2[z] == 3.05f);
	MATH_CHECK(v2[w] == 4.0f);

}

// ---  End of File ---------------
