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

bool Vec4_ScaleEquals_REF_TEST(Vec4 &r)
{
	static_cast<void>(r);
	return true;
}


MATH_TEST(Vec4_ScaleEquals)
{

	Vec4 A(2.0f, 3.0f, 4.0f, 5.0f);
	const float s = 5.0f;

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);

	//A *= s;
	bool status = Vec4_ScaleEquals_REF_TEST(A *= s);
	MATH_CHECK(status == true);

	MATH_CHECK(A[x] == 10.0f);
	MATH_CHECK(A[y] == 15.0f);
	MATH_CHECK(A[z] == 20.0f);
	MATH_CHECK(A[w] == 25.0f);

}

// ---  End of File ---------------
