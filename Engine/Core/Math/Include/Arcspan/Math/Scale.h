//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

#include "Mat4.h"

namespace Arcspan::Math
{
	class Scale final : public Mat4
	{
	public:


		// Big 4
		Scale();
		Scale &operator = (const Scale &) = default;
		Scale(const Scale &) = default;
		~Scale() = default;

		// Big 6
		Scale(Scale &&) = default;
		Scale &operator = (Scale &&) = default;

		// Constructors
		Scale(const float sx, const float sy, const float sz);
		explicit Scale(const Vec3 &vScale);
		explicit Scale(const enum Identity_enum);

		// Set
		void set(const float sx, const float sy, const float sz);
		void set(const Vec3 &vScale);
		void set(const enum Identity_enum);

	};
}


//--- End of File ---
