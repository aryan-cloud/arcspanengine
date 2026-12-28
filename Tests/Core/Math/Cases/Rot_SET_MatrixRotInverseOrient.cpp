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

MATH_TEST(Rot_SET_RotInverseOrient)
{

	// Orientation Type Constructor:
	Vec3  v17( 2.0f, 53.0f, 24.0f);
	Vec3  v18( 0.0f, -24.0f, 53.0f);
	Rot m57;
	m57.set(Orient::WorldToLocal, v17, v18 );

	MATH_CHECK( EqualFloat(m57[m0],-0.9994f) );
	MATH_CHECK( EqualFloat(m57[m1], 0.0000f) );
	MATH_CHECK( EqualFloat(m57[m2], 0.0344f) );
	MATH_CHECK( (m57[m3] == 0.0f) );
	MATH_CHECK( EqualFloat(m57[m4], 0.0313f) );
	MATH_CHECK( EqualFloat(m57[m5],-0.4125f) );
	MATH_CHECK( EqualFloat(m57[m6], 0.9104f) );
	MATH_CHECK( (m57[m7] == 0.0f) );
	MATH_CHECK( EqualFloat(m57[m8],  0.0142f) );
	MATH_CHECK( EqualFloat(m57[m9],  0.9110f) );
	MATH_CHECK( EqualFloat(m57[m10], 0.4123f) );
	MATH_CHECK( (m57[m11] == 0.0f) );
	MATH_CHECK( (m57[m12] == 0.0f) );
	MATH_CHECK( (m57[m13] == 0.0f) );
	MATH_CHECK( (m57[m14] == 0.0f) );
	MATH_CHECK( EqualFloat(m57[m15],1.0f) );


}

// ---  End of File ---------------
