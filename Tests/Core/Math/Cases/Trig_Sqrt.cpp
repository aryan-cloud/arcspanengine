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

static float Input_Sqrt[]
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

MATH_TEST(Trig_Sqrt)
{

	float Out[sizeof(Input_Sqrt) / sizeof(Input_Sqrt[0])]{0};

	float *pOut = &Out[0];
	for(float x : Input_Sqrt)
	{
		*pOut++ = Trig::sqrt(x);
	}

	MATH_CHECK(EqualFloat(Out[0],   0.0000f));
	MATH_CHECK(EqualFloat(Out[1],   0.7071f));
	MATH_CHECK(EqualFloat(Out[2],   0.8944f));
	MATH_CHECK(EqualFloat(Out[3],   1.4142f));
	MATH_CHECK(EqualFloat(Out[4],   2.0000f));
	MATH_CHECK(EqualFloat(Out[5],  31.6228f));
	MATH_CHECK(EqualFloat(Out[6],  70.7107f));
	MATH_CHECK(EqualFloat(Out[7], 100.0000f));

}

// ---  End of File ---
