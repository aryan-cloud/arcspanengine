//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

#include "Vec4.h"
#include "Mat4.h"

namespace Arcspan::Math
{
	class alignas(16) Mat3 final
	{
	public:


		// Big 4
		Mat3();
		Mat3 &operator = (const Mat3 &A) = default;
		Mat3(const Mat3 &tM) = default;
		~Mat3() = default;

		// Big 6
		//Mat3(Mat3 &&) = default;
		//Mat3 &operator=(Mat3 &&) = default;

		Mat3(const Vec3 &tV0, const Vec3 &tV1, const Vec3 &tV2);

		explicit Mat3(const Mat4 &m);
		explicit Mat3(const enum Identity_enum);

		// Get
		Vec3 get(const Row3 type) const;

		// Set
		void set(const Mat3 &mIn);
		void set(const enum Identity_enum);
		void set(const Row3 type, const Vec3 &V);

		void set(const Vec3 &V0, const Vec3 &V1, const Vec3 &V2);

		// bracket operators
		float &operator[] (const enum m0_enum);
		float &operator[] (const enum m1_enum);
		float &operator[] (const enum m2_enum);

		float &operator[] (const enum m4_enum);
		float &operator[] (const enum m5_enum);
		float &operator[] (const enum m6_enum);

		float &operator[] (const enum m8_enum);
		float &operator[] (const enum m9_enum);
		float &operator[] (const enum m10_enum);

		float operator[] (const enum m0_enum) const;
		float operator[] (const enum m1_enum) const;
		float operator[] (const enum m2_enum) const;

		float operator[] (const enum m4_enum) const;
		float operator[] (const enum m5_enum) const;
		float operator[] (const enum m6_enum) const;

		float operator[] (const enum m8_enum) const;
		float operator[] (const enum m9_enum) const;
		float operator[] (const enum m10_enum) const;

		// Accessor
		void m0(const float v);
		void m1(const float v);
		void m2(const float v);

		void m4(const float v);
		void m5(const float v);
		void m6(const float v);

		void m8(const float v);
		void m9(const float v);
		void m10(const float v);

		float m0() const;
		float m1() const;
		float m2() const;

		float m4() const;
		float m5() const;
		float m6() const;

		float m8() const;
		float m9() const;
		float m10() const;

		// Determinant
		float det() const;

		// Transpose
		Mat3 &T(void);
		Mat3 getT(void)const;

		// Inverse
		// On failure, out is unchanged. Input and output may alias.
		[[nodiscard]] bool tryInverse(Mat3& out) const noexcept;
		// Throws std::domain_error if inversion fails.
		Mat3 getInv(void) const;
		Mat3 &inv(void);

		// Comparison
		bool isEqual(const Mat3 &A, const float epsilon = MATH_TOLERANCE) const;
		bool isIdentity(const float epsilon = MATH_TOLERANCE) const;

		// Add operators
		Mat3 operator + (void) const;
		Mat3 operator + (const Mat3 &A) const;
		Mat3 &operator += (const Mat3 &A);

		// Sub operators
		Mat3 operator - (void) const;
		Mat3 operator - (const Mat3 &A) const;
		Mat3 &operator -= (const Mat3 &A);

		// Scale operators
		Mat3 operator * (const float s) const;
		friend Mat3 operator *(const float scale, const Mat3 &A);
		Mat3 &operator *= (const float scale);

		// Multiply
		Mat3 operator * (const Mat3 &A) const;
	    Mat3 &operator *= (const Mat3 &A);

		// For printing
		//void Print(const char *pName) const;

	private:

		friend Mat4;
		friend Vec3;
		friend Vec4;
		friend struct Detail::Scalar::Vec3Kernel;
		friend struct Detail::SSE2::Vec3Kernel;

		// Matrix elements in row-major order.
		float _m0;
		float _m1;
		float _m2;
		float _m3;
		float _m4;
		float _m5;
		float _m6;
		float _m7;
		float _m8;
		float _m9;
		float _m10;
		float _m11;
		float _m12;
		float _m13;
		float _m14;
		float _m15;
	};
}


//--- End of File ---
