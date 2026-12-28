//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#pragma once

namespace Arcspan::Math
{
	// Vector related proxies here:

	struct Vec3Proxy
	{
	public:

		// Suggested inteface:

		Vec3Proxy(float a, float b, float c);

		Vec3Proxy() = delete;
		Vec3Proxy(const Vec3Proxy &) = default;
		Vec3Proxy &operator = (const Vec3Proxy &) = default;
		~Vec3Proxy() = default;

		operator float() const;

		float operator * (const Vec3Proxy &r) const;

		bool operator > (const Vec3Proxy &r) const;
		bool operator < (const Vec3Proxy &r) const;
		bool operator == (const Vec3Proxy &r) const;
		bool operator >= (const Vec3Proxy &r) const;
		bool operator <= (const Vec3Proxy &r) const;
		bool operator != (const Vec3Proxy &r) const;

	private:
		float lengthsqr() const {
			return x * x + y * y + z * z;
		}

	private:
		float x;
		float y;
		float z;
	};

}


//--- End of File ---
