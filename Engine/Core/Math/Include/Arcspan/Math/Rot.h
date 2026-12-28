//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

#include "Mat4.h"

namespace Arcspan::Math
{
	class Rot final : public Mat4
	{
	public:


		// Big 4
		Rot();
		Rot &operator = (const Rot &) = default;
		Rot(const Rot &) = default;
		~Rot() = default;

		// Big 6
		Rot(Rot &&) = default;
		Rot &operator = (Rot &&) = default;

		// Copies all elements, including when the input is not a pure rotation.
		Rot(const Mat4& m);


		explicit Rot(const enum Identity_enum);
		Rot(const Rot1 type, const float angle);
		Rot(const Rot3 mode, const float angle_0, const float angle_1, const float angle_2);
		// UnitAxisAngle requires an approximately unit axis. Invalid axis-angle input yields identity.
		Rot(const Axis mode, const Vec3 &vAxis, const float angle_radians);
		// Invalid forward yields identity. Unusable up selects the least-aligned cardinal axis.
		Rot(const Orient type, const Vec3 &dof, const Vec3 &up);

		void set(const enum Identity_enum);
		void set(const Rot &);
		void set(const Rot1 type, const float angle);
		void set(const Rot3 mode, const float angle_0, const float angle_1, const float angle_2);
		void set(const Axis mode, const Vec3 &vAxis, const float angle_radians);
		void set(const Orient, const Vec3 &dof, const Vec3 &up);

	private:


	};
}


//--- End of File ---
