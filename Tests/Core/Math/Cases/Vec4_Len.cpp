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

MATH_TEST(Vec4_Len)
{

	Vec4 v1(1.0f, 2.0f, 3.0f, 4.0f);
	float value;

	MATH_CHECK(v1[x] == 1.0f);
	MATH_CHECK(v1[y] == 2.0f);
	MATH_CHECK(v1[z] == 3.0f);
	MATH_CHECK(v1[w] == 4.0f);

	value = v1.len();

	MATH_CHECK(EqualFloat(value, 5.4772f));

	MATH_CHECK(v1[x] == 1.0f);
	MATH_CHECK(v1[y] == 2.0f);
	MATH_CHECK(v1[z] == 3.0f);
	MATH_CHECK(v1[w] == 4.0f);

}

// ---  End of File ---------------
