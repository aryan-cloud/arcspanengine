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

static float Input_Minus_11[]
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

MATH_TEST(Trig_ASin)
{

	float OutAngle[sizeof(Input_Minus_11) / sizeof(Input_Minus_11[0])]{0};

	float *pOut = &OutAngle[0];
	for(float x : Input_Minus_11)
	{
		*pOut++ = Trig::asin(x);
	}

	MATH_CHECK(EqualFloat(OutAngle[0], -1.5708f));
	MATH_CHECK(EqualFloat(OutAngle[1], -0.8481f));
	MATH_CHECK(EqualFloat(OutAngle[2], -0.5236f));
	MATH_CHECK(EqualFloat(OutAngle[3], -0.2527f));
	MATH_CHECK(EqualFloat(OutAngle[4], 0.0000f));
	MATH_CHECK(EqualFloat(OutAngle[5], 0.2527f));
	MATH_CHECK(EqualFloat(OutAngle[6], 0.5236f));
	MATH_CHECK(EqualFloat(OutAngle[7], 0.8481f));
	MATH_CHECK(EqualFloat(OutAngle[8], 1.5708f));

}

// ---  End of File ---
