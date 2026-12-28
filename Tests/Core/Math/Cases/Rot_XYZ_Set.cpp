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

MATH_TEST(Rot_XYZ_Set)
{

	Rot Rx;
	Rot Ry;
	Rot Rz;

	// Rot_X Type Constructor:
	Rx.set(	Rot1::X, MATH_PI3);

	MATH_CHECK( Rx[m0] ==  1.0f );
	MATH_CHECK( Rx[m1] ==  0.0f );
	MATH_CHECK( Rx[m2] ==  0.0f );
	MATH_CHECK( Rx[m3] ==  0.0f );
	MATH_CHECK( Rx[m4] ==  0.0f );
	MATH_CHECK( EqualFloat(Rx[m5],   0.5f) );
	MATH_CHECK( EqualFloat(Rx[m6], 0.866f) );
	MATH_CHECK( Rx[m7] == 0.0f );
	MATH_CHECK( Rx[m8] == 0.0f );
	MATH_CHECK( EqualFloat(Rx[m9],-0.866f) );
	MATH_CHECK( EqualFloat(Rx[m10],0.5f  ) );
	MATH_CHECK( Rx[m11] == 0.0f );
	MATH_CHECK( Rx[m12] == 0.0f );
	MATH_CHECK( Rx[m13] == 0.0f );
	MATH_CHECK( Rx[m14] == 0.0f );
	MATH_CHECK( EqualFloat(Rx[m15],1.0f) );

	Ry.set(Rot1::Y, MATH_7PI8);

	MATH_CHECK( EqualFloat(Ry[m0],-0.9238f) );
	MATH_CHECK( Ry[m1] ==  0.0f );
	MATH_CHECK( EqualFloat(Ry[m2],-0.3826f) );
	MATH_CHECK( Ry[m3] == 0.0f );
	MATH_CHECK( Ry[m4] == 0.0f );
	MATH_CHECK( Ry[m5] == 1.0f );
	MATH_CHECK( Ry[m6] == 0.0f );
	MATH_CHECK( Ry[m7] == 0.0f );
	MATH_CHECK( EqualFloat(Ry[m8],0.3826f) );
	MATH_CHECK( Ry[m9] ==  0.0f );
	MATH_CHECK( EqualFloat(Ry[m10],-0.9238f) );
	MATH_CHECK( Ry[m11] == 0.0f );
	MATH_CHECK( Ry[m12] == 0.0f );
	MATH_CHECK( Ry[m13] == 0.0f );
	MATH_CHECK( Ry[m14] == 0.0f );
	MATH_CHECK( EqualFloat(Ry[m15],1.0f) );

	Rz.set(Rot1::Z, MATH_PI2);

	MATH_CHECK( EqualFloat(Rz[m0],0.0f) );
	MATH_CHECK( EqualFloat(Rz[m1],1.0f) );
	MATH_CHECK( Rz[m2] == 0.0f );
	MATH_CHECK( Rz[m3] == 0.0f );
	MATH_CHECK( EqualFloat(Rz[m4],-1.0f) );
	MATH_CHECK( EqualFloat(Rz[m5], 0.0f) );
	MATH_CHECK( Rz[m6] == 0.0f );
	MATH_CHECK( Rz[m7] == 0.0f );
	MATH_CHECK( Rz[m8] == 0.0f );
	MATH_CHECK( Rz[m9] == 0.0f );
	MATH_CHECK( Rz[m10] == 1.0f );
	MATH_CHECK( Rz[m11] == 0.0f );
	MATH_CHECK( Rz[m12] == 0.0f );
	MATH_CHECK( Rz[m13] == 0.0f );
	MATH_CHECK( Rz[m14] == 0.0f );
	MATH_CHECK( EqualFloat(Rz[m15],1.0f) );

	Mat4 R;

	R = Rx * Ry * Rz;

	//R.Print("R");
	Rot mTmp;

	mTmp.set(Rot3::XYZ, MATH_PI3,MATH_7PI8, MATH_PI2);

	//mTmp.Print("mTmp");

	MATH_CHECK( EqualFloat( R[m0], mTmp[m0]) );
	MATH_CHECK( EqualFloat( R[m1], mTmp[m1]) );
	MATH_CHECK( EqualFloat( R[m2], mTmp[m2]) );
	MATH_CHECK( EqualFloat( R[m3], mTmp[m3]) );
	MATH_CHECK( EqualFloat( R[m4], mTmp[m4]) );
	MATH_CHECK( EqualFloat( R[m5], mTmp[m5]) );
	MATH_CHECK( EqualFloat( R[m6], mTmp[m6]) );
	MATH_CHECK( EqualFloat( R[m7], mTmp[m7]) );
	MATH_CHECK( EqualFloat( R[m8], mTmp[m8]) );
	MATH_CHECK( EqualFloat( R[m9], mTmp[m9]) );
	MATH_CHECK( EqualFloat( R[m10], mTmp[m10]) );
	MATH_CHECK( EqualFloat( R[m11], mTmp[m11]) );
	MATH_CHECK( EqualFloat( R[m12], mTmp[m12]) );
	MATH_CHECK( EqualFloat( R[m13], mTmp[m13]) );
	MATH_CHECK( EqualFloat( R[m14], mTmp[m14]) );
	MATH_CHECK( EqualFloat( R[m15], mTmp[m15]) );

}

// ---  End of File ---------------
