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

float constTestAccessor(const Vec4 &t)
{
	return (t.x() + t.y() + t.z() + t.w());
}

MATH_TEST(Vec4_Get_Accessors_const)
{

	Vec4 A(2.0f, 3.0f, 4.0f, 5.0f);

	const float sum = constTestAccessor(A);

	MATH_CHECK(sum == 14.0f);

	MATH_CHECK(A.x() == 2.0f);
	MATH_CHECK(A.y() == 3.0f);
	MATH_CHECK(A.z() == 4.0f);
	MATH_CHECK(A.w() == 5.0f);

}

// ---  End of File ---------------
