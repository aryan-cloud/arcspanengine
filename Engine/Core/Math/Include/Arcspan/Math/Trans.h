//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

#include "Mat4.h"

namespace Arcspan::Math
{
	class Trans final : public Mat4
	{
	public:


		// Big 4
		Trans();
		Trans &operator = (const Trans &) = default;
		Trans(const Trans &) = default;
		~Trans() = default;

		// Big 6
		Trans(Trans &&) = default;
		Trans &operator = (Trans &&) = default;

		// Constructors
		Trans(const float tx, const float ty, const float tz);
		explicit Trans(const Vec3 &vTrans);
		explicit Trans(const enum Identity_enum);

		// Set
		void set(const float tx, const float ty, const float tz);
		void set(const Vec3 &vTrans);
		void set(const enum Identity_enum);

	};
}


//--- End of File ---
