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

bool Vec3_SubEqual_Vect_REF_TEST(Vec3 &r)
{
	static_cast<void>(r);
	return true;
}


MATH_TEST(Vec3_SubEqual_Vect)
{

	Vec3 A(2.0f, 3.0f, 4.0f);
	Vec3 B(21.0f, 31.0f, 41.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);

	MATH_CHECK(B[x] == 21.0f);
	MATH_CHECK(B[y] == 31.0f);
	MATH_CHECK(B[z] == 41.0f);

	//B -= A;
	bool status = Vec3_SubEqual_Vect_REF_TEST(B -= A);
	MATH_CHECK(status == true);

	MATH_CHECK(B[x] == 19.0f);
	MATH_CHECK(B[y] == 28.0f);
	MATH_CHECK(B[z] == 37.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);


}

// ---  End of File ---------------
