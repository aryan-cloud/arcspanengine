//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

#include "Arcspan/Math.h"

namespace Arcspan::Math
{




	Rot::Rot()
	{
		this->_m0 = 1.0f; this->_m1 = 0.0f; this->_m2 = 0.0f; this->_m3 = 0.0f;
		this->_m4 = 0.0f; this->_m5 = 1.0f; this->_m6 = 0.0f; this->_m7 = 0.0f;
		this->_m8 = 0.0f; this->_m9 = 0.0f; this->_m10 = 1.0f; this->_m11 = 0.0f;
		this->_m12 = 0.0f; this->_m13 = 0.0f; this->_m14 = 0.0f; this->_m15 = 1.0f;
	}

	Rot::Rot(const enum Identity_enum) {
		this->set(Identity);
	}
	Rot::Rot(const Mat4& m) : Mat4()
	{
	}
	Rot::Rot(const Rot1 type, const float angle)
	{
		float c = Trig::cos(angle);
		float s = Trig::sin(angle);

		this->set(Identity); // Start from identity

		switch (type)
		{
		case Rot1::X:
			this->_m5 = c;   this->_m6 = s;
			this->_m9 = -s;   this->_m10 = c;
			break;

		case Rot1::Y:
			this->_m0 = c;   this->_m2 = -s;
			this->_m8 = s;  this->_m10 = c;
			break;

		case Rot1::Z:
			this->_m0 = c;   this->_m1 = s;
			this->_m4 = -s;   this->_m5 = c;
			break;

		default:
			break;
		}
	}
	Rot::Rot(const Rot3 mode, const float angle_0, const float angle_1, const float angle_2)
	{
		Mat4 temp;

		switch (mode)
		{
		case Rot3::XYZ:


			temp = Rot(Rot1::X, angle_0) * Rot(Rot1::Y, angle_1) * Rot(Rot1::Z, angle_2);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::XZY:
			temp = Rot(Rot1::X, angle_0) * Rot(Rot1::Z, angle_2) * Rot(Rot1::Y, angle_1);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::YXZ:
			temp = Rot(Rot1::Y, angle_1) * Rot(Rot1::X, angle_0) * Rot(Rot1::Z, angle_2);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::YZX:
			temp = Rot(Rot1::Y, angle_1) * Rot(Rot1::Z, angle_2) * Rot(Rot1::X, angle_0);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::ZXY:
			temp = Rot(Rot1::Z, angle_2) * Rot(Rot1::X, angle_0) * Rot(Rot1::Y, angle_1);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::ZYX:
			temp = Rot(Rot1::Z, angle_2) * Rot(Rot1::Y, angle_1) * Rot(Rot1::X, angle_0);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		default:
			this->set(Identity);
			break;
		}

	}

	Rot::Rot(const Axis mode, const Vec3& vAxis, const float angle_radians)
	{
		if (mode == Axis::AxisAngle) {
			Vec3 a = vAxis.getNorm();

			const float x = a[x_enum::x];
			const float y = a[y_enum::y];
			const float z = a[z_enum::z];

			float c = Trig::cos(angle_radians);
			float s = Trig::sin(angle_radians);
			float t = 1.0f - c;

			this->_m0 = c + x * x * t;
			this->_m1 = y * x * t + z * s;
			this->_m2 = z * x * t - y * s;
			this->_m3 = 0.0f;

			this->_m4 = x * y * t - z * s;
			this->_m5 = t * y * y + c;
			this->_m6 = z * y * t + x * s;
			this->_m7 = 0.0f;

			this->_m8 = x * z * t + y * s;
			this->_m9 = y * z * t - x * s;
			this->_m10 = t * z * z + c;
			this->_m11 = 0.0f;

			this->_m12 = 0.0f;
			this->_m13 = 0.0f;
			this->_m14 = 0.0f;
			this->_m15 = 1.0f;
		}

		if (mode == Axis::UnitAxisAngle) {

			const float x = vAxis.x();
			const float y = vAxis.y();
			const float z = vAxis.z();


			const float c = Trig::cos(angle_radians);
			const float s = Trig::sin(angle_radians);
			const float t = 1.0f - c;


			this->_m0 = c + x * x * t;
			this->_m1 = y * x * t + z * s;
			this->_m2 = z * x * t - y * s;
			this->_m3 = 0.0f;

			this->_m4 = x * y * t - z * s;
			this->_m5 = c + y * y * t;
			this->_m6 = z * y * t + x * s;
			this->_m7 = 0.0f;

			this->_m8 = x * z * t + y * s;
			this->_m9 = y * z * t - x * s;
			this->_m10 = c + z * z * t;
			this->_m11 = 0.0f;

			this->_m12 = 0.0f;
			this->_m13 = 0.0f;
			this->_m14 = 0.0f;
			this->_m15 = 1.0f;
		}
	}

	Rot::Rot(const Orient mode, const Vec3& dof, const Vec3& up)
	{
		if (mode == Orient::WorldToLocal)
		{

			Vec3 f = dof.getNorm();
			Vec3 r = up.getNorm();
			Vec3 u = f.cross(r);
			u.norm();


			this->_m0 = -u.x();
			this->_m1 = r.x();
			this->_m2 = f.x();
			this->_m3 = 0.0f;

			this->_m4 = -u.y();
			this->_m5 = r.y();
			this->_m6 = f.y();
			this->_m7 = 0.0f;

			this->_m8 = -u.z();
			this->_m9 = r.z();
			this->_m10 = f.z();
			this->_m11 = 0.0f;

			this->_m12 = 0.0f;
			this->_m13 = 0.0f;
			this->_m14 = 0.0f;
			this->_m15 = 1.0f;


		}


		if (mode == Orient::LocalToWorld)
		{

			Vec3 s = dof.getNorm();
			Vec3 t = up.getNorm();
			Vec3 w = s.cross(t);
			w.norm();


			this->_m0 = -w.x();
			this->_m1 = -w.y();
			this->_m2 = -w.z();
			this->_m3 = 0.0f;

			this->_m4 = t.x();
			this->_m5 = t.y();
			this->_m6 = t.z();
			this->_m7 = 0.0f;

			this->_m8 = s.x();
			this->_m9 = s.y();
			this->_m10 = s.z();
			this->_m11 = 0.0f;

			this->_m12 = 0.0f;
			this->_m13 = 0.0f;
			this->_m14 = 0.0f;
			this->_m15 = 1.0f;


		}
	}

	void Rot::set(const Identity_enum)
	{
		this->_m0 = 1.0f;	this->_m1 = 0.0f;	this->_m2 = 0.0f;	this->_m3 = 0.0f;
		this->_m4 = 0.0f;	this->_m5 = 1.0f;	this->_m6 = 0.0f;	this->_m7 = 0.0f;
		this->_m8 = 0.0f;	this->_m9 = 0.0f;	this->_m10 = 1.0f;	this->_m11 = 0.0f;
		this->_m12 = 0.0f;	this->_m13 = 0.0f;	this->_m14 = 0.0f;	this->_m15 = 1.0f;
	}

	void Rot::set(const Rot& r)
	{
		this->_m0 = r._m0;
		this->_m1 = r._m1;
		this->_m2 = r._m2;
		this->_m3 = r._m3;
		this->_m4 = r._m4;
		this->_m5 = r._m5;
		this->_m6 = r._m6;
		this->_m7 = r._m7;
		this->_m8 = r._m8;
		this->_m9 = r._m9;
		this->_m10 = r._m10;
		this->_m11 = r._m11;
		this->_m12 = r._m12;
		this->_m13 = r._m13;
		this->_m14 = r._m14;
		this->_m15 = r._m15;
	}


	void Rot::set(const Rot1 type, const float angle)
	{
		this->set(Identity);

		float c = Trig::cos(angle);
		float s = Trig::sin(angle);

		switch (type)
		{
		case Rot1::X:

			this->_m5 = c;	this->_m6 = s;
			this->_m9 = -s;	this->_m10 = c;
			break;

		case Rot1::Y:
			this->_m0 = c;	this->_m2 = -s;
			this->_m8 = s;	this->_m10 = c;
			break;

		case Rot1::Z:
			this->_m0 = c;	this->_m1 = s;
			this->_m4 = -s;	this->_m5 = c;
			break;

		default:
			break;
		}
	}

	void Rot::set(const Rot3 mode, const float angle_0, const float angle_1, const float angle_2)
	{
		Mat4 temp;

		switch (mode)
		{
		case Rot3::XYZ:


			temp = Rot(Rot1::X, angle_0) * Rot(Rot1::Y, angle_1) * Rot(Rot1::Z, angle_2);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::XZY:
			temp = Rot(Rot1::X, angle_0) * Rot(Rot1::Z, angle_2) * Rot(Rot1::Y, angle_1);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::YXZ:
			temp = Rot(Rot1::Y, angle_1) * Rot(Rot1::X, angle_0) * Rot(Rot1::Z, angle_2);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::YZX:
			temp = Rot(Rot1::Y, angle_1) * Rot(Rot1::Z, angle_2) * Rot(Rot1::X, angle_0);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::ZXY:
			temp = Rot(Rot1::Z, angle_2) * Rot(Rot1::X, angle_0) * Rot(Rot1::Y, angle_1);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		case Rot3::ZYX:
			temp = Rot(Rot1::Z, angle_2) * Rot(Rot1::Y, angle_1) * Rot(Rot1::X, angle_0);
			this->_m0 = temp._m0; this->_m1 = temp._m1; this->_m2 = temp._m2; this->_m3 = temp._m3;
			this->_m4 = temp._m4; this->_m5 = temp._m5; this->_m6 = temp._m6; this->_m7 = temp._m7;
			this->_m8 = temp._m8; this->_m9 = temp._m9; this->_m10 = temp._m10; this->_m11 = temp._m11;
			this->_m12 = temp._m12; this->_m13 = temp._m13; this->_m14 = temp._m14; this->_m15 = temp._m15;
			break;

		default:
			this->set(Identity);
			break;
		}




	}


	void Rot::set(const Axis mode, const Vec3& vAxis, const float angle_radians)
	{
		if (mode == Axis::AxisAngle) {
			Vec3 a = vAxis.getNorm();

			const float x = a.x();
			const float y = a.y();
			const float z = a.z();

			float c = Trig::cos(angle_radians);
			float s = Trig::sin(angle_radians);
			float t = 1.0f - c;

			this->_m0 = c + x * x  * t ;
			this->_m1 = y * x * t + z * s;
			this->_m2 = z * x * t - y * s;
			this->_m3 = 0.0f;

			this->_m4 = x * y * t - z * s;
			this->_m5 = t * y * y + c;
			this->_m6 = z * y * t + x * s;
			this->_m7 = 0.0f;

			this->_m8 = x * z * t + y * s;
			this->_m9 = y * z * t - x * s;
			this->_m10 = t * z * z + c;
			this->_m11 = 0.0f;

			this->_m12 = 0.0f;
			this->_m13 = 0.0f;
			this->_m14 = 0.0f;
			this->_m15 = 1.0f;
		}

		if (mode == Axis::UnitAxisAngle) {

			const float x = vAxis.x();
			const float y = vAxis.y();
			const float z = vAxis.z();


			const float c = Trig::cos(angle_radians);
			const float s = Trig::sin(angle_radians);
			const float t = 1.0f - c;


			this->_m0 = c + x * x * t;
			this->_m1 = y * x * t + z * s;
			this->_m2 = z * x * t - y * s;
			this->_m3 = 0.0f;

			this->_m4 = x * y * t - z * s;
			this->_m5 = c + y * y * t;
			this->_m6 = z * y * t + x * s;
			this->_m7 = 0.0f;

			this->_m8 = x * z * t + y * s;
			this->_m9 = y * z * t - x * s;
			this->_m10 = c + z * z * t;
			this->_m11 = 0.0f;

			this->_m12 = 0.0f;
			this->_m13 = 0.0f;
			this->_m14 = 0.0f;
			this->_m15 = 1.0f;
		}


	}

	void Rot::set(const Orient mode, const Vec3& dof, const Vec3& up)
	{
		if (mode == Orient::WorldToLocal)
		{

			Vec3 f = dof.getNorm();
			Vec3 r = up.getNorm();
			Vec3 u = f.cross(r);
			u.norm();


			this->_m0 = -u.x();
			this->_m1 = r.x();
			this->_m2 = f.x();
			this->_m3 = 0.0f;

			this->_m4 = -u.y();
			this->_m5 = r.y();
			this->_m6 = f.y();
			this->_m7 = 0.0f;

			this->_m8 = -u.z();
			this->_m9 = r.z();
			this->_m10 = f.z();
			this->_m11 = 0.0f;

			this->_m12 = 0.0f;
			this->_m13 = 0.0f;
			this->_m14 = 0.0f;
			this->_m15 = 1.0f;


		}


		if (mode == Orient::LocalToWorld)
		{

			Vec3 s = dof.getNorm();
			Vec3 t = up.getNorm();
			Vec3 w = s.cross(t);
			w.norm();


			this->_m0 = -w.x();
			this->_m1 = -w.y();
			this->_m2 = -w.z();
			this->_m3 = 0.0f;

			this->_m4 = t.x();
			this->_m5 = t.y();
			this->_m6 = t.z();
			this->_m7 = 0.0f;

			this->_m8 = s.x();
			this->_m9 = s.y();
			this->_m10 = s.z();
			this->_m11 = 0.0f;

			this->_m12 = 0.0f;
			this->_m13 = 0.0f;
			this->_m14 = 0.0f;
			this->_m15 = 1.0f;


		}
	}

}

// ---  End of File ---
