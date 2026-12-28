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

MATH_TEST(Rot_Set_Rot)
{

	// Axis and Angle Type Constructor:
	Vec3  v11( 2.0f, 53.0f, 24.0f);
	Rot Ra;

	Ra.set(Axis::AxisAngle, v11, MATH_PI3 );

	Rot R2;

	R2.Print("R2");

	MATH_CHECK(EqualFloat(R2[m0], 1.0f));
	MATH_CHECK(EqualFloat(R2[m1], 0.0f));
	MATH_CHECK(EqualFloat(R2[m2], 0.0f));
	MATH_CHECK(EqualFloat(R2[m3], 0.0f));
	MATH_CHECK(EqualFloat(R2[m4], 0.0f));
	MATH_CHECK(EqualFloat(R2[m5], 1.0f));
	MATH_CHECK(EqualFloat(R2[m6], 0.0f));
	MATH_CHECK(EqualFloat(R2[m7], 0.0f));
	MATH_CHECK(EqualFloat(R2[m8], 0.0f));
	MATH_CHECK(EqualFloat(R2[m9], 0.0f));
	MATH_CHECK(EqualFloat(R2[m10], 1.0f));
	MATH_CHECK(EqualFloat(R2[m11], 0.0f));
	MATH_CHECK(EqualFloat(R2[m12], 0.0f));
	MATH_CHECK(EqualFloat(R2[m13], 0.0f));
	MATH_CHECK(EqualFloat(R2[m14], 0.0f));
	MATH_CHECK(EqualFloat(R2[m15], 1.0f));

	MATH_CHECK(EqualFloat(Ra[m0], 0.500f));
	MATH_CHECK(EqualFloat(Ra[m1], 0.372f));
	MATH_CHECK(EqualFloat(Ra[m2], -0.781f));
	MATH_CHECK(EqualFloat(Ra[m3], 0.000f));
	MATH_CHECK(EqualFloat(Ra[m4], -0.341f));
	MATH_CHECK(EqualFloat(Ra[m5], 0.914f));
	MATH_CHECK(EqualFloat(Ra[m6], 0.217f));
	MATH_CHECK(EqualFloat(Ra[m7], 0.000f));
	MATH_CHECK(EqualFloat(Ra[m8], 0.795f));
	MATH_CHECK(EqualFloat(Ra[m9], 0.157f));
	MATH_CHECK(EqualFloat(Ra[m10], 0.584f));
	MATH_CHECK(EqualFloat(Ra[m11], 0.000f));
	MATH_CHECK(EqualFloat(Ra[m12], 0.000f));
	MATH_CHECK(EqualFloat(Ra[m13], 0.000f));
	MATH_CHECK(EqualFloat(Ra[m14], 0.000f));
	MATH_CHECK(EqualFloat(Ra[m15], 1.000f));

	R2.set(Ra);

	MATH_CHECK(EqualFloat(R2[m0], Ra[m0]));
	MATH_CHECK(EqualFloat(R2[m1], Ra[m1]));
	MATH_CHECK(EqualFloat(R2[m2], Ra[m2]));
	MATH_CHECK(EqualFloat(R2[m3], Ra[m3]));
	MATH_CHECK(EqualFloat(R2[m4], Ra[m4]));
	MATH_CHECK(EqualFloat(R2[m5], Ra[m5]));
	MATH_CHECK(EqualFloat(R2[m6], Ra[m6]));
	MATH_CHECK(EqualFloat(R2[m7], Ra[m7]));
	MATH_CHECK(EqualFloat(R2[m8], Ra[m8]));
	MATH_CHECK(EqualFloat(R2[m9], Ra[m9]));
	MATH_CHECK(EqualFloat(R2[m10], Ra[m10]));
	MATH_CHECK(EqualFloat(R2[m11], Ra[m11]));
	MATH_CHECK(EqualFloat(R2[m12], Ra[m12]));
	MATH_CHECK(EqualFloat(R2[m13], Ra[m13]));
	MATH_CHECK(EqualFloat(R2[m14], Ra[m14]));
	MATH_CHECK(EqualFloat(R2[m15], Ra[m15]));

	MATH_CHECK(EqualFloat(R2[m0], 0.500f));
	MATH_CHECK(EqualFloat(R2[m1], 0.372f));
	MATH_CHECK(EqualFloat(R2[m2], -0.781f));
	MATH_CHECK(EqualFloat(R2[m3], 0.000f));
	MATH_CHECK(EqualFloat(R2[m4], -0.341f));
	MATH_CHECK(EqualFloat(R2[m5], 0.914f));
	MATH_CHECK(EqualFloat(R2[m6], 0.217f));
	MATH_CHECK(EqualFloat(R2[m7], 0.000f));
	MATH_CHECK(EqualFloat(R2[m8], 0.795f));
	MATH_CHECK(EqualFloat(R2[m9], 0.157f));
	MATH_CHECK(EqualFloat(R2[m10], 0.584f));
	MATH_CHECK(EqualFloat(R2[m11], 0.000f));
	MATH_CHECK(EqualFloat(R2[m12], 0.000f));
	MATH_CHECK(EqualFloat(R2[m13], 0.000f));
	MATH_CHECK(EqualFloat(R2[m14], 0.000f));
	MATH_CHECK(EqualFloat(R2[m15], 1.000f));

}

// ---  End of File ---------------
