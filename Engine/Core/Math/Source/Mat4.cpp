//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#include "Arcspan/Math.h"

#include <cstdio>

namespace Arcspan::Math
{


	Mat4::Mat4()
	{
		this->_m0 = 0.0f;	this->_m1 = 0.0f;	this->_m2 = 0.0f;
		this->_m3 = 0.0f;	this->_m4 = 0.0f;	this->_m5 = 0.0f;
		this->_m6 = 0.0f;	this->_m7 = 0.0f;	this->_m8 = 0.0f;
		this->_m9 = 0.0f;	this->_m10 = 0.0f;	this->_m11 = 0.0f;
		this->_m12 = 0.0f;	this->_m13 = 0.0f;	this->_m14 = 0.0f;
		this->_m15 = 0.0f;
	}

	Mat4::Mat4(const Vec4& tV0, const Vec4& tV1, const Vec4& tV2, const Vec4& tV3)
	{
		this->_m0 = tV0.x();   this->_m1 = tV0.y();   this->_m2 = tV0.z();   this->_m3 = tV0.w();
		this->_m4 = tV1.x();   this->_m5 = tV1.y();   this->_m6 = tV1.z();   this->_m7 = tV1.w();
		this->_m8 = tV2.x();   this->_m9 = tV2.y();   this->_m10 = tV2.z();  this->_m11 = tV2.w();
		this->_m12 = tV3.x();  this->_m13 = tV3.y();  this->_m14 = tV3.z();  this->_m15 = tV3.w();
	}

	void Mat4::set(const Mat4& mIn)
	{
		this->_m0 = mIn._m0;	this->_m1 = mIn._m1;	this->_m2 = mIn._m2;	this->_m3 = mIn._m3;
		this->_m4 = mIn._m4;	this->_m5 = mIn._m5;	this->_m6 = mIn._m6;	this->_m7 = mIn._m7;
		this->_m8 = mIn._m8;	this->_m9 = mIn._m9;	this->_m10 = mIn._m10;	this->_m11 = mIn._m11;
		this->_m12 = mIn._m12;	this->_m13 = mIn._m13;	this->_m14 = mIn._m14;	this->_m15 = mIn._m15;
	}

	void Mat4::set(const Vec4& V0, const Vec4& V1, const Vec4& V2, const Vec4& V3)
	{
		_m0 = V0.x();  _m1 = V0.y();  _m2 = V0.z();  _m3 = V0.w();
		_m4 = V1.x();  _m5 = V1.y();  _m6 = V1.z();  _m7 = V1.w();
		_m8 = V2.x();  _m9 = V2.y();  _m10 = V2.z();  _m11 = V2.w();
		_m12 = V3.x();  _m13 = V3.y();  _m14 = V3.z();  _m15 = V3.w();
	}

	void Mat4::set(const Row4 type, const Vec4& V)
	{
		switch (type)
		{
		case Row4::i0:
			_m0 = V.x(); _m1 = V.y(); _m2 = V.z(); _m3 = V.w();
			break;

		case Row4::i1:
			_m4 = V.x(); _m5 = V.y(); _m6 = V.z(); _m7 = V.w();
			break;

		case Row4::i2:
			_m8 = V.x(); _m9 = V.y(); _m10 = V.z(); _m11 = V.w();
			break;

		case Row4::i3:
			_m12 = V.x(); _m13 = V.y(); _m14 = V.z(); _m15 = V.w();
			break;

		default:
			break;
		}
	}


	Vec4 Mat4::get(const Row4 type) const
	{
		if (type == Row4::i0)
		{
			return Vec4(_m0, _m1, _m2, _m3);
		}
		else if (type == Row4::i1)
		{
			return Vec4(_m4, _m5, _m6, _m7);
		}
		else if (type == Row4::i2)
		{
			return Vec4(_m8, _m9, _m10, _m11);
		}
		else if (type == Row4::i3) {
			return Vec4(_m12, _m13, _m14, _m15);
		}
		return Vec4();
	}

	Mat4::Mat4(const enum Identity_enum) {

		this->_m0 = 1.0f;	this->_m1 = 0.0f;	this->_m2 = 0.0f;	this->_m3 = 0.0f;
		this->_m4 = 0.0f;	this->_m5 = 1.0f;	this->_m6 = 0.0f;	this->_m7 = 0.0f;
		this->_m8 = 0.0f;	this->_m9 = 0.0f;	this->_m10 = 1.0f;	this->_m11 = 0.0f;
		this->_m12 = 0.0f;	this->_m13 = 0.0f;	this->_m14 = 0.0f;	this->_m15 = 1.0f;
	}

	void Mat4::set(const Identity_enum)
	{
		this->_m0 = 1.0f;	this->_m1 = 0.0f;	this->_m2 = 0.0f;	this->_m3 = 0.0f;
		this->_m4 = 0.0f;	this->_m5 = 1.0f;	this->_m6 = 0.0f;	this->_m7 = 0.0f;
		this->_m8 = 0.0f;	this->_m9 = 0.0f;	this->_m10 = 1.0f;	this->_m11 = 0.0f;
		this->_m12 = 0.0f;	this->_m13 = 0.0f;	this->_m14 = 0.0f;	this->_m15 = 1.0f;
	}



	float& Mat4::operator[] (const enum m0_enum) {

		return this->_m0;
	}
	float& Mat4::operator[] (const enum m1_enum) {
		return this->_m1;
	}
	float& Mat4::operator[] (const enum m2_enum) {
		return this->_m2;
	}
	float& Mat4::operator[] (const enum m3_enum) {
		return this->_m3;
	}
	float& Mat4::operator[] (const enum m4_enum) {
		return this->_m4;
	}
	float& Mat4::operator[] (const enum m5_enum) {
		return this->_m5;
	}
	float& Mat4::operator[] (const enum m6_enum) {
		return this->_m6;
	}
	float& Mat4::operator[] (const enum m7_enum) {
		return this->_m7;
	}
	float& Mat4::operator[] (const enum m8_enum) {
		return this->_m8;
	}
	float& Mat4::operator[] (const enum m9_enum) {
		return this->_m9;
	}
	float& Mat4::operator[] (const enum m10_enum) {
		return this->_m10;
	}
	float& Mat4::operator[] (const enum m11_enum) {
		return this->_m11;
	}
	float& Mat4::operator[] (const enum m12_enum) {
		return this->_m12;
	}
	float& Mat4::operator[] (const enum m13_enum) {
		return this->_m13;
	}
	float& Mat4::operator[] (const enum m14_enum) {
		return this->_m14;
	}
	float& Mat4::operator[] (const enum m15_enum) {
		return this->_m15;
	}


	float Mat4::operator[] (const enum m0_enum) const {
		return this->_m0;
	}
	float Mat4::operator[] (const enum m1_enum) const {
		return this->_m1;
	}
	float Mat4::operator[] (const enum m2_enum) const {
		return this->_m2;
	}
	float Mat4::operator[] (const enum m3_enum) const {
		return this->_m3;
	}
	float Mat4::operator[] (const enum m4_enum) const {
		return this->_m4;
	}
	float Mat4::operator[] (const enum m5_enum) const {
		return this->_m5;
	}
	float Mat4::operator[] (const enum m6_enum) const {
		return this->_m6;
	}
	float Mat4::operator[] (const enum m7_enum) const {
		return this->_m7;
	}
	float Mat4::operator[] (const enum m8_enum) const {
		return this->_m8;
	}
	float Mat4::operator[] (const enum m9_enum) const {
		return this->_m9;
	}
	float Mat4::operator[] (const enum m10_enum) const {
		return this->_m10;
	}
	float Mat4::operator[] (const enum m11_enum) const {
		return this->_m11;
	}
	float Mat4::operator[] (const enum m12_enum) const {
		return this->_m12;
	}
	float Mat4::operator[] (const enum m13_enum) const {
		return this->_m13;
	}
	float Mat4::operator[] (const enum m14_enum) const {
		return this->_m14;
	}
	float Mat4::operator[] (const enum m15_enum) const {
		return this->_m15;
	}


	void Mat4::m0(const float v) {
		this->_m0 = v;
	}
	void Mat4::m1(const float v) {
		this->_m1 = v;
	}
	void Mat4::m2(const float v) {
		this->_m2 = v;
	}
	void Mat4::m3(const float v) {
		this->_m3 = v;
	}
	void Mat4::m4(const float v) {
		this->_m4 = v;
	}
	void Mat4::m5(const float v) {
		this->_m5 = v;
	}
	void Mat4::m6(const float v) {
		this->_m6 = v;
	}
	void Mat4::m7(const float v) {
		this->_m7 = v;
	}
	void Mat4::m8(const float v) {
		this->_m8 = v;
	}
	void Mat4::m9(const float v) {
		this->_m9 = v;
	}
	void Mat4::m10(const float v) {
		this->_m10 = v;
	}
	void Mat4::m11(const float v) {
		this->_m11 = v;
	}
	void Mat4::m12(const float v) {
		this->_m12 = v;
	}
	void Mat4::m13(const float v) {
		this->_m13 = v;
	}
	void Mat4::m14(const float v) {
		this->_m14 = v;
	}
	void Mat4::m15(const float v) {
		this->_m15 = v;
	}

	float Mat4::m0() const {
		return this->_m0;
	}
	float Mat4::m1() const {
		return this->_m1;
	}
	float Mat4::m2() const {
		return this->_m2;
	}
	float Mat4::m3() const {
		return this->_m3;
	}
	float Mat4::m4() const {
		return this->_m4;
	}
	float Mat4::m5() const {
		return this->_m5;
	}
	float Mat4::m6() const {
		return this->_m6;
	}
	float Mat4::m7() const {
		return this->_m7;
	}
	float Mat4::m8() const {
		return this->_m8;
	}
	float Mat4::m9() const {
		return this->_m9;
	}
	float Mat4::m10() const {
		return this->_m10;
	}
	float Mat4::m11() const {
		return this->_m11;
	}
	float Mat4::m12() const {
		return this->_m12;
	}
	float Mat4::m13() const {
		return this->_m13;
	}
	float Mat4::m14() const {
		return this->_m14;
	}
	float Mat4::m15() const {
		return this->_m15;
	}
	float Mat4::det() const
	{

		/*         | m0  m1  m2   m3  | */
			/* m = | m4  m5  m6   m7  | */
			/*     | m8  m9  m10  m11 | */
			/*     | m12 m13 m14  m15 | */


		float a = _m0, b = _m1, c = _m2, d = _m3;
		float e = _m4, f = _m5, g = _m6, h = _m7;
		float i = _m8, j = _m9, k = _m10, l = _m11;
		float m = _m12, n = _m13, o = _m14, p = _m15;

		// Compute each cofactor of the first row
		float cofactor0 = f * (k * p - o * l) - g * (j * p - n * l) + h * (j * o - n * k);
		float cofactor1 = e * (k * p - o * l) - g * (i * p - m * l) + h * (i * o - m * k);
		float cofactor2 = e * (j * p - n * l) - f * (i * p - m * l) + h * (i * n - m * j);
		float cofactor3 = e * (j * o - n * k) - f * (i * o - m * k) + g * (i * n - m * j);

		// Final determinant
		return a * cofactor0 - b * cofactor1 + c * cofactor2 - d * cofactor3;

	}
	Mat4& Mat4::T(void)
	{

		float temp;

		// Row 0 <-> Column 0
		temp = _m1;  _m1 = _m4;  _m4 = temp;
		temp = _m2;  _m2 = _m8;  _m8 = temp;
		temp = _m3;  _m3 = _m12; _m12 = temp;

		// Row 1 <-> Column 1
		temp = _m6;  _m6 = _m9;  _m9 = temp;
		temp = _m7;  _m7 = _m13; _m13 = temp;

		// Row 2 <-> Column 2
		temp = _m11; _m11 = _m14; _m14 = temp;

		return *this;
	}
	Mat4 Mat4::getT(void) const
	{
		Mat4 result;

		result._m0 = _m0;
		result._m1 = _m4;
		result._m2 = _m8;
		result._m3 = _m12;

		result._m4 = _m1;
		result._m5 = _m5;
		result._m6 = _m9;
		result._m7 = _m13;

		result._m8 = _m2;
		result._m9 = _m6;
		result._m10 = _m10;
		result._m11 = _m14;

		result._m12 = _m3;
		result._m13 = _m7;
		result._m14 = _m11;
		result._m15 = _m15;

		return result;
	}
	Mat4 Mat4::getInv(void) const
	{
		const float m[] = {
			_m0, _m1, _m2, _m3,
			_m4, _m5, _m6, _m7,
			_m8, _m9, _m10, _m11,
			_m12, _m13, _m14, _m15
		};

		float A2323 = m[10] * m[15] - m[11] * m[14];
		float A1323 = m[9] * m[15] - m[11] * m[13];
		float A1223 = m[9] * m[14] - m[10] * m[13];
		float A0323 = m[8] * m[15] - m[11] * m[12];
		float A0223 = m[8] * m[14] - m[10] * m[12];
		float A0123 = m[8] * m[13] - m[9] * m[12];

		float A2313 = m[6] * m[15] - m[7] * m[14];
		float A1313 = m[5] * m[15] - m[7] * m[13];
		float A1213 = m[5] * m[14] - m[6] * m[13];
		float A2312 = m[6] * m[11] - m[7] * m[10];
		float A1312 = m[5] * m[11] - m[7] * m[9];
		float A1212 = m[5] * m[10] - m[6] * m[9];
		float A0313 = m[4] * m[15] - m[7] * m[12];
		float A0213 = m[4] * m[14] - m[6] * m[12];
		float A0312 = m[4] * m[11] - m[7] * m[8];
		float A0212 = m[4] * m[10] - m[6] * m[8];
		float A0113 = m[4] * m[13] - m[5] * m[12];
		float A0112 = m[4] * m[9] - m[5] * m[8];

		float det = m[0] * (m[5] * A2323 - m[6] * A1323 + m[7] * A1223)
			- m[1] * (m[4] * A2323 - m[6] * A0323 + m[7] * A0223)
			+ m[2] * (m[4] * A1323 - m[5] * A0323 + m[7] * A0123)
			- m[3] * (m[4] * A1223 - m[5] * A0223 + m[6] * A0123);

		if (Util::isZero(det, MATH_TOLERANCE))
		{

			return Mat4(Identity);
		}

		float invDet = 1.0f / det;

		Mat4 inv;

		inv._m0 = (m[5] * A2323 - m[6] * A1323 + m[7] * A1223) * invDet;
		inv._m1 = -(m[1] * A2323 - m[2] * A1323 + m[3] * A1223) * invDet;
		inv._m2 = (m[1] * A2313 - m[2] * A1313 + m[3] * A1213) * invDet;
		inv._m3 = -(m[1] * A2312 - m[2] * A1312 + m[3] * A1212) * invDet;

		inv._m4 = -(m[4] * A2323 - m[6] * A0323 + m[7] * A0223) * invDet;
		inv._m5 = (m[0] * A2323 - m[2] * A0323 + m[3] * A0223) * invDet;
		inv._m6 = -(m[0] * A2313 - m[2] * A0313 + m[3] * A0213) * invDet;
		inv._m7 = (m[0] * A2312 - m[2] * A0312 + m[3] * A0212) * invDet;

		inv._m8 = (m[4] * A1323 - m[5] * A0323 + m[7] * A0123) * invDet;
		inv._m9 = -(m[0] * A1323 - m[1] * A0323 + m[3] * A0123) * invDet;
		inv._m10 = (m[0] * A1313 - m[1] * A0313 + m[3] * A0113) * invDet;
		inv._m11 = -(m[0] * A1312 - m[1] * A0312 + m[3] * A0112) * invDet;

		inv._m12 = -(m[4] * A1223 - m[5] * A0223 + m[6] * A0123) * invDet;
		inv._m13 = (m[0] * A1223 - m[1] * A0223 + m[2] * A0123) * invDet;
		inv._m14 = -(m[0] * A1213 - m[1] * A0213 + m[2] * A0113) * invDet;
		inv._m15 = (m[0] * A1212 - m[1] * A0212 + m[2] * A0112) * invDet;

		return inv;
	}
	Mat4& Mat4::inv(void)
	{
		*this = this->getInv();
		return *this;
	}
	bool Mat4::isEqual(const Mat4& A, const float epsilon) const
	{
		return Util::isEqual(_m0, A._m0, epsilon) &&
			Util::isEqual(_m1, A._m1, epsilon) &&
			Util::isEqual(_m2, A._m2, epsilon) &&
			Util::isEqual(_m3, A._m3, epsilon) &&
			Util::isEqual(_m4, A._m4, epsilon) &&
			Util::isEqual(_m5, A._m5, epsilon) &&
			Util::isEqual(_m6, A._m6, epsilon) &&
			Util::isEqual(_m7, A._m7, epsilon) &&
			Util::isEqual(_m8, A._m8, epsilon) &&
			Util::isEqual(_m9, A._m9, epsilon) &&
			Util::isEqual(_m10, A._m10, epsilon) &&
			Util::isEqual(_m11, A._m11, epsilon) &&
			Util::isEqual(_m12, A._m12, epsilon) &&
			Util::isEqual(_m13, A._m13, epsilon) &&
			Util::isEqual(_m14, A._m14, epsilon) &&
			Util::isEqual(_m15, A._m15, epsilon);
	}

	bool Mat4::isIdentity(const float epsilon) const
	{
		return Util::isEqual(_m0, 1.0f, epsilon) &&
			Util::isEqual(_m1, 0.0f, epsilon) &&
			Util::isEqual(_m2, 0.0f, epsilon) &&
			Util::isEqual(_m3, 0.0f, epsilon) &&

			Util::isEqual(_m4, 0.0f, epsilon) &&
			Util::isEqual(_m5, 1.0f, epsilon) &&
			Util::isEqual(_m6, 0.0f, epsilon) &&
			Util::isEqual(_m7, 0.0f, epsilon) &&

			Util::isEqual(_m8, 0.0f, epsilon) &&
			Util::isEqual(_m9, 0.0f, epsilon) &&
			Util::isEqual(_m10, 1.0f, epsilon) &&
			Util::isEqual(_m11, 0.0f, epsilon) &&

			Util::isEqual(_m12, 0.0f, epsilon) &&
			Util::isEqual(_m13, 0.0f, epsilon) &&
			Util::isEqual(_m14, 0.0f, epsilon) &&
			Util::isEqual(_m15, 1.0f, epsilon);
	}

	bool Mat4::isRotation(const float epsilon) const
	{

		Mat3 rot(
			Vec3(_m0, _m1, _m2),
			Vec3(_m4, _m5, _m6),
			Vec3(_m8, _m9, _m10)
		);


		if (!Util::isEqual(rot.det(), 1.0f, epsilon))
			return false;


		Mat3 shouldBeIdentity = rot * rot.getT();
		return shouldBeIdentity.isIdentity(epsilon);
	}

	Mat4 Mat4::operator+(void) const
	{
		return *this;
	}

	Mat4 Mat4::operator+(const Mat4& A) const
	{
		Mat4 result;

		result._m0 = _m0 + A._m0;
		result._m1 = _m1 + A._m1;
		result._m2 = _m2 + A._m2;
		result._m3 = _m3 + A._m3;

		result._m4 = _m4 + A._m4;
		result._m5 = _m5 + A._m5;
		result._m6 = _m6 + A._m6;
		result._m7 = _m7 + A._m7;

		result._m8 = _m8 + A._m8;
		result._m9 = _m9 + A._m9;
		result._m10 = _m10 + A._m10;
		result._m11 = _m11 + A._m11;

		result._m12 = _m12 + A._m12;
		result._m13 = _m13 + A._m13;
		result._m14 = _m14 + A._m14;
		result._m15 = _m15 + A._m15;

		return result;
	}

	Mat4& Mat4::operator+=(const Mat4& A)
	{
		_m0 += A._m0;
		_m1 += A._m1;
		_m2 += A._m2;
		_m3 += A._m3;

		_m4 += A._m4;
		_m5 += A._m5;
		_m6 += A._m6;
		_m7 += A._m7;

		_m8 += A._m8;
		_m9 += A._m9;
		_m10 += A._m10;
		_m11 += A._m11;

		_m12 += A._m12;
		_m13 += A._m13;
		_m14 += A._m14;
		_m15 += A._m15;

		return *this;
	}

	Mat4 Mat4::operator-(void) const
	{
		Mat4 result;

		result._m0 = -_m0;
		result._m1 = -_m1;
		result._m2 = -_m2;
		result._m3 = -_m3;

		result._m4 = -_m4;
		result._m5 = -_m5;
		result._m6 = -_m6;
		result._m7 = -_m7;

		result._m8 = -_m8;
		result._m9 = -_m9;
		result._m10 = -_m10;
		result._m11 = -_m11;

		result._m12 = -_m12;
		result._m13 = -_m13;
		result._m14 = -_m14;
		result._m15 = -_m15;

		return result;
	}

	Mat4 Mat4::operator-(const Mat4& A) const
	{
		Mat4 result;

		result._m0 = _m0 - A._m0;
		result._m1 = _m1 - A._m1;
		result._m2 = _m2 - A._m2;
		result._m3 = _m3 - A._m3;

		result._m4 = _m4 - A._m4;
		result._m5 = _m5 - A._m5;
		result._m6 = _m6 - A._m6;
		result._m7 = _m7 - A._m7;

		result._m8 = _m8 - A._m8;
		result._m9 = _m9 - A._m9;
		result._m10 = _m10 - A._m10;
		result._m11 = _m11 - A._m11;

		result._m12 = _m12 - A._m12;
		result._m13 = _m13 - A._m13;
		result._m14 = _m14 - A._m14;
		result._m15 = _m15 - A._m15;

		return result;
	}

	Mat4& Mat4::operator-=(const Mat4& A)
	{
		_m0 -= A._m0;
		_m1 -= A._m1;
		_m2 -= A._m2;
		_m3 -= A._m3;

		_m4 -= A._m4;
		_m5 -= A._m5;
		_m6 -= A._m6;
		_m7 -= A._m7;

		_m8 -= A._m8;
		_m9 -= A._m9;
		_m10 -= A._m10;
		_m11 -= A._m11;

		_m12 -= A._m12;
		_m13 -= A._m13;
		_m14 -= A._m14;
		_m15 -= A._m15;

		return *this;
	}

	Mat4 Mat4::operator*(const float s) const
	{
		Mat4 result;

		result._m0 = _m0 * s;
		result._m1 = _m1 * s;
		result._m2 = _m2 * s;
		result._m3 = _m3 * s;

		result._m4 = _m4 * s;
		result._m5 = _m5 * s;
		result._m6 = _m6 * s;
		result._m7 = _m7 * s;

		result._m8 = _m8 * s;
		result._m9 = _m9 * s;
		result._m10 = _m10 * s;
		result._m11 = _m11 * s;

		result._m12 = _m12 * s;
		result._m13 = _m13 * s;
		result._m14 = _m14 * s;
		result._m15 = _m15 * s;

		return result;
	}

	Mat4& Mat4::operator*=(const float scale)
	{
		_m0 *= scale;
		_m1 *= scale;
		_m2 *= scale;
		_m3 *= scale;

		_m4 *= scale;
		_m5 *= scale;
		_m6 *= scale;
		_m7 *= scale;

		_m8 *= scale;
		_m9 *= scale;
		_m10 *= scale;
		_m11 *= scale;

		_m12 *= scale;
		_m13 *= scale;
		_m14 *= scale;
		_m15 *= scale;

		return *this;
	}

	Mat4 Mat4::operator*(const Mat4& A) const
	{
		Mat4 result;

		result._m0 = _m0 * A._m0 + _m1 * A._m4 + _m2 * A._m8 + _m3 * A._m12;
		result._m1 = _m0 * A._m1 + _m1 * A._m5 + _m2 * A._m9 + _m3 * A._m13;
		result._m2 = _m0 * A._m2 + _m1 * A._m6 + _m2 * A._m10 + _m3 * A._m14;
		result._m3 = _m0 * A._m3 + _m1 * A._m7 + _m2 * A._m11 + _m3 * A._m15;

		result._m4 = _m4 * A._m0 + _m5 * A._m4 + _m6 * A._m8 + _m7 * A._m12;
		result._m5 = _m4 * A._m1 + _m5 * A._m5 + _m6 * A._m9 + _m7 * A._m13;
		result._m6 = _m4 * A._m2 + _m5 * A._m6 + _m6 * A._m10 + _m7 * A._m14;
		result._m7 = _m4 * A._m3 + _m5 * A._m7 + _m6 * A._m11 + _m7 * A._m15;

		result._m8 = _m8 * A._m0 + _m9 * A._m4 + _m10 * A._m8 + _m11 * A._m12;
		result._m9 = _m8 * A._m1 + _m9 * A._m5 + _m10 * A._m9 + _m11 * A._m13;
		result._m10 = _m8 * A._m2 + _m9 * A._m6 + _m10 * A._m10 + _m11 * A._m14;
		result._m11 = _m8 * A._m3 + _m9 * A._m7 + _m10 * A._m11 + _m11 * A._m15;

		result._m12 = _m12 * A._m0 + _m13 * A._m4 + _m14 * A._m8 + _m15 * A._m12;
		result._m13 = _m12 * A._m1 + _m13 * A._m5 + _m14 * A._m9 + _m15 * A._m13;
		result._m14 = _m12 * A._m2 + _m13 * A._m6 + _m14 * A._m10 + _m15 * A._m14;
		result._m15 = _m12 * A._m3 + _m13 * A._m7 + _m14 * A._m11 + _m15 * A._m15;

		return result;
	}

	Mat4& Mat4::operator*=(const Mat4& A)
	{
		*this = *this * A;
		return *this;
	}

	void Mat4::Print(const char* pName) const
	{
		std::printf("\n%s:\n", pName);
		std::printf("[ %f %f %f %f ]\n", _m0, _m1, _m2, _m3);
		std::printf("[ %f %f %f %f ]\n", _m4, _m5, _m6, _m7);
		std::printf("[ %f %f %f %f ]\n", _m8, _m9, _m10, _m11);
		std::printf("[ %f %f %f %f ]\n", _m12, _m13, _m14, _m15);
	}

	Mat4 operator*(const float scale, const Mat4& A)
	{
		return A * scale;
	}

}

// ---  End of File ---
