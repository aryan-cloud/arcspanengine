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

MATH_TEST(Vec3_Set_Accessors_get)
{

	Vec3 A(2.0f, 3.0f, 4.0f);

	MATH_CHECK(A.x() == 2.0f);
	MATH_CHECK(A.y() == 3.0f);
	MATH_CHECK(A.z() == 4.0f);

	float tx, ty, tz;

	A.x(13.0f);
	A.y(14.0f);
	A.z(15.0f);

	MATH_CHECK(A.x() == 13.0f);
	MATH_CHECK(A.y() == 14.0f);
	MATH_CHECK(A.z() == 15.0f);

	tx = A.x();
	ty = A.y();
	tz = A.z();

	MATH_CHECK(tx == 13.0f);
	MATH_CHECK(ty == 14.0f);
	MATH_CHECK(tz == 15.0f);

}

// ---  End of File ---------------
