//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

namespace Arcspan::Math
{
	// Vector related proxies here:

	struct Vec4Proxy
	{
	public:

		// Suggested inteface:

	    Vec4Proxy(float a, float b, float c, float d);

		Vec4Proxy() = delete;
		Vec4Proxy(const Vec4Proxy &) = default;
		Vec4Proxy &operator = (const Vec4Proxy &) = default;
		~Vec4Proxy() = default;

		operator float() const;

		float operator * (const Vec4Proxy &r) const;

		bool operator > (const Vec4Proxy &r) const;
		bool operator < (const Vec4Proxy &r) const;
		bool operator == (const Vec4Proxy &r) const;

		bool operator >= (const Vec4Proxy &r) const;
		bool operator <= (const Vec4Proxy &r) const;
		bool operator != (const Vec4Proxy &r) const;

	private:
		float lengthsqr() const{
			return x * x + y * y + z * z + w * w;
		}

	private:
		float x;
		float y;
		float z;
		float w;
	};

}


//--- End of File ---
