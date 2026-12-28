//-----------------------------------------------------------------------------
// Copyright 2025,, Ed Keenan, all rights reserved.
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

MATH_TEST(Rot_SET_RotOrient)
{

	// Orientation Type Constructor:
	Vec3  v15( 2.0f, 53.0f, 24.0f);
	Vec3  v16( 0.0f, -24.0f, 53.0f);
	Rot m56;
	m56.set(Orient::LocalToWorld, v15, v16 );

	MATH_CHECK( EqualFloat(m56[m0],-0.9994f) );
	MATH_CHECK( EqualFloat(m56[m1], 0.0313f) );
	MATH_CHECK( EqualFloat(m56[m2], 0.0142f) );
	MATH_CHECK( (m56[m3] == 0.0f) );
	MATH_CHECK( EqualFloat(m56[m4], 0.0000f) );
	MATH_CHECK( EqualFloat(m56[m5],-0.4125f) );
	MATH_CHECK( EqualFloat(m56[m6], 0.9110f) );
	MATH_CHECK( (m56[m7] == 0.0f) );
	MATH_CHECK( EqualFloat(m56[m8],  0.0344f) );
	MATH_CHECK( EqualFloat(m56[m9],  0.9104f) );
	MATH_CHECK( EqualFloat(m56[m10], 0.4123f) );
	MATH_CHECK( (m56[m11] == 0.0f) );
	MATH_CHECK( (m56[m12] == 0.0f) );
	MATH_CHECK( (m56[m13] == 0.0f) );
	MATH_CHECK( (m56[m14] == 0.0f) );
	MATH_CHECK( EqualFloat(m56[m15],1.0f) );

}

// ---  End of File ---------------
