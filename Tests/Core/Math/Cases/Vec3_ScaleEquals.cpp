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


bool Vec3_ScaleEquals_REF_TEST(Vec3 &r)
{
	static_cast<void>(r);
	return true;
}


MATH_TEST(Vec3_ScaleEquals)
{

	Vec3 A(2.0f, 3.0f, 4.0f);
	const float s = 5.0f;

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);

	//A *= s;
	bool status = Vec3_ScaleEquals_REF_TEST(A *= s);
	MATH_CHECK(status == true);

	MATH_CHECK(A[x] == 10.0f);
	MATH_CHECK(A[y] == 15.0f);
	MATH_CHECK(A[z] == 20.0f);

}

// ---  End of File ---------------
