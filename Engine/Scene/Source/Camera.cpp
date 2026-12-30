#include "Arcspan/Scene/Camera.h"
#include "Arcspan/Math/View.h"
#include "Arcspan/Math/ScreenRay.h"

#include <cmath>
#include <limits>

namespace Arcspan::Scene
{
    using namespace Math;

    namespace
    {
        bool ValidQuaternion(const Quat& q) noexcept
        {
            return std::isfinite(q.x()) && std::isfinite(q.y()) && std::isfinite(q.z()) && std::isfinite(q.w()) &&
                (q.x() != 0.0f || q.y() != 0.0f || q.z() != 0.0f || q.w() != 0.0f);
        }

        OrthographicDesc OrthographicProjection(const CameraProjection& p) noexcept
        {
            return {p.left, p.right, p.bottom, p.top, p.nearPlane, p.farPlane, p.depthMode};
        }

        bool BuildProjection(const CameraProjection& p, Mat4& out) noexcept
        {
            switch (p.type)
            {
            case ProjectionType::Perspective:
                return TryPerspective({p.verticalFov, p.aspectRatio, p.nearPlane, p.farPlane, p.depthMode}, out);
            case ProjectionType::PerspectiveInfinite:
                return TryPerspectiveInfinite({p.verticalFov, p.aspectRatio, p.nearPlane, p.farPlane, p.depthMode}, out);
            case ProjectionType::PerspectiveOffCenter:
                return TryPerspectiveOffCenter({p.left, p.right, p.bottom, p.top, p.nearPlane, p.farPlane, p.depthMode}, out);
            case ProjectionType::PerspectiveOffCenterInfinite:
                return TryPerspectiveOffCenterInfinite({p.left, p.right, p.bottom, p.top, p.nearPlane, p.farPlane, p.depthMode}, out);
            case ProjectionType::Orthographic:
                return TryOrthographic(OrthographicProjection(p), out);
            }
            return false;
        }

        bool Infinite(ProjectionType type) noexcept
        {
            return type == ProjectionType::PerspectiveInfinite || type == ProjectionType::PerspectiveOffCenterInfinite;
        }

        bool CenteredPerspective(ProjectionType type) noexcept
        {
            return type == ProjectionType::Perspective || type == ProjectionType::PerspectiveInfinite;
        }

        FrustumSideExtents SideExtents(const CameraProjection& p) noexcept
        {
            if (!CenteredPerspective(p.type))
                return {p.left, p.right, p.bottom, p.top};
            const double top = static_cast<double>(p.nearPlane) * std::tan(static_cast<double>(p.verticalFov) * 0.5);
            const double right = top * p.aspectRatio;
            return {-right, right, -top, top};
        }

        bool SideInputsChanged(const CameraProjection& a, const CameraProjection& b) noexcept
        {
            if (CenteredPerspective(a.type))
                return a.verticalFov != b.verticalFov || a.aspectRatio != b.aspectRatio;
            return a.left != b.left || a.right != b.right || a.bottom != b.bottom || a.top != b.top;
        }
    }

    Camera::Camera() noexcept
    {
        const bool valid = BuildProjection(_projection, _projectionMatrix) && _projectionMatrix.tryInverse(_inverseProjection);
        static_cast<void>(valid);
    }

    bool Camera::setPosition(const Vec3& position) noexcept { return setPose(position, _orientation); }
    bool Camera::setOrientation(const Quat& orientation) noexcept { return setPose(_position, orientation); }

    bool Camera::setPose(const Vec3& position, const Quat& orientation) noexcept
    {
        if (_position.isEqual(position, 0.0f) &&
            (_orientation.isEqual(orientation, 0.0f) || _orientation.isEqual(-orientation, 0.0f)))
            return true;
        Mat4 view;
        if (!ValidQuaternion(orientation) || !TryViewFromPose(position, orientation, view))
            return false;
        const Quat normalized = orientation.getNorm();
        if (_position.isEqual(position, 0.0f) && _orientation.isSameRotation(normalized, 0.0f))
            return true;
        _position = position;
        _orientation = normalized;
        _poseDirty = _combinedDirty = _frustumDirty = true;
        return true;
    }

    bool Camera::setRigidPose(const Transform& pose) noexcept
    {
        Mat4 checked;
        return TryViewFromTransform(pose, checked) && setPose(pose.position, pose.rotation);
    }

    bool Camera::lookAt(const Vec3& target, const Vec3& up) noexcept
    {
        Mat4 view;
        if (!TryLookAt(_position, target, up, view)) return false;
        Mat4 world = view.getT();
        world.m3(0); world.m7(0); world.m11(0);
        world.set(Row4::i3, Vec4(0, 0, 0, 1));
        Quat rotation;
        return Quat::tryFromMatrix(world, rotation) && setOrientation(rotation);
    }

    bool Camera::lookTo(const Vec3& forward, const Vec3& up) noexcept
    {
        Mat4 view;
        if (!TryLookTo(_position, forward, up, view)) return false;
        Mat4 world = view.getT();
        world.m3(0); world.m7(0); world.m11(0);
        world.set(Row4::i3, Vec4(0, 0, 0, 1));
        Quat rotation;
        return Quat::tryFromMatrix(world, rotation) && setOrientation(rotation);
    }

    bool Camera::trySyncFromHierarchy(TransformHierarchy& hierarchy, TransformHandle handle) noexcept
    {
        Mat4 world;
        if (!hierarchy.tryGetWorldMatrix(handle, world))
            return false;
        const Vec3 translation(world.m12(), world.m13(), world.m14());
        world.m12(0); world.m13(0); world.m14(0);
        Quat rotation;
        return Quat::tryFromMatrix(world, rotation) && setPose(translation, rotation);
    }

    bool Camera::setProjection(const CameraProjection& projection) noexcept
    {
        Mat4 matrix, inverse;
        if (!BuildProjection(projection, matrix) || !matrix.tryInverse(inverse))
            return false;
        if (matrix.isEqual(_projectionMatrix, 0.0f) && projection.type == _projection.type &&
            projection.depthMode == _projection.depthMode)
        {
            if (_projection.nearPlane != projection.nearPlane ||
                (!Infinite(projection.type) && _projection.farPlane != projection.farPlane) ||
                SideInputsChanged(_projection, projection))
                _frustumDirty = true;
            _projection = projection;
            return true;
        }
        _projection = projection;
        _projectionMatrix = matrix;
        _inverseProjection = inverse;
        _combinedDirty = _frustumDirty = true;
        return true;
    }

    bool Camera::setDepthMode(DepthMode mode) noexcept
    {
        CameraProjection candidate = _projection;
        candidate.depthMode = mode;
        return setProjection(candidate);
    }

    bool Camera::setAspectRatio(float aspectRatio) noexcept
    {
        if (!std::isfinite(aspectRatio) || aspectRatio <= 0.0f)
            return false;
        CameraProjection candidate = _projection;
        candidate.aspectRatio = aspectRatio;
        if (!CenteredPerspective(candidate.type))
        {
            const double center = (static_cast<double>(candidate.left) + candidate.right) * 0.5;
            const double halfWidth = (static_cast<double>(candidate.top) - candidate.bottom) * aspectRatio * 0.5;
            const double left = center - halfWidth, right = center + halfWidth;
            constexpr double limit = std::numeric_limits<float>::max();
            if (!(std::abs(left) <= limit && std::abs(right) <= limit))
                return false;
            candidate.left = static_cast<float>(left);
            candidate.right = static_cast<float>(right);
        }
        return setProjection(candidate);
    }

    bool Camera::updatePose() const noexcept
    {
        if (!_poseDirty) return true;
        Mat4 view, inverse;
        if (!TryViewFromPose(_position, _orientation, view) || !TryCameraWorld(_position, _orientation, inverse))
            return false;
        _view = view;
        _inverseView = inverse;
        _poseDirty = false;
        return true;
    }

    bool Camera::updateCombined() const noexcept
    {
        if (!_combinedDirty) return true;
        if (!updatePose()) return false;
        const Mat4 combined = _view * _projectionMatrix;
        const Mat4 inverse = _inverseProjection * _inverseView;
        for (Row4 row : {Row4::i0, Row4::i1, Row4::i2, Row4::i3})
        {
            const Vec4 a = combined.get(row), b = inverse.get(row);
            if (!std::isfinite(a.x()) || !std::isfinite(a.y()) || !std::isfinite(a.z()) || !std::isfinite(a.w()) ||
                !std::isfinite(b.x()) || !std::isfinite(b.y()) || !std::isfinite(b.z()) || !std::isfinite(b.w()))
                return false;
        }
        _combined = combined;
        _inverseCombined = inverse;
        _combinedDirty = false;
        return true;
    }

    bool Camera::tryView(Mat4& out) const noexcept { if (!updatePose()) return false; out = _view; return true; }
    bool Camera::tryInverseView(Mat4& out) const noexcept { if (!updatePose()) return false; out = _inverseView; return true; }
    bool Camera::tryProjection(Mat4& out) const noexcept { out = _projectionMatrix; return true; }
    bool Camera::tryInverseProjection(Mat4& out) const noexcept { out = _inverseProjection; return true; }
    bool Camera::tryViewProjection(Mat4& out) const noexcept { if (!updateCombined()) return false; out = _combined; return true; }
    bool Camera::tryInverseViewProjection(Mat4& out) const noexcept { if (!updateCombined()) return false; out = _inverseCombined; return true; }

    bool Camera::tryFrustum(Frustum& out) const noexcept
    {
        if (!updatePose()) return false;
        if (_frustumDirty)
        {
            Frustum candidate;
            if (!Frustum::TryFromCamera(_projectionMatrix, _inverseView, _projection.nearPlane,
                _projection.farPlane, _projection.depthMode, Infinite(_projection.type),
                SideExtents(_projection), candidate)) return false;
            _frustum = candidate;
            _frustumDirty = false;
        }
        out = _frustum;
        return true;
    }

    bool Camera::tryProject(const Vec3& point, const Viewport& viewport, Vec3& out) const noexcept
    {
        return updatePose() && TryProjectFromPose(point, _projectionMatrix, _inverseView, viewport, out);
    }

    bool Camera::tryUnproject(const Vec3& point, const Viewport& viewport, Vec3& out) const noexcept
    {
        return updatePose() && TryUnprojectFromPose(point, _projectionMatrix, _inverseView, viewport, out);
    }

    bool Camera::tryRay(const Vec2& screen, const Viewport& viewport, Ray& out) const noexcept
    {
        if (!updatePose()) return false;
        if (_projection.type == ProjectionType::Orthographic)
            return TryScreenRayFromPose(screen, viewport, OrthographicProjection(_projection), _inverseView, out);
        return TryScreenRayFromPose(screen, viewport, _inverseProjection, _inverseView, false, _projection.depthMode, out);
    }
}
