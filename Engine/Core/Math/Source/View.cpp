#include "Arcspan/Math/View.h"
#include "VectorLength.h"

#include <cmath>
#include <limits>

namespace Arcspan::Math
{
    namespace
    {
        bool Finite(const Vec3& value) noexcept
        {
            return std::isfinite(value.x()) && std::isfinite(value.y()) && std::isfinite(value.z());
        }

        bool ValidRotation(const Quat& q) noexcept
        {
            return Detail::InverseLength(q.x(), q.y(), q.z(), q.w()) != 0.0;
        }

        bool RigidView(const Vec3& position, const Mat4& rotation, Mat4& outView) noexcept
        {
            constexpr double limit = std::numeric_limits<float>::max();
            const double x = position.x(), y = position.y(), z = position.z();
            const double tx = -(x * rotation.m0() + y * rotation.m1() + z * rotation.m2());
            const double ty = -(x * rotation.m4() + y * rotation.m5() + z * rotation.m6());
            const double tz = -(x * rotation.m8() + y * rotation.m9() + z * rotation.m10());
            if (!(std::abs(tx) <= limit && std::abs(ty) <= limit && std::abs(tz) <= limit))
                return false;

            Mat4 candidate = rotation.getT();
            candidate.set(Row4::i3, Vec4(static_cast<float>(tx), static_cast<float>(ty), static_cast<float>(tz), 1.0f));
            outView = candidate;
            return true;
        }
    }

    bool TryLookTo(const Vec3& eye, const Vec3& forward, const Vec3& up, Mat4& outView) noexcept
    {
        if (!Finite(eye) || !Finite(forward) || !Finite(up) ||
            Detail::InverseLength(forward.x(), forward.y(), forward.z()) == 0.0)
            return false;
        const Rot orientation(Orient::LocalToWorld, forward, up);
        return RigidView(eye, orientation, outView);
    }

    bool TryLookAt(const Vec3& eye, const Vec3& target, const Vec3& up, Mat4& outView) noexcept
    {
        if (!Finite(eye) || !Finite(target) || !Finite(up))
            return false;
        const double x = static_cast<double>(target.x()) - eye.x();
        const double y = static_cast<double>(target.y()) - eye.y();
        const double z = static_cast<double>(target.z()) - eye.z();
        const double inverse = Detail::InverseLength(x, y, z);
        if (inverse == 0.0)
            return false;
        const Vec3 direction(static_cast<float>(x * inverse), static_cast<float>(y * inverse), static_cast<float>(z * inverse));
        return TryLookTo(eye, direction, up, outView);
    }

    bool TryViewFromPose(const Vec3& position, const Quat& orientation, Mat4& outView) noexcept
    {
        if (!Finite(position) || !ValidRotation(orientation))
            return false;
        return RigidView(position, orientation.toMatrix(), outView);
    }

    bool TryViewFromTransform(const Transform& pose, Mat4& outView) noexcept
    {
        constexpr float rigidTolerance = 1e-5f;
        if (!pose.isFinite() || !pose.scale.isEqual(Vec3(1, 1, 1), rigidTolerance))
            return false;
        return TryViewFromPose(pose.position, pose.rotation, outView);
    }

    bool TryCameraWorld(const Vec3& position, const Quat& orientation, Mat4& outWorld) noexcept
    {
        if (!Finite(position) || !ValidRotation(orientation))
            return false;
        Mat4 candidate = orientation.toMatrix();
        candidate.set(Row4::i3, Vec4(position, 1.0f));
        outWorld = candidate;
        return true;
    }
}
