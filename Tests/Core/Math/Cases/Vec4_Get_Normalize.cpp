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

MATH_TEST(Vec4_Get_Normalize)
{

	Vec4 v1(1.0f, 2.0f, 3.0f, 5.0f);
	Vec4 v2;

	v2 = v1.getNorm();

	MATH_CHECK(EqualFloat(v2[x], 0.1601f));
	MATH_CHECK(EqualFloat(v2[y], 0.3202f));
	MATH_CHECK(EqualFloat(v2[z], 0.4803f));
	MATH_CHECK(EqualFloat(v2[w], 0.8006f));

	MATH_CHECK((v1[x] == 1.0f));
	MATH_CHECK((v1[y] == 2.0f));
	MATH_CHECK((v1[z] == 3.0f));
	MATH_CHECK((v1[w] == 5.0f));
}

// ---  End of File ---------------
