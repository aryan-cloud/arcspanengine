//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#include "Arcspan/Math.h"
#include "InvertMatrix.h"

#include <stdexcept>

namespace Arcspan::Math
{


	Mat3::Mat3()
	{
		this->_m0 = 0.0f;	this->_m1 = 0.0f;	this->_m2 = 0.0f;
		this->_m3 = 0.0f;	this->_m4 = 0.0f;	this->_m5 = 0.0f;
		this->_m6 = 0.0f;	this->_m7 = 0.0f;	this->_m8 = 0.0f;
		this->_m9 = 0.0f;	this->_m10 = 0.0f;	this->_m11 = 0.0f;
		this->_m12 = 0.0f;	this->_m13 = 0.0f;	this->_m14 = 0.0f;
		this->_m15 = 0.0f;
	}


	Mat3::Mat3(const Vec3& tV0, const Vec3& tV1, const Vec3& tV2)
		: Mat3()
	{
		this->set(tV0, tV1, tV2);
	}

	Mat3::Mat3(const Mat4& m)
	{
		this->_m0 = m._m0;
		this->_m1 = m._m1;
		this->_m2 = m._m2;
		this->_m3 = m._m3;
		this->_m4 = m._m4;
		this->_m5 = m._m5;
		this->_m6 = m._m6;
		this->_m7 = m._m7;
		this->_m8 = m._m8;
		this->_m9 = m._m9;
		this->_m10 = m._m10;
		this->_m11 = m._m11;
		this->_m12 = m._m12;
		this->_m13 = m._m13;
		this->_m14 = m._m14;
		this->_m15 = m._m15;
	}

	Vec3 Mat3::get(const Row3 type) const
	{
		if (type == Row3::i0)
		{
			return Vec3(_m0, _m1, _m2);
		}
		else if (type == Row3::i1)
		{
			return Vec3(_m4, _m5, _m6);
		}
		else if (type == Row3::i2)
		{
			return Vec3(_m8, _m9, _m10);
		}
		return Vec3();
	}

	void Mat3::set(const Mat3& mIn)
	{
		this->_m0 = mIn._m0;	this->_m1 = mIn._m1;	this->_m2 = mIn._m2;
		this->_m4 = mIn._m4;	this->_m5 = mIn._m5;	this->_m6 = mIn._m6;
		this->_m8 = mIn._m8;	this->_m9 = mIn._m9;	this->_m10 = mIn._m10;
	}

	void Mat3::set(const Row3 type, const Vec3& V)
	{
		switch (type)
		{
		case Row3::i0:
			this->_m0 = V.x();
			this->_m1 = V.y();
			this->_m2 = V.z();
			break;

		case Row3::i1:
			this->_m4 = V.x();
			this->_m5 = V.y();
			this->_m6 = V.z();
			break;

		case Row3::i2:
			this->_m8 = V.x();
			this->_m9 = V.y();
			this->_m10 = V.z();
			break;

		default:
			break;
		}

	}

	float& Mat3::operator[](const enum m0_enum)
	{
		return this->_m0;
	}

	float& Mat3::operator[](const enum m1_enum)
	{
		return this->_m1;
	}

	float& Mat3::operator[](const enum m2_enum)
	{
		return this->_m2;
	}

	float& Mat3::operator[](const enum m4_enum)
	{
		return this->_m4;
	}

	float& Mat3::operator[](const enum m5_enum)
	{
		return this->_m5;
	}

	float& Mat3::operator[](const enum m6_enum)
	{
		return this->_m6;
	}

	float& Mat3::operator[](const enum m8_enum)
	{
		return this->_m8;
	}

	float& Mat3::operator[](const enum m9_enum)
	{
		return this->_m9;
	}
	float& Mat3::operator[](const enum m10_enum)
	{
		return this->_m10;
	}


	float Mat3::operator[] (const enum m0_enum) const {

		return this->_m0;
	}
	float Mat3::operator[] (const enum m1_enum) const {
		return this->_m1;
	}
	float Mat3::operator[] (const enum m2_enum) const {
		return this->_m2;
	}

	float Mat3::operator[] (const enum m4_enum) const {
		return this->_m4;
	}
	float Mat3::operator[] (const enum m5_enum) const {
		return this->_m5;
	}
	float Mat3::operator[] (const enum m6_enum) const {
		return this->_m6;
	}

	float Mat3::operator[] (const enum m8_enum) const {
		return this->_m8;
	}
	float Mat3::operator[] (const enum m9_enum) const {

		return this->_m9;

	}
	float Mat3::operator[] (const enum m10_enum) const {
		return this->_m10;
	}

	void Mat3::m0(const float v)
	{
		this->_m0 = v;
	}

	void Mat3::m1(const float v)
	{
		this->_m1 = v;
	}

	void Mat3::m2(const float v)
	{
		this->_m2 = v;
	}

	void Mat3::m4(const float v)
	{
		this->_m4 = v;
	}

	void Mat3::m5(const float v)
	{
		this->_m5 = v;
	}

	void Mat3::m6(const float v)
	{
		this->_m6 = v;
	}

	void Mat3::m8(const float v)
	{
		this->_m8 = v;
	}

	void Mat3::m9(const float v)
	{
		this->_m9 = v;
	}

	void Mat3::m10(const float v)
	{
		this->_m10 = v;
	}

	float Mat3::m0() const
	{
		return this->_m0;
	}

	float Mat3::m1() const
	{
		return this->_m1;
	}

	float Mat3::m2() const
	{
		return this->_m2;
	}

	float Mat3::m4() const
	{
		return this->_m4;
	}

	float Mat3::m5() const
	{
		return this->_m5;
	}

	float Mat3::m6() const
	{
		return this->_m6;
	}

	float Mat3::m8() const
	{
		return this->_m8;
	}

	float Mat3::m9() const
	{
		return this->_m9;
	}

	float Mat3::m10() const
	{
		return this->_m10;
	}

	float Mat3::det() const
	{
			/*     | m0  m1  m2   0 | */
			/* m = | m4  m5  m6   0 | */
			/*     | m8  m9  m10  0 | */
			/*     | 0   0   0    1 | */


		return (_m0 * ((_m5 * _m10) - (_m6 * _m9)))
			- (_m1 * ((_m4 * _m10) - (_m6 * _m8)))
			+ (_m2 * ((_m4 * _m9) - (_m5 * _m8)));
	}

	void Mat3::set(const Vec3& V0, const Vec3& V1, const Vec3& V2)
	{
		this->_m0 = V0.x();	this->_m1 = V0.y();	this->_m2 = V0.z();
		this->_m4 = V1.x();	this->_m5 = V1.y();	this->_m6 = V1.z();
		this->_m8 = V2.x();	this->_m9 = V2.y();	this->_m10 = V2.z();
	}

	Mat3& Mat3::T(void)
	{
		/*
		| _m0  _m1  _m2 |
		| _m4  _m5  _m6 |
		| _m8  _m9 _m10 |
			Transpose
		| _m0  _m4  _m8 |
		| _m1  _m5  _m9 |
		| _m2  _m6 _m10 |

        */

		float temp;

		temp = this->_m1;
		this->_m1 = this->_m4;
		this->_m4 = temp;

		temp = this->_m2;
		this->_m2 = this->_m8;
		this->_m8 = temp;

		temp = this->_m6;
		this->_m6 = this->_m9;
		this->_m9 = temp;

		return *this;
	}

	Mat3 Mat3::getT(void) const
	{
		Mat3 result;
		result._m0 = this->_m0;
		result._m1 = this->_m4;
		result._m2 = this->_m8;

		result._m4 = this->_m1;
		result._m5 = this->_m5;
		result._m6 = this->_m9;

		result._m8 = this->_m2;
		result._m9 = this->_m6;
		result._m10 = this->_m10;

		return result;
	}

	bool Mat3::tryInverse(Mat3& out) const noexcept
	{
		const float input[3][3] = {
			{_m0, _m1, _m2},
			{_m4, _m5, _m6},
			{_m8, _m9, _m10}
		};
		float inverse[3][3];
		if (!Detail::InvertMatrix(input, inverse))
			return false;

		Mat3 result;
		result._m0 = inverse[0][0];
		result._m1 = inverse[0][1];
		result._m2 = inverse[0][2];
		result._m4 = inverse[1][0];
		result._m5 = inverse[1][1];
		result._m6 = inverse[1][2];
		result._m8 = inverse[2][0];
		result._m9 = inverse[2][1];
		result._m10 = inverse[2][2];
		out = result;
		return true;
	}

	Mat3 Mat3::getInv(void) const
	{
		Mat3 result;
		if (!tryInverse(result))
			throw std::domain_error("Mat3 cannot be inverted");
		return result;
	}

	Mat3& Mat3::inv(void)
	{

		*this = this->getInv();
		return *this;
	}

	bool Mat3::isEqual(const Mat3& A, const float epsilon) const
	{
		return (Util::isEqual(_m0, A._m0, epsilon) &&
			Util::isEqual(_m1, A._m1, epsilon) &&
			Util::isEqual(_m2, A._m2, epsilon) &&
			Util::isEqual(_m4, A._m4, epsilon) &&
			Util::isEqual(_m5, A._m5, epsilon) &&
			Util::isEqual(_m6, A._m6, epsilon) &&
			Util::isEqual(_m8, A._m8, epsilon) &&
			Util::isEqual(_m9, A._m9, epsilon) &&
			Util::isEqual(_m10, A._m10, epsilon));
	}

	bool Mat3::isIdentity(const float epsilon) const
	{
		return (Util::isEqual(_m0, 1.0f, epsilon) &&
			Util::isEqual(_m1, 0.0f, epsilon) &&
			Util::isEqual(_m2, 0.0f, epsilon) &&

			Util::isEqual(_m4, 0.0f, epsilon) &&
			Util::isEqual(_m5, 1.0f, epsilon) &&
			Util::isEqual(_m6, 0.0f, epsilon) &&

			Util::isEqual(_m8, 0.0f, epsilon) &&
			Util::isEqual(_m9, 0.0f, epsilon) &&
			Util::isEqual(_m10, 1.0f, epsilon));
	}

	Mat3 Mat3::operator+(void) const
	{
		return *this;
	}

	Mat3 Mat3::operator+(const Mat3& A) const
	{
		Mat3 result;

		result._m0 = this->_m0 + A._m0;
		result._m1 = this->_m1 + A._m1;
		result._m2 = this->_m2 + A._m2;

		result._m4 = this->_m4 + A._m4;
		result._m5 = this->_m5 + A._m5;
		result._m6 = this->_m6 + A._m6;

		result._m8 = this->_m8 + A._m8;
		result._m9 = this->_m9 + A._m9;
		result._m10 = this->_m10 + A._m10;

		return result;
	}

	Mat3& Mat3::operator+=(const Mat3& A)
	{
		this->_m0 += A._m0;
		this->_m1 += A._m1;
		this->_m2 += A._m2;

		this->_m4 += A._m4;
		this->_m5 += A._m5;
		this->_m6 += A._m6;

		this->_m8 += A._m8;
		this->_m9 += A._m9;
		this->_m10 += A._m10;

		return *this;
	}

	Mat3 Mat3::operator-(void) const
	{
		Mat3 result;

		result._m0 = -_m0;
		result._m1 = -_m1;
		result._m2 = -_m2;

		result._m4 = -_m4;
		result._m5 = -_m5;
		result._m6 = -_m6;

		result._m8 = -_m8;
		result._m9 = -_m9;
		result._m10 = -_m10;

		return result;
	}

	Mat3 Mat3::operator-(const Mat3& A) const
	{
		Mat3 result;

		result._m0 = _m0 - A._m0;
		result._m1 = _m1 - A._m1;
		result._m2 = _m2 - A._m2;

		result._m4 = _m4 - A._m4;
		result._m5 = _m5 - A._m5;
		result._m6 = _m6 - A._m6;

		result._m8 = _m8 - A._m8;
		result._m9 = _m9 - A._m9;
		result._m10 = _m10 - A._m10;

		return result;
	}

	Mat3& Mat3::operator-=(const Mat3& A)
	{
		_m0 -= A._m0;
		_m1 -= A._m1;
		_m2 -= A._m2;

		_m4 -= A._m4;
		_m5 -= A._m5;
		_m6 -= A._m6;

		_m8 -= A._m8;
		_m9 -= A._m9;
		_m10 -= A._m10;

		return *this;
	}

	Mat3 Mat3::operator*(const float s) const
	{
		Mat3 result;

		result._m0 = _m0 * s;
		result._m1 = _m1 * s;
		result._m2 = _m2 * s;

		result._m4 = _m4 * s;
		result._m5 = _m5 * s;
		result._m6 = _m6 * s;

		result._m8 = _m8 * s;
		result._m9 = _m9 * s;
		result._m10 = _m10 * s;

		return result;
	}

	Mat3& Mat3::operator*=(const float scale)
	{
		_m0 *= scale;
		_m1 *= scale;
		_m2 *= scale;

		_m4 *= scale;
		_m5 *= scale;
		_m6 *= scale;

		_m8 *= scale;
		_m9 *= scale;
		_m10 *= scale;

		return *this;
	}

	Mat3 Mat3::operator*(const Mat3& A) const
	{
		Mat3 result;

		result._m0 = _m0 * A._m0 + _m1 * A._m4 + _m2 * A._m8;
		result._m1 = _m0 * A._m1 + _m1 * A._m5 + _m2 * A._m9;
		result._m2 = _m0 * A._m2 + _m1 * A._m6 + _m2 * A._m10;

		result._m4 = _m4 * A._m0 + _m5 * A._m4 + _m6 * A._m8;
		result._m5 = _m4 * A._m1 + _m5 * A._m5 + _m6 * A._m9;
		result._m6 = _m4 * A._m2 + _m5 * A._m6 + _m6 * A._m10;

		result._m8 = _m8 * A._m0 + _m9 * A._m4 + _m10 * A._m8;
		result._m9 = _m8 * A._m1 + _m9 * A._m5 + _m10 * A._m9;
		result._m10 = _m8 * A._m2 + _m9 * A._m6 + _m10 * A._m10;

		return result;
	}

	Mat3& Mat3::operator*=(const Mat3& A)
	{
		*this = *this * A;
		return *this;
	}

	Mat3::Mat3(const enum Identity_enum) {

		this->_m0 = 1.0f;	this->_m1 = 0.0f;	this->_m2 = 0.0f;	this->_m3 = 0.0f;
		this->_m4 = 0.0f;	this->_m5 = 1.0f;	this->_m6 = 0.0f;	this->_m7 = 0.0f;
		this->_m8 = 0.0f;	this->_m9 = 0.0f;	this->_m10 = 1.0f;	this->_m11 = 0.0f;
		this->_m12 = 0.0f;	this->_m13 = 0.0f;	this->_m14 = 0.0f;	this->_m15 = 0.0f;
	}

	void Mat3::set(const Identity_enum)
	{
		this->_m0 = 1.0f;	this->_m1 = 0.0f;	this->_m2 = 0.0f;
		this->_m4 = 0.0f;	this->_m5 = 1.0f;	this->_m6 = 0.0f;
		this->_m8 = 0.0f;	this->_m9 = 0.0f;	this->_m10 = 1.0f;
	}

	Mat3 operator*(const float scale, const Mat3& A)
	{
		Mat3 result;

		result._m0 = scale * A._m0;
		result._m1 = scale * A._m1;
		result._m2 = scale * A._m2;

		result._m4 = scale * A._m4;
		result._m5 = scale * A._m5;
		result._m6 = scale * A._m6;

		result._m8 = scale * A._m8;
		result._m9 = scale * A._m9;
		result._m10 = scale * A._m10;

		return result;
	}
}

// ---  End of File ---
