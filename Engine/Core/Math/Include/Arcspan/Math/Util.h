//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

namespace Arcspan::Math
{
	class Util
	{
	public:
		static bool isEqual(const float a, const float b, const float epsilon);
		static bool isNotEqual(const float a, const float b, const float epsilon);
		static bool isOne(const float a, const float epsilon);
		static bool isNonZero(const float a, const float epsilon);
		static bool isZero(const float a, const float epsilon);
	};
}


//--- End of File ---
