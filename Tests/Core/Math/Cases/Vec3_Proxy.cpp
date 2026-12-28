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

MATH_TEST(Vec3_Proxy)
{


	Vec3 A(1, 2, 3);
	Vec3 B(3, 4, 5);
	Vec3 C(3, 4, 5);

	float val;

	val = A.len();
	MATH_CHECK(EqualFloatStrict(val, 3.7416f));

	val = B.len();
	MATH_CHECK(EqualFloatStrict(val, 7.0710f));

	val = C.len();
	MATH_CHECK(EqualFloatStrict(val, 7.0710f));

	if (B.len() > A.len())
	{
		MATH_CHECK(true);
	}
	else
	{
		MATH_CHECK(false);
	}

	if (B.len() < A.len())
	{
		MATH_CHECK(false);
	}
	else
	{
		MATH_CHECK(true);
	}

	if (B.len() == A.len())
	{
		MATH_CHECK(false);
	}
	else
	{
		MATH_CHECK(true);
	}

	if (B.len() == C.len())
	{
		MATH_CHECK(true);
	}
	else
	{
		MATH_CHECK(false);
	}


	if (B.len() >= A.len())
	{
		MATH_CHECK(true);
	}
	else
	{
		MATH_CHECK(false);
	}

	if (B.len() >= C.len())
	{
		MATH_CHECK(true);
	}
	else
	{
		MATH_CHECK(false);
	}

	if (B.len() <= A.len())
	{
		MATH_CHECK(false);
	}
	else
	{
		MATH_CHECK(true);
	}

	if (B.len() <= C.len())
	{
		MATH_CHECK(true);
	}
	else
	{
		MATH_CHECK(false);
	}

	if (B.len() != C.len())
	{
		MATH_CHECK(false);
	}
	else
	{
		MATH_CHECK(true);
	}


	// These len need to converted to float before multiplication
	val = A.len() * B.len();
	MATH_CHECK(EqualFloatStrict(val, 26.4575f));


}



// ---  End of File ---------------
