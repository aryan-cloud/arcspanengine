//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

namespace Arcspan::Math
{
	class Trig
	{
	public:


		static float cos(const float  angle_radians);
		static float sin(const float  angle_radians);
		static float tan(const float  val);
		static float atan(const float val);
		static float atan2(const float x, const float y);
		static float acos(const float val );
		static float asin(const float val );
		static void  cossin(float& cos, float& sin, const float angle_radians);
		static float sqrt(const float val);
		static float rsqrt(const float val);
	};
}


//--- End of File ---
