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

bool Vec4_SubEqual_Vec4_REF_TEST(Vec4 &r)
{
	static_cast<void>(r);
	return true;
}


MATH_TEST(Vec4_SubEqual_Vec4)
{

	Vec4 A(2.0f, 3.0f, 4.0f, 5.0F);
	Vec4 B(21.0f, 31.0f, 41.0f, 51.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);

	MATH_CHECK(B[x] == 21.0f);
	MATH_CHECK(B[y] == 31.0f);
	MATH_CHECK(B[z] == 41.0f);
	MATH_CHECK(B[w] == 51.0f);

	//B -= A;
	bool status = Vec4_SubEqual_Vec4_REF_TEST(B -= A);
	MATH_CHECK(status == true);

	MATH_CHECK(B[x] == 19.0f);
	MATH_CHECK(B[y] == 28.0f);
	MATH_CHECK(B[z] == 37.0f);
	MATH_CHECK(B[w] == 46.0f);

	MATH_CHECK(A[x] == 2.0f);
	MATH_CHECK(A[y] == 3.0f);
	MATH_CHECK(A[z] == 4.0f);
	MATH_CHECK(A[w] == 5.0f);


}

// ---  End of File ---------------
