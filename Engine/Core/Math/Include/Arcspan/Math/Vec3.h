//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

#include "Constants.h"
#include "Enum.h"
#include "Vec3Proxy.h"

namespace Arcspan::Math
{
	namespace Detail::Scalar { struct Vec3Kernel; struct QuatKernel; struct TransformKernel; struct BatchKernel; }
	namespace Detail::SSE2 { struct Vec3Kernel; struct QuatKernel; struct TransformKernel; struct BatchKernel; }
	// forward declare
	class Mat4;
	class Mat3;
	class Vec4;
	class Trans;
	class Scale;
	class Rot;

	// -----------------------------------------------------------
	//
	// Vec3
	//   True 3 element vector...
	//     its aligned to 16 bytes
	//     the fourth float-sized slot is padding
	//
	//   v3  = | x  y  z  - |
	//
	// -----------------------------------------------------------

	class alignas(16) Vec3 final
	{
	public:


		// Big 4
		Vec3();
		Vec3(const Vec3 &inV) = default;
		Vec3 &operator=(const Vec3 &v) = default;
		~Vec3() = default;

		// Big 6
		Vec3(Vec3 &&) = default;
		Vec3 &operator = (Vec3 &&) = default;

		// Constructors
		Vec3(const float in_x, const float in_y, const float in_z);

		// Forces User to explicitly do the cast or constructor call with explicit
		explicit Vec3(const Vec4 &v);
		Vec3 &operator=(const Vec4 &v);

		// Bracket
		float &operator[] (const enum x_enum);
		float &operator[] (const enum y_enum);
		float &operator[] (const enum z_enum);

		float operator[] (const enum x_enum) const;
		float operator[] (const enum y_enum) const;
		float operator[] (const enum z_enum) const;

		// Accessors - Robin's suggestion
		void x(const float v);
		void y(const float v);
		void z(const float v);

		float x() const;
		float y() const;
		float z() const;

		// add operators
		Vec3 operator + (void) const;
		Vec3 operator + (const Vec3 &inV) const;
		Vec3 &operator += (const Vec3 &inV);

		// sub operators
		Vec3 operator - (const Vec3 &inV) const;
		Vec3 &operator -= (const Vec3 &inV);
		Vec3 operator - (void) const;

		// scale operators
		Vec3 operator * (const float scale) const;
		friend Vec3 operator *(const float scale, const Vec3 &inV);
		Vec3 &operator *= (const float scale);

		// Vec3 * Mat3
		Vec3 operator* (const Mat3 &m) const;
		Vec3 &operator*= (const Mat3 &m);

		// Vector functions
		// Zero or non-finite input produces a zero vector.
		Vec3 &norm(void) noexcept;
		Vec3 getNorm(void) const noexcept;
		float dot(const Vec3 &vIn) const;
		Vec3 cross(const Vec3 &vIn) const;
		//float len() const;
		Vec3Proxy len(void) const;
		// Returns radians in [0, pi], or zero for a zero or non-finite input.
		float getAngle(const Vec3 &vIn) const noexcept;

		// set
		void set(const float inX, const float inY, const float inZ);
		void set(const Vec3 &A);
		void set(const Vec4 &A);

		// comparison
		bool isEqual(const Vec3 &v, const float epsilon = MATH_TOLERANCE) const;
		bool isZero(const float epsilon = MATH_TOLERANCE) const;

		// for printing
		void Print(const char *pName) const;

	private:

		friend Mat4;
		friend Mat3;
		friend Vec4;
		friend Trans;
		friend Scale;
		friend Rot;
		friend struct Detail::Scalar::Vec3Kernel;
		friend struct Detail::SSE2::Vec3Kernel;
		friend struct Detail::Scalar::QuatKernel;
		friend struct Detail::SSE2::QuatKernel;
		friend struct Detail::Scalar::TransformKernel;
		friend struct Detail::SSE2::TransformKernel;
		friend struct Detail::Scalar::BatchKernel;
		friend struct Detail::SSE2::BatchKernel;

		struct Components {};
		constexpr Vec3(Components, float x, float y, float z) noexcept : _vx(x), _vy(y), _vz(z) {}

		float _vx;
		float _vy;
		float _vz;
	};
}


//--- End of File ---
