//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

#include "Vec3.h"

namespace Arcspan::Math
{
	class Vec3App
	{

	public:

		// Suggested Interface

		// lerp
		static void Lerp(Vec3 &out, const Vec3 &a, const Vec3 &b, const float t);

		// lerp array
		static void LerpArray(Vec3 *out, const Vec3 *a, const Vec3 *b, const float t, const int numVects);


	};
}




/**** END of VectApp.h *******************************************************/
