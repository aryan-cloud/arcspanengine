#include "Arcspan/Math/Viewport.h"
#include "CameraCoordinates.h"

#include <cmath>
#include <limits>

namespace Arcspan::Math
{
    namespace
    {
        using Detail::Coordinates;

        bool Finite(const Coordinates& value) noexcept
        {
            return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
        }

        double DepthRange(const Viewport& viewport) noexcept
        {
            return static_cast<double>(viewport.maxDepth) - viewport.minDepth;
        }

        Coordinates ScreenNdc(const Vec3& screen, const Viewport& viewport) noexcept
        {
            const double depth = (static_cast<double>(screen.z()) - viewport.minDepth) / DepthRange(viewport);
            return Detail::ScreenToNdc(Vec2(screen.x(), screen.y()), viewport, depth);
        }

        bool Project(const Coordinates& point, const Mat4& matrix, const Viewport& viewport, Vec3& out) noexcept
        {
            Coordinates ndc;
            if (!viewport.isValid() || !Detail::TryHomogeneous(point, matrix, ndc))
                return false;
            return Detail::TryNarrow({
                viewport.x + (ndc.x + 1.0) * 0.5 * viewport.width,
                viewport.y + (1.0 - ndc.y) * 0.5 * viewport.height,
                viewport.minDepth + ndc.z * DepthRange(viewport)
            }, out);
        }
    }

    bool Detail::ValidProjection(const Mat4& m) noexcept
    {
        if (!(m.m0() > 0 && m.m5() > 0) || !std::isfinite(m.m0()) || !std::isfinite(m.m5()) ||
            !std::isfinite(m.m10()) || !std::isfinite(m.m14()) ||
            m.m1() != 0 || m.m2() != 0 || m.m3() != 0 || m.m4() != 0 || m.m6() != 0 || m.m7() != 0)
            return false;
        if (m.m11() == 1 && m.m15() == 0)
            return m.m12() == 0 && m.m13() == 0 && m.m14() != 0 && std::isfinite(m.m8()) && std::isfinite(m.m9());
        return m.m11() == 0 && m.m15() == 1 && m.m8() == 0 && m.m9() == 0 && m.m10() != 0 &&
            std::isfinite(m.m12()) && std::isfinite(m.m13());
    }

    bool Detail::ValidCameraWorld(const Mat4& pose) noexcept
    {
        if (!Finite(Eye(pose)))
            return false;
        Mat4 rotation = pose;
        rotation.set(Row4::i3, Vec4(0, 0, 0, pose.m15()));
        return rotation.isRotation();
    }

    Detail::Coordinates Detail::ScreenToNdc(const Vec2& screen, const Viewport& viewport, double depth) noexcept
    {
        return {2.0 * (static_cast<double>(screen.x()) - viewport.x) / viewport.width - 1.0,
            1.0 - 2.0 * (static_cast<double>(screen.y()) - viewport.y) / viewport.height, depth};
    }

    bool Detail::TryHomogeneous(const Coordinates& point, const Mat4& matrix, Coordinates& out) noexcept
    {
        const auto [x, y, z] = point;
        const double w0 = x * matrix.m3(), w1 = y * matrix.m7(), w2 = z * matrix.m11(), w3 = matrix.m15();
        const double w = w0 + w1 + w2 + w3;
        const double magnitude = std::abs(w0) + std::abs(w1) + std::abs(w2) + std::abs(w3);
        if (!std::isfinite(w) || !std::isfinite(magnitude) ||
            std::abs(w) <= 8.0 * std::numeric_limits<double>::epsilon() * magnitude)
            return false;
        out = {
            (x * matrix.m0() + y * matrix.m4() + z * matrix.m8() + matrix.m12()) / w,
            (x * matrix.m1() + y * matrix.m5() + z * matrix.m9() + matrix.m13()) / w,
            (x * matrix.m2() + y * matrix.m6() + z * matrix.m10() + matrix.m14()) / w
        };
        return Finite(out);
    }

    bool Detail::TryNarrow(const Coordinates& point, Vec3& out) noexcept
    {
        const auto [x, y, z] = point;
        constexpr double limit = std::numeric_limits<float>::max();
        if (!(std::abs(x) <= limit && std::abs(y) <= limit && std::abs(z) <= limit))
            return false;
        out = Vec3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
        return true;
    }

    bool Viewport::isValid() const noexcept
    {
        return std::isfinite(x) && std::isfinite(y) && std::isfinite(width) && std::isfinite(height) &&
            std::isfinite(minDepth) && std::isfinite(maxDepth) && width > 0.0f && height > 0.0f &&
            minDepth >= 0.0f && maxDepth <= 1.0f && minDepth < maxDepth;
    }

    bool TryProject(const Vec3& point, const Mat4& matrix, const Viewport& viewport, Vec3& out) noexcept
    {
        return Project(Detail::Widen(point), matrix, viewport, out);
    }

    bool TryUnproject(const Vec3& screen, const Mat4& matrix, const Viewport& viewport, Vec3& out) noexcept
    {
        if (!viewport.isValid())
            return false;
        Coordinates world;
        return Detail::TryHomogeneous(ScreenNdc(screen, viewport), matrix, world) && Detail::TryNarrow(world, out);
    }

    bool TryProjectFromPose(const Vec3& point, const Mat4& projection, const Mat4& cameraWorld,
        const Viewport& viewport, Vec3& out) noexcept
    {
        if (!Detail::ValidCameraWorld(cameraWorld) || !Detail::ValidProjection(projection))
            return false;
        const auto [x, y, z] = Detail::Eye(cameraWorld);
        const Coordinates relative{point.x() - x, point.y() - y, point.z() - z};
        return Project({
            Detail::Dot(relative, {cameraWorld.m0(), cameraWorld.m1(), cameraWorld.m2()}),
            Detail::Dot(relative, {cameraWorld.m4(), cameraWorld.m5(), cameraWorld.m6()}),
            Detail::Dot(relative, {cameraWorld.m8(), cameraWorld.m9(), cameraWorld.m10()})
        }, projection, viewport, out);
    }

    bool TryUnprojectFromPose(const Vec3& screen, const Mat4& projection, const Mat4& cameraWorld,
        const Viewport& viewport, Vec3& out) noexcept
    {
        if (!viewport.isValid() || !Finite(Detail::Widen(screen)) ||
            !Detail::ValidCameraWorld(cameraWorld) || !Detail::ValidProjection(projection))
            return false;
        const auto [x, y, depth] = ScreenNdc(screen, viewport);
        // Solve the sparse projection directly. In particular, infinity in an
        // infinite projection stays an exact zero denominator at its depth endpoint.
        const double depthScale = projection.m10(), depthOffset = projection.m14();
        Coordinates view;
        if (projection.m11() == 1.0f)
        {
            const double denominator = depth - depthScale;
            if (denominator == 0.0)
                return false;
            view.z = depthOffset / denominator;
            view.x = (x - projection.m8()) * view.z / projection.m0();
            view.y = (y - projection.m9()) * view.z / projection.m5();
        }
        else
        {
            view = {(x - projection.m12()) / projection.m0(), (y - projection.m13()) / projection.m5(),
                (depth - depthOffset) / depthScale};
        }
        const auto [dx, dy, dz] = Detail::RotateToWorld(view, cameraWorld);
        const auto [cx, cy, cz] = Detail::Eye(cameraWorld);
        return Detail::TryNarrow({dx + cx, dy + cy, dz + cz}, out);
    }
}
