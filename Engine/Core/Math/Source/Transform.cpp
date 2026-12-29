#include "Arcspan/Math/Transform.h"
#include "VectorLength.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace Arcspan::Math
{
    namespace
    {
        constexpr double basisTolerance = 4e-6;
        constexpr double reconstructionTolerance = 8e-6;
        constexpr double floatLimit = std::numeric_limits<float>::max();
        constexpr double subnormalSlack = 2.0 * std::numeric_limits<float>::denorm_min();

        bool IsFinite(const Vec3& value) noexcept
        {
            return std::isfinite(value.x()) && std::isfinite(value.y()) && std::isfinite(value.z());
        }

        Vec3 Apply(const Vec3& value, bool isPoint, const Mat4& matrix) noexcept
        {
            const double x = value.x(), y = value.y(), z = value.z();
            return Vec3(
                Detail::NarrowFloat(x * matrix.m0() + y * matrix.m4() + z * matrix.m8() + (isPoint ? matrix.m12() : 0.0)),
                Detail::NarrowFloat(x * matrix.m1() + y * matrix.m5() + z * matrix.m9() + (isPoint ? matrix.m13() : 0.0)),
                Detail::NarrowFloat(x * matrix.m2() + y * matrix.m6() + z * matrix.m10() + (isPoint ? matrix.m14() : 0.0)));
        }

        bool TryApplyInverse(const Transform& transform, const Vec3& value, bool isPoint, Vec3& out) noexcept
        {
            Mat4 inverse;
            if (!IsFinite(value) || !transform.tryInverseMatrix(inverse))
                return false;
            // Undo translation before applying the inverse linear block. The
            // precomputed float inverse translation can lose the small offset.
            const double x = static_cast<double>(value.x()) - (isPoint ? transform.position.x() : 0.0);
            const double y = static_cast<double>(value.y()) - (isPoint ? transform.position.y() : 0.0);
            const double z = static_cast<double>(value.z()) - (isPoint ? transform.position.z() : 0.0);
            const Vec3 result(
                Detail::NarrowFloat(x * inverse.m0() + y * inverse.m4() + z * inverse.m8()),
                Detail::NarrowFloat(x * inverse.m1() + y * inverse.m5() + z * inverse.m9()),
                Detail::NarrowFloat(x * inverse.m2() + y * inverse.m6() + z * inverse.m10()));
            if (!IsFinite(result))
                return false;
            out = result;
            return true;
        }

        using BasisRow = std::array<double, 3>;

        double Dot(const BasisRow& a, const BasisRow& b) noexcept
        {
            return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
        }

        double Determinant(const BasisRow (&rows)[3]) noexcept
        {
            const auto& [x0, y0, z0] = rows[0];
            const auto& [x1, y1, z1] = rows[1];
            const auto& [x2, y2, z2] = rows[2];
            return x0 * (y1 * z2 - z1 * y2) + y0 * (z1 * x2 - x1 * z2) + z0 * (x1 * y2 - y1 * x2);
        }

        Vec4 AsRow(const BasisRow& row) noexcept
        {
            return Vec4(static_cast<float>(row[0]), static_cast<float>(row[1]), static_cast<float>(row[2]), 0.0f);
        }

        Vec3 Lerp(const Vec3& a, const Vec3& b, double t) noexcept
        {
            return Vec3(Detail::NarrowFloat(std::lerp(static_cast<double>(a.x()), static_cast<double>(b.x()), t)),
                Detail::NarrowFloat(std::lerp(static_cast<double>(a.y()), static_cast<double>(b.y()), t)),
                Detail::NarrowFloat(std::lerp(static_cast<double>(a.z()), static_cast<double>(b.z()), t)));
        }
    }

    Mat4 Transform::toMatrix() const noexcept
    {
        const Mat4 basis = rotation.toMatrix();
        return Mat4(
            Vec4(basis.m0() * scale.x(), basis.m1() * scale.x(), basis.m2() * scale.x(), 0.0f),
            Vec4(basis.m4() * scale.y(), basis.m5() * scale.y(), basis.m6() * scale.y(), 0.0f),
            Vec4(basis.m8() * scale.z(), basis.m9() * scale.z(), basis.m10() * scale.z(), 0.0f),
            Vec4(position, 1.0f));
    }

    Vec3 Transform::transformPoint(const Vec3& point) const noexcept
    {
        return Apply(point, true, toMatrix());
    }

    Vec3 Transform::transformVector(const Vec3& vector) const noexcept
    {
        return Apply(vector, false, toMatrix());
    }

    Vec3 Transform::transformDirection(const Vec3& direction) const noexcept
    {
        return rotation.rotate(direction);
    }

    bool Transform::tryTransformNormal(const Vec3& normal, Vec3& out) const noexcept
    {
        if (!isFinite() || !IsFinite(normal) || scale.x() == 0.0f || scale.y() == 0.0f || scale.z() == 0.0f)
            return false;
        const double x = static_cast<double>(normal.x()) / scale.x();
        const double y = static_cast<double>(normal.y()) / scale.y();
        const double z = static_cast<double>(normal.z()) / scale.z();
        const double lengthScale = Detail::InverseLength(x, y, z);
        if (lengthScale == 0.0)
            return false;
        out = rotation.rotate(Vec3(static_cast<float>(x * lengthScale),
            static_cast<float>(y * lengthScale), static_cast<float>(z * lengthScale)));
        return true;
    }

    bool Transform::tryInverseMatrix(Mat4& out) const noexcept
    {
        return isFinite() && toMatrix().tryInverse(out);
    }

    bool Transform::tryInverseTransformPoint(const Vec3& point, Vec3& out) const noexcept
    {
        return TryApplyInverse(*this, point, true, out);
    }

    bool Transform::tryInverseTransformVector(const Vec3& vector, Vec3& out) const noexcept
    {
        return TryApplyInverse(*this, vector, false, out);
    }

    bool Transform::tryFromMatrix(const Mat4& matrix, Transform& out) noexcept
    {
        const Vec3 translation(matrix.m12(), matrix.m13(), matrix.m14());
        if (!IsFinite(translation) || matrix.m3() != 0.0f || matrix.m7() != 0.0f ||
            matrix.m11() != 0.0f || matrix.m15() != 1.0f)
            return false;

        const BasisRow linear[3] = {{matrix.m0(), matrix.m1(), matrix.m2()},
            {matrix.m4(), matrix.m5(), matrix.m6()}, {matrix.m8(), matrix.m9(), matrix.m10()}};
        BasisRow basis[3];
        double magnitudes[3];
        for (int row = 0; row < 3; ++row)
        {
            const double magnitude = std::sqrt(Dot(linear[row], linear[row]));
            if (!std::isfinite(magnitude) || magnitude == 0.0 || magnitude > floatLimit * (1.0 + reconstructionTolerance))
                return false;
            magnitudes[row] = magnitude;
            for (int column = 0; column < 3; ++column)
                basis[row][column] = linear[row][column] / magnitude;
        }

        const double determinant = Determinant(basis);
        if (std::abs(Dot(basis[0], basis[1])) > basisTolerance ||
            std::abs(Dot(basis[0], basis[2])) > basisTolerance ||
            std::abs(Dot(basis[1], basis[2])) > basisTolerance ||
            std::abs(std::abs(determinant) - 1.0) > basisTolerance)
            return false;

        float scales[3];
        for (int axis = 0; axis < 3; ++axis)
            scales[axis] = static_cast<float>(std::min(magnitudes[axis], floatLimit));
        if (determinant < 0.0)
        {
            int reflectedAxis = 0;
            for (int axis = 1; axis < 3; ++axis)
            {
                if (magnitudes[axis] > magnitudes[reflectedAxis])
                    reflectedAxis = axis;
            }
            scales[reflectedAxis] = -scales[reflectedAxis];
            for (double& component : basis[reflectedAxis])
                component = -component;
        }

        Quat rotation;
        if (!Quat::tryFromMatrix(Mat4(AsRow(basis[0]), AsRow(basis[1]), AsRow(basis[2]),
            Vec4(0.0f, 0.0f, 0.0f, 1.0f)), rotation))
            return false;

        const Transform candidate(translation, rotation, Vec3(scales[0], scales[1], scales[2]));
        const Mat4 reconstructed = candidate.toMatrix();
        constexpr Row4 rows[] = {Row4::i0, Row4::i1, Row4::i2};
        for (int row = 0; row < 3; ++row)
        {
            const Vec4 rebuilt = reconstructed.get(rows[row]);
            const float components[] = {rebuilt.x(), rebuilt.y(), rebuilt.z()};
            const double tolerance = magnitudes[row] * reconstructionTolerance + subnormalSlack;
            for (int column = 0; column < 3; ++column)
            {
                if (!(std::abs(components[column] - linear[row][column]) <= tolerance))
                    return false;
            }
        }
        out = candidate;
        return true;
    }

    bool Transform::isFinite() const noexcept
    {
        return IsFinite(position) && IsFinite(scale) && std::isfinite(rotation.x()) &&
            std::isfinite(rotation.y()) && std::isfinite(rotation.z()) && std::isfinite(rotation.w());
    }

    bool Transform::isIdentity(float epsilon) const noexcept
    {
        return isEqual(Transform(), epsilon);
    }

    bool Transform::isEqual(const Transform& rhs, float epsilon) const noexcept
    {
        return isFinite() && rhs.isFinite() && std::isfinite(epsilon) &&
            position.isEqual(rhs.position, epsilon) && scale.isEqual(rhs.scale, epsilon) &&
            rotation.isSameRotation(rhs.rotation, epsilon);
    }

    Mat4 Transform::Compose(const Transform& local, const Transform& parent) noexcept
    {
        return local.toMatrix() * parent.toMatrix();
    }

    Transform Transform::Interpolate(const Transform& start, const Transform& end, float t) noexcept
    {
        if (!std::isfinite(t) || t <= 0.0f)
            return start;
        if (t >= 1.0f)
            return end;
        return Transform(Lerp(start.position, end.position, t), Quat::Slerp(start.rotation, end.rotation, t),
            Lerp(start.scale, end.scale, t));
    }
}
