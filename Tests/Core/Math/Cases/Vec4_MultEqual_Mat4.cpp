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

bool Vec4_MultEqual_Mat4_REF_TEST(Vec4 &r)
{
	static_cast<void>(r);
	return true;
}


MATH_TEST(Vec4_MultEqual_Mat4)
{

	Vec4 vA(2.0f, 3.0f, 4.0f, -2.0f);

	MATH_CHECK(vA[x] == 2.0f);
	MATH_CHECK(vA[y] == 3.0f);
	MATH_CHECK(vA[z] == 4.0f);
	MATH_CHECK(vA[w] == -2.0f);

	Vec4 V0(1.0f, 2.0f, 3.0f, 4.0f);
	Vec4 V1(7.0f, 6.0f, 5.0f, 3.0f);
	Vec4 V2(-4.0f, -2.0f, -1.0f, -4.0f);
	Vec4 V3(9.0f, -7.0f, -2.0f, 5.0f);

	Mat4 M(V0, V1, V2, V3);

	MATH_CHECK(M[m0] == 1.0f);
	MATH_CHECK(M[m1] == 2.0f);
	MATH_CHECK(M[m2] == 3.0f);
	MATH_CHECK(M[m3] == 4.0f);
	MATH_CHECK(M[m4] == 7.0f);
	MATH_CHECK(M[m5] == 6.0f);
	MATH_CHECK(M[m6] == 5.0f);
	MATH_CHECK(M[m7] == 3.0f);
	MATH_CHECK(M[m8] == -4.0f);
	MATH_CHECK(M[m9] == -2.0f);
	MATH_CHECK(M[m10] == -1.0f);
	MATH_CHECK(M[m11] == -4.0f);
	MATH_CHECK(M[m12] == 9.0f);
	MATH_CHECK(M[m13] == -7.0f);
	MATH_CHECK(M[m14] == -2.0f);
	MATH_CHECK(EqualFloat(M[m15],5.0f));

	//vA *= M;
	bool status = Vec4_MultEqual_Mat4_REF_TEST(vA *= M);
	MATH_CHECK(status == true);

	MATH_CHECK(M[m0] == 1.0f);
	MATH_CHECK(M[m1] == 2.0f);
	MATH_CHECK(M[m2] == 3.0f);
	MATH_CHECK(M[m3] == 4.0f);
	MATH_CHECK(M[m4] == 7.0f);
	MATH_CHECK(M[m5] == 6.0f);
	MATH_CHECK(M[m6] == 5.0f);
	MATH_CHECK(M[m7] == 3.0f);
	MATH_CHECK(M[m8] == -4.0f);
	MATH_CHECK(M[m9] == -2.0f);
	MATH_CHECK(M[m10] == -1.0f);
	MATH_CHECK(M[m11] == -4.0f);
	MATH_CHECK(M[m12] == 9.0f);
	MATH_CHECK(M[m13] == -7.0f);
	MATH_CHECK(M[m14] == -2.0f);
	MATH_CHECK(EqualFloat(M[m15], 5.0f));

	MATH_CHECK(EqualFloat(vA[x], -11.0f));
	MATH_CHECK(EqualFloat(vA[y],  28.0f));
	MATH_CHECK(EqualFloat(vA[z],  21.0f));
	MATH_CHECK(EqualFloat(vA[w],  -9.0f));

}

// ---  End of File ---------------
