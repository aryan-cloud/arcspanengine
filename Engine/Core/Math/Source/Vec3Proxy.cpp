//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#include "Arcspan/Math.h"

namespace Arcspan::Math
{
	// Add Proxy here

	Vec3Proxy::Vec3Proxy(float a, float b, float c):
		x(a),
		y(b),
		z(c)
	{

	}

	Vec3Proxy::operator float() const
	{
		return Trig::sqrt(x * x + y * y + z * z);
	}

	float Vec3Proxy::operator*(const Vec3Proxy& r) const
	{
		return Trig::sqrt(x * x + y * y + z * z) * r;

	}

	bool Vec3Proxy::operator>(const Vec3Proxy& r) const
	{
		return this->lengthsqr() > r.lengthsqr();
	}

	bool Vec3Proxy::operator<(const Vec3Proxy& r) const
	{
		return this->lengthsqr() < r.lengthsqr();
	}

	bool Vec3Proxy::operator==(const Vec3Proxy& r) const
	{
		return this->lengthsqr() == r.lengthsqr();
	}

	bool Vec3Proxy::operator>=(const Vec3Proxy& r) const
	{
		return this->lengthsqr() >= r.lengthsqr();
	}

	bool Vec3Proxy::operator<=(const Vec3Proxy& r) const
	{
		return this->lengthsqr() <= r.lengthsqr();
	}

	bool Vec3Proxy::operator!=(const Vec3Proxy& r) const
	{
		return this->lengthsqr() != r.lengthsqr();
	}

}

//--- End of File ---
