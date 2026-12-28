//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#include "Arcspan/Math.h"
#include "VectorLength.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace Arcspan::Math
{


	Vec3::Vec3()
	{
		this->_vx = 0;
		this->_vy = 0;
		this->_vz = 0;
	}

	Vec3::Vec3(const float in_x, const float in_y, const float in_z):
		_vx(in_x), _vy(in_y), _vz(in_z)
	{
	}

	Vec3::Vec3(const Vec4& v)
	{
		this->_vx = v._vx;
		this->_vy = v._vy;
		this->_vz = v._vz;
	}

	Vec3& Vec3::operator=(const Vec4& v)
	{
		this->_vx = v._vx;
		this->_vy = v._vy;
		this->_vz = v._vz;

		return *this;

	}


	float& Vec3::operator[](const x_enum)
	{
		return this->_vx;
	}


	float& Vec3::operator[](const y_enum)
	{
		return this->_vy;
	}


	float& Vec3::operator[](const z_enum)
	{
		return this->_vz;
	}


	float Vec3::operator[](const x_enum) const
	{
		return this->_vx;
	}

	float Vec3::operator[](const y_enum) const {
		return this->_vy;
	}

	float Vec3::operator[](const z_enum) const {
		return this->_vz;
	}

	void Vec3::x(const float v)
	{
		this->_vx = v;
	}
	void Vec3::y(const float v)
	{
		this->_vy = v;
	}
	void Vec3::z(const float v)
	{
		this->_vz = v;
	}

	float Vec3::x() const
	{
		return this->_vx;
	}

	float Vec3::y() const
	{
		return this->_vy;
	}
	float Vec3::z() const
	{
		return this->_vz;
	}

	Vec3 Vec3::operator+(void) const
	{
		return *this;
	}

	Vec3 Vec3::operator+(const Vec3& inV) const
	{
		return Vec3(this->_vx + inV._vx,
					this->_vy + inV._vy,
					this->_vz + inV._vz);
	}

	Vec3& Vec3::operator+=(const Vec3& inV)
	{
		this->_vx += inV._vx;
		this->_vy += inV._vy;
		this->_vz += inV._vz;
		return *this;
	}

	Vec3 Vec3::operator-(const Vec3& inV) const
	{
		return Vec3(this->_vx - inV._vx,
					this->_vy - inV._vy,
					this->_vz - inV._vz);
	}

	Vec3& Vec3::operator-=(const Vec3& inV)
	{
		this->_vx -= inV._vx;
		this->_vy -= inV._vy;
		this->_vz -= inV._vz;
		return *this;
	}

	Vec3 Vec3::operator-(void) const
	{
		return Vec3(-_vx, -_vy, -_vz);
	}

	Vec3 Vec3::operator*(const float scale) const
	{
		return Vec3(this->_vx * scale,
					this->_vy * scale,
					this->_vz * scale);
	}

	Vec3& Vec3::operator*=(const float scale)
	{
		this->_vx *= scale;
		this->_vy *= scale;
		this->_vz *= scale;

		return *this;
	}

	Vec3 Vec3::operator*(const Mat3& m) const
	{
		return Vec3(
			this->_vx * m.m0() + this->_vy * m.m4() + this->_vz * m.m8(),
			this->_vx * m.m1() + this->_vy * m.m5() + this->_vz * m.m9(),
			this->_vx * m.m2() + this->_vy * m.m6() + this->_vz * m.m10()
		);
	}

	Vec3 &Vec3::operator*=(const Mat3& m)
	{
		float x = this->_vx * m.m0() + this->_vy * m.m4() + this->_vz * m.m8();
		float y = this->_vx * m.m1() + this->_vy * m.m5() + this->_vz * m.m9();
		float z = this->_vx * m.m2() + this->_vy * m.m6() + this->_vz * m.m10();

		this->_vx = x;
		this->_vy = y;
		this->_vz = z;

		return *this;
	}

	Vec3& Vec3::norm(void) noexcept
	{
		*this = getNorm();
		return *this;
	}

	Vec3 Vec3::getNorm(void) const noexcept
	{
		const double inverseLength = Detail::InverseLength(_vx, _vy, _vz);
		if (inverseLength == 0.0)
			return Vec3();
		return Vec3(static_cast<float>(_vx * inverseLength), static_cast<float>(_vy * inverseLength), static_cast<float>(_vz * inverseLength));
	}



	float Vec3::dot(const Vec3& vIn) const
	{
		return this->_vx * vIn._vx +
			this->_vy * vIn._vy +
			this->_vz * vIn._vz;
	}

	Vec3 Vec3::cross(const Vec3& vIn) const
	{
		float cx = this->_vy * vIn._vz - this->_vz * vIn._vy;
		float cy = this->_vz * vIn._vx - this->_vx * vIn._vz;
		float cz = this->_vx * vIn._vy - this->_vy * vIn._vx;

		return Vec3(cx, cy, cz);
	}

	Vec3Proxy Vec3::len(void) const
	{
		return Vec3Proxy(_vx, _vy, _vz);
	}


	float Vec3::getAngle(const Vec3& other) const noexcept
	{
		const double ax = _vx, ay = _vy, az = _vz;
		const double bx = other._vx, by = other._vy, bz = other._vz;
		const double inverseLengths = Detail::InverseLength(ax, ay, az)
			* Detail::InverseLength(bx, by, bz);
		if (inverseLengths == 0.0)
			return 0.0f;

		const double cosine = std::clamp((ax * bx + ay * by + az * bz) * inverseLengths, -1.0, 1.0);
		const double cx = ay * bz - az * by;
		const double cy = az * bx - ax * bz;
		const double cz = ax * by - ay * bx;
		const double sine = std::sqrt(cx * cx + cy * cy + cz * cz) * inverseLengths;
		return static_cast<float>(std::atan2(sine, cosine));
	}

	void Vec3::set(const float inX, const float inY, const float inZ)
	{
		this->_vx = inX;
		this->_vy = inY;
		this->_vz = inZ;
	}

	void Vec3::set(const Vec3& A)
	{
		this->_vx = A._vx;
		this->_vy = A._vy;
		this->_vz = A._vz;
	}

	void Vec3::set(const Vec4& A)
	{
		this->_vx = A.x();
		this->_vy = A.y();
		this->_vz = A.z();
	}

	bool Vec3::isEqual(const Vec3& v, const float epsilon) const
	{
		return Util::isEqual(this->_vx, v._vx, epsilon) &&
			Util::isEqual(this->_vy, v._vy, epsilon) &&
			Util::isEqual(this->_vz, v._vz, epsilon);
	}

	bool Vec3::isZero(const float epsilon) const
	{
		return Util::isZero(this->_vx, epsilon) &&
			Util::isZero(this->_vy, epsilon) &&
			Util::isZero(this->_vz, epsilon);
	}

	void Vec3::Print(const char* pName) const
	{
		std::printf("%s: [ %f %f %f ]\n", pName, this->_vx, this->_vy, this->_vz);
	}


	Vec3 operator*(const float scale, const Vec3& inV)
	{
		return Vec3(scale * inV._vx,
					scale * inV._vy,
					scale * inV._vz);
	}

}

//--- End of File ---
