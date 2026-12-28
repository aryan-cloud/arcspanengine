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

static float Input_Minus_1[]
{
	-1.0f + 0 * 0.25f,
	-1.0f + 1 * 0.25f,
	-1.0f + 2 * 0.25f,
	-1.0f + 3 * 0.25f,
	-1.0f + 4 * 0.25f,
	-1.0f + 5 * 0.25f,
	-1.0f + 6 * 0.25f,
	-1.0f + 7 * 0.25f,
	-1.0f + 8 * 0.25f
};

MATH_TEST(Trig_ACos)
{

	float OutAngle[sizeof(Input_Minus_1) / sizeof(Input_Minus_1[0])]{0};

	float *pOut = &OutAngle[0];
	for(float x : Input_Minus_1)
	{
		*pOut++ = Trig::acos(x);
	}

	MATH_CHECK(EqualFloat(OutAngle[0], 3.1416f));
	MATH_CHECK(EqualFloat(OutAngle[1], 2.4189f));
	MATH_CHECK(EqualFloat(OutAngle[2], 2.0944f));
	MATH_CHECK(EqualFloat(OutAngle[3], 1.8235f));
	MATH_CHECK(EqualFloat(OutAngle[4], 1.5708f));
	MATH_CHECK(EqualFloat(OutAngle[5], 1.3181f));
	MATH_CHECK(EqualFloat(OutAngle[6], 1.0472f));
	MATH_CHECK(EqualFloat(OutAngle[7], 0.7227f));
	MATH_CHECK(EqualFloat(OutAngle[8], 0.0000f));

}

// ---  End of File ---
