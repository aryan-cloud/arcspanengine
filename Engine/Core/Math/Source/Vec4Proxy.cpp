//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#include "Arcspan/Math.h"

namespace Arcspan::Math
{
	Vec4Proxy::Vec4Proxy(float a, float b, float c, float d):
		x(a),
		y(b),
		z(c),
		w(d)
	{
	}

	Vec4Proxy::operator float() const
	{
		return Trig::sqrt(lengthsqr());
	}

	float Vec4Proxy::operator*(const Vec4Proxy& r) const
	{
		return static_cast<float>(*this) * static_cast<float>(r);
	}

	bool Vec4Proxy::operator>(const Vec4Proxy& r) const
	{
		return this->lengthsqr() > r.lengthsqr();
	}

	bool Vec4Proxy::operator<(const Vec4Proxy& r) const
	{
		return this->lengthsqr() < r.lengthsqr();
	}

	bool Vec4Proxy::operator==(const Vec4Proxy& r) const
	{
		return this->lengthsqr() == r.lengthsqr();
	}

	bool Vec4Proxy::operator>=(const Vec4Proxy& r) const
	{
		return this->lengthsqr() >= r.lengthsqr();
	}

	bool Vec4Proxy::operator<=(const Vec4Proxy& r) const
	{
		return this->lengthsqr() <= r.lengthsqr();
	}

	bool Vec4Proxy::operator!=(const Vec4Proxy& r) const
	{
		return this->lengthsqr() != r.lengthsqr();
	}

}

//--- End of File ---
