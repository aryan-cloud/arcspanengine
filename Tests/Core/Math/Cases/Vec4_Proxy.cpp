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

MATH_TEST(Vec4_Proxy)
{

	Vec4 A(1, 2, 3, 4);
	Vec4 B(3, 4, 5, 2);
	Vec4 C(3, 4, 2, 5);

	float val;

	val = A.len();
	MATH_CHECK(EqualFloatStrict(val, 5.4772f));

	val = B.len();
	MATH_CHECK(EqualFloatStrict(val, 7.3484f));

	val = C.len();
	MATH_CHECK(EqualFloatStrict(val, 7.3484f));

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


	val = A.len() * B.len();
	MATH_CHECK(EqualFloatStrict(val, 40.2486f));

	const Vec4Proxy lengthA(A.x(), A.y(), A.z(), A.w());
	const Vec4Proxy lengthB(B.x(), B.y(), B.z(), B.w());
	MATH_CHECK(EqualFloatStrict(lengthA * lengthB, val));
}



// ---  End of File ---------------
