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

static float Input_Sqrt2[]
{
	0.0f,
	0.5f,
	0.8f,
	2.0f,
	4.0f,
	1000.0f,
	5000.0f,
	10000.0f
};

MATH_TEST(Trig_InvSqrt)
{

	float Out[sizeof(Input_Sqrt2) / sizeof(Input_Sqrt2[0])]{0};

	float *pOut = &Out[0];
	for(float x : Input_Sqrt2)
	{
		*pOut++ = Trig::rsqrt(x + 0.01f);
	}

	MATH_CHECK(EqualFloat(Out[0], 10.0000f));
	MATH_CHECK(EqualFloat(Out[1],  1.4003f));
	MATH_CHECK(EqualFloat(Out[2],  1.1111f));
	MATH_CHECK(EqualFloat(Out[3],  0.7053f));
	MATH_CHECK(EqualFloat(Out[4],  0.4994f));
	MATH_CHECK(EqualFloat(Out[5],  0.0316f));
	MATH_CHECK(EqualFloat(Out[6],  0.0141f));
	MATH_CHECK(EqualFloat(Out[7],  0.0100f));

}

// ---  End of File ---
