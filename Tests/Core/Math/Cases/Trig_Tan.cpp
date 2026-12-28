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

static float AngleTest_0_2PI_C[] // 0-2PI
{
	0.0f,
	1.0f * MATH_PI8,
	2.0f * MATH_PI8,
	3.0f * MATH_PI8,
	4.0f * MATH_PI8,
	5.0f * MATH_PI8,
	6.0f * MATH_PI8,
	7.0f * MATH_PI8,
	8.0f * MATH_PI8,
	9.0f * MATH_PI8,
	10.0f * MATH_PI8,
	11.0f * MATH_PI8,
	12.0f * MATH_PI8,
	13.0f * MATH_PI8,
	14.0f * MATH_PI8,
	15.0f * MATH_PI8,
	16.0f * MATH_PI8
};

MATH_TEST(Trig_Tan)
{

	float OutAngle[sizeof(AngleTest_0_2PI_C) / sizeof(AngleTest_0_2PI_C[0])]{0};

	float *pOut = &OutAngle[0];
	for(float x : AngleTest_0_2PI_C)
	{
		*pOut++ = Trig::tan(x + 0.15f);
	}

	MATH_CHECK(EqualFloat(OutAngle[0],   0.1511f));
	MATH_CHECK(EqualFloat(OutAngle[1],   0.6031f));
	MATH_CHECK(EqualFloat(OutAngle[2],   1.3561f));
	MATH_CHECK(EqualFloat(OutAngle[3],   4.0391f));
	MATH_CHECK(EqualFloat(OutAngle[4],  -6.6166f));
	MATH_CHECK(EqualFloat(OutAngle[5],  -1.6581f));
	MATH_CHECK(EqualFloat(OutAngle[6],  -0.7374f));
	MATH_CHECK(EqualFloat(OutAngle[7],  -0.2476f));
	MATH_CHECK(EqualFloat(OutAngle[8],   0.1511f));
	MATH_CHECK(EqualFloat(OutAngle[9],   0.6031f));
	MATH_CHECK(EqualFloat(OutAngle[10],  1.3561f));
	MATH_CHECK(EqualFloat(OutAngle[11],  4.0391f));
	MATH_CHECK(EqualFloat(OutAngle[12], -6.6166f));
	MATH_CHECK(EqualFloat(OutAngle[13], -1.6581f));
	MATH_CHECK(EqualFloat(OutAngle[14], -0.7374f));
	MATH_CHECK(EqualFloat(OutAngle[15], -0.2476f));
	MATH_CHECK(EqualFloat(OutAngle[16],  0.1511f));

}

// ---  End of File ---
