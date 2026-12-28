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

bool Vec3_MultEqual_Mat4_REF_TEST(Vec4 &r,Vec4 &vOut)
{
	vOut = r;
	return true;
}


MATH_TEST(Vec3_MultEqual_Mat4)
{
	Vec3 vA(2.0f, 3.0f, 4.0f);

	MATH_CHECK(vA[x] == 2.0f);
	MATH_CHECK(vA[y] == 3.0f);
	MATH_CHECK(vA[z] == 4.0f);

	Vec4 V0(1.0f, 2.0f, 3.0f,0.0f);
	Vec4 V1(7.0f, 6.0f, 5.0f,0.0f);
	Vec4 V2(-4.0f, -2.0f, -1.0f,0.0f);
	Vec4 V3(0, 0, 0, 1);

	Mat4 M(V0, V1, V2,V3);

	MATH_CHECK(M[m0] == 1.0f);
	MATH_CHECK(M[m1] == 2.0f);
	MATH_CHECK(M[m2] == 3.0f);
	MATH_CHECK(M[m3] == 0.0f);
	MATH_CHECK(M[m4] == 7.0f);
	MATH_CHECK(M[m5] == 6.0f);
	MATH_CHECK(M[m6] == 5.0f);
	MATH_CHECK(M[m7] == 0.0f);
	MATH_CHECK(M[m8] == -4.0f);
	MATH_CHECK(M[m9] == -2.0f);
	MATH_CHECK(M[m10] == -1.0f);
	MATH_CHECK(M[m11] == 0.0f);
	MATH_CHECK(M[m12] == 0.0f);
	MATH_CHECK(M[m13] == 0.0f);
	MATH_CHECK(M[m14] == 0.0f);
	MATH_CHECK(EqualFloat(M[m15], 1.0f));

	//vA *= M;
	Vec4 vOut;
	bool status = Vec3_MultEqual_Mat4_REF_TEST(Vec4(vA,1) *= M, vOut);
	MATH_CHECK(status == true);

	MATH_CHECK(M[m0] == 1.0f);
	MATH_CHECK(M[m1] == 2.0f);
	MATH_CHECK(M[m2] == 3.0f);
	MATH_CHECK(M[m3] == 0.0f);
	MATH_CHECK(M[m4] == 7.0f);
	MATH_CHECK(M[m5] == 6.0f);
	MATH_CHECK(M[m6] == 5.0f);
	MATH_CHECK(M[m7] == 0.0f);
	MATH_CHECK(M[m8] == -4.0f);
	MATH_CHECK(M[m9] == -2.0f);
	MATH_CHECK(M[m10] == -1.0f);
	MATH_CHECK(M[m11] == 0.0f);
	MATH_CHECK(M[m12] == 0.0f);
	MATH_CHECK(M[m13] == 0.0f);
	MATH_CHECK(M[m14] == 0.0f);
	MATH_CHECK(EqualFloat(M[m15], 1.0f));

	// cannot check vA externally since its expiring rvalue
	MATH_CHECK(EqualFloat(vOut[x], 7.0f));
	MATH_CHECK(EqualFloat(vOut[y], 14.0f));
	MATH_CHECK(EqualFloat(vOut[z], 17.0f));
	MATH_CHECK(EqualFloat(vOut[w], 1.0f));

}

// ---  End of File ---------------
