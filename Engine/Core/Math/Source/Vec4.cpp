//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#include "Arcspan/Math.h"
#include "VectorLength.h"

#include <cmath>
#include <cstdio>

namespace Arcspan::Math
{


	Vec4::Vec4()
	{
		this->_vx = 0;
		this->_vy = 0;
		this->_vz = 0;
		this->_vw = 0;
	}

	Vec4::Vec4(const float in_x, const float in_y, const float in_z, const float in_w):
		_vx(in_x),
		_vy(in_y),
		_vz(in_z),
		_vw(in_w)
	{
	}
	Vec4::Vec4(const Vec3& v, const float w):
		_vx(v._vx),
		_vy(v._vy),
		_vz(v._vz),
		_vw(w)
	{
	}

	float Vec4::operator[](const x_enum) const
	{
		return this->_vx;
	}

	float Vec4::operator[](const y_enum) const
	{
		return this->_vy;
	}

	float Vec4::operator[](const z_enum) const
	{
		return this->_vz;
	}

	float Vec4::operator[](const w_enum) const
	{
		return this->_vw;
	}

	void Vec4::x(const float v)
	{
		this->_vx = v;
	}

	void Vec4::y(const float v)
	{
		this->_vy = v;
	}

	void Vec4::z(const float v)
	{
		this->_vz = v;
	}

	void Vec4::w(const float v)
	{
		this->_vw = v;
	}

	float Vec4::x() const
	{
		return this->_vx;
	}

	float Vec4::y() const
	{
		return this->_vy;
	}

	float Vec4::z() const
	{
		return this->_vz;
	}

	float Vec4::w() const
	{
		return this->_vw;
	}

	Vec4 Vec4::operator+(void) const
	{
		return *this;
	}

	Vec4 Vec4::operator+(const Vec4& inV) const
	{
		return Vec4(this->_vx + inV._vx,
			this->_vy + inV._vy,
			this->_vz + inV._vz,
			this->_vw + inV._vw);
	}

	Vec4& Vec4::operator+=(const Vec4& inV)
	{

		this->_vx += inV._vx;
		this->_vy += inV._vy;
		this->_vz += inV._vz;
		this->_vw += inV._vw;
		return *this;
	}

	Vec4 Vec4::operator-(const Vec4& inV) const
	{
		return Vec4(this->_vx - inV._vx,
			this->_vy - inV._vy,
			this->_vz - inV._vz,
			this->_vw - inV._vw);
	}

	Vec4& Vec4::operator-=(const Vec4& inV)
	{

		this->_vx -= inV._vx;
		this->_vy -= inV._vy;
		this->_vz -= inV._vz;
		this->_vw -= inV._vw;
		return *this;
	}

	Vec4 Vec4::operator-(void) const
	{
		return  Vec4(-_vx, -_vy, -_vz, -_vw);
	}

	Vec4 Vec4::operator*(const float scale) const
	{
		return Vec4(this->_vx * scale,
			this->_vy * scale,
			this->_vz * scale,
			this->_vw * scale);
	}

	Vec4& Vec4::operator*=(const float scale)
	{
		this->_vx *= scale;
		this->_vy *= scale;
		this->_vz *= scale;
		this->_vw *= scale;

		return *this;
	}

	Vec4 Vec4::operator*(const Mat4& m) const
	{
		return Vec4(
			this->x() * m._m0 + this->y() * m._m4 + this->z() * m._m8 + this->w() * m._m12,
			this->x() * m._m1 + this->y() * m._m5 + this->z() * m._m9 + this->w() * m._m13,
			this->x() * m._m2 + this->y() * m._m6 + this->z() * m._m10 + this->w() * m._m14,
			this->x() * m._m3 + this->y() * m._m7 + this->z() * m._m11 + this->w() * m._m15
		);
	}

	Vec4& Vec4::operator*=(const Mat4& m)
	{
		float tx = this->x() * m._m0 + this->y() * m._m4 + this->z() * m._m8 + this->w() * m._m12;
		float ty = this->x() * m._m1 + this->y() * m._m5 + this->z() * m._m9 + this->w() * m._m13;
		float tz = this->x() * m._m2 + this->y() * m._m6 + this->z() * m._m10 + this->w() * m._m14;
		float tw = this->x() * m._m3 + this->y() * m._m7 + this->z() * m._m11 + this->w() * m._m15;

		this->x(tx);
		this->y(ty);
		this->z(tz);
		this->w(tw);

		return *this;
	}

	Vec4& Vec4::norm(void) noexcept
	{
		*this = getNorm();
		return *this;
	}

	Vec4 Vec4::getNorm(void) const noexcept
	{
		const double inverseLength = Detail::InverseLength(_vx, _vy, _vz, _vw);
		if (inverseLength == 0.0)
			return Vec4();
		return Vec4(static_cast<float>(_vx * inverseLength), static_cast<float>(_vy * inverseLength), static_cast<float>(_vz * inverseLength), static_cast<float>(_vw * inverseLength));
	}



	float Vec4::dot(const Vec4& vIn) const
	{
		return (this->x() * vIn.x()) +
			(this->y() * vIn.y()) +
			(this->z() * vIn.z()) +
			(this->w() * vIn.w());
	}

	float Vec4::len() const
	{
		return std::sqrt(_vx * _vx + _vy * _vy + _vz * _vz + _vw * _vw);
	}

	void Vec4::set(const float inX, const float inY, const float inZ, const float inW)
	{
		this->_vx = inX;
		this->_vy = inY;
		this->_vz = inZ;
		this->_vw = inW;
	}

	void Vec4::set(const Vec4& A)
	{
		this->_vx = A._vx;
		this->_vy = A._vy;
		this->_vz = A._vz;
		this->_vw = A._vw;
	}

	void Vec4::set(const Vec3& v, const float w)
	{
		this->_vx = v.x();
		this->_vy = v.y();
		this->_vz = v.z();
		this->_vw = w;
	}

	bool Vec4::isEqual(const Vec4& v, const float epsilon) const
	{
		return Util::isEqual(this->x(), v.x(), epsilon) &&
			Util::isEqual(this->y(), v.y(), epsilon) &&
			Util::isEqual(this->z(), v.z(), epsilon) &&
			Util::isEqual(this->w(), v.w(), epsilon);
	}

	bool Vec4::isZero(const float epsilon) const
	{
		return Util::isZero(this->x(), epsilon) &&
			Util::isZero(this->y(), epsilon) &&
			Util::isZero(this->z(), epsilon) &&
			Util::isZero(this->w(), epsilon);
	}

	void Vec4::Print(const char* pName) const
	{
		std::printf("%s: [%.4f, %.4f, %.4f, %.4f]\n", pName, this->x(), this->y(), this->z(), this->w());
	}

	Vec4 operator*(const float scale, const Vec4& inV)
	{
		return Vec4(scale * inV._vx,
			scale * inV._vy,
			scale * inV._vz,
			scale * inV._vw);
	}



	float& Vec4::operator[] (const enum x_enum) {

		return this->_vx;
	}
	float& Vec4::operator[] (const enum y_enum) {

		return this->_vy;
	}
	float& Vec4::operator[] (const enum z_enum) {

		return this->_vz;
	}
	float& Vec4::operator[] (const enum w_enum) {

		return this->_vw;
	}

	/*Vec4 operator*(const float scale, const Vec4& inV)
	{
		return Vec4();
	}*/

}

//--- End of File ---
