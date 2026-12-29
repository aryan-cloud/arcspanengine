#pragma once

#include "TransformHierarchy.h"
#include "Arcspan/Math/Frustum.h"
#include "Arcspan/Math/Ray.h"
#include "Arcspan/Math/Viewport.h"

#include <cstddef>

namespace Arcspan::Scene
{
    namespace Testing { struct CameraAccess; }
    enum class ProjectionType { Perspective, PerspectiveInfinite, PerspectiveOffCenter,
        PerspectiveOffCenterInfinite, Orthographic };

    struct CameraProjection
    {
        ProjectionType type = ProjectionType::Perspective;
        Math::DepthMode depthMode = Math::DepthMode::ReverseZ;
        float verticalFov = 1.0471975512f;
        float aspectRatio = 16.0f / 9.0f;
        float nearPlane = 0.1f;
        float farPlane = 1000.0f;
        float left = -1.0f, right = 1.0f, bottom = -1.0f, top = 1.0f;
    };

    class Camera final
    {
    public:
        Camera() noexcept;

        [[nodiscard]] bool setPosition(const Math::Vec3& position) noexcept;
        [[nodiscard]] bool setOrientation(const Math::Quat& orientation) noexcept;
        [[nodiscard]] bool setPose(const Math::Vec3& position, const Math::Quat& orientation) noexcept;
        [[nodiscard]] bool setRigidPose(const Math::Transform& pose) noexcept;
        [[nodiscard]] bool lookAt(const Math::Vec3& target, const Math::Vec3& up = Math::Vec3(0, 1, 0)) noexcept;
        [[nodiscard]] bool lookTo(const Math::Vec3& forward, const Math::Vec3& up = Math::Vec3(0, 1, 0)) noexcept;
        [[nodiscard]] bool trySyncFromHierarchy(TransformHierarchy& hierarchy, TransformHandle handle) noexcept;
        [[nodiscard]] bool setProjection(const CameraProjection& projection) noexcept;
        [[nodiscard]] bool setDepthMode(Math::DepthMode mode) noexcept;
        [[nodiscard]] bool setAspectRatio(float aspectRatio) noexcept;

        [[nodiscard]] Math::Vec3 position() const noexcept { return _position; }
        [[nodiscard]] Math::Quat orientation() const noexcept { return _orientation; }
        [[nodiscard]] CameraProjection projection() const noexcept { return _projection; }
        [[nodiscard]] Math::Vec3 forward() const noexcept { return _orientation.rotate(Math::Vec3(0, 0, 1)); }
        [[nodiscard]] Math::Vec3 right() const noexcept { return _orientation.rotate(Math::Vec3(1, 0, 0)); }
        [[nodiscard]] Math::Vec3 up() const noexcept { return _orientation.rotate(Math::Vec3(0, 1, 0)); }

        [[nodiscard]] bool tryView(Math::Mat4& out) const noexcept;
        [[nodiscard]] bool tryInverseView(Math::Mat4& out) const noexcept;
        [[nodiscard]] bool tryProjection(Math::Mat4& out) const noexcept;
        [[nodiscard]] bool tryInverseProjection(Math::Mat4& out) const noexcept;
        [[nodiscard]] bool tryViewProjection(Math::Mat4& out) const noexcept;
        [[nodiscard]] bool tryInverseViewProjection(Math::Mat4& out) const noexcept;
        [[nodiscard]] bool tryFrustum(Math::Frustum& out) const noexcept;
        [[nodiscard]] bool tryProject(const Math::Vec3& point, const Math::Viewport& viewport, Math::Vec3& out) const noexcept;
        [[nodiscard]] bool tryUnproject(const Math::Vec3& point, const Math::Viewport& viewport, Math::Vec3& out) const noexcept;
        [[nodiscard]] bool tryRay(const Math::Vec2& screen, const Math::Viewport& viewport, Math::Ray& out) const noexcept;

    private:
        friend struct Testing::CameraAccess;
        [[nodiscard]] bool updatePose() const noexcept;
        [[nodiscard]] bool updateCombined() const noexcept;
        Math::Vec3 _position{};
        Math::Quat _orientation{};
        CameraProjection _projection{};
        // Explicit padding maintains the alignment of cached matrices.
        std::byte _projectionPadding[8]{};
        mutable Math::Mat4 _view, _inverseView, _projectionMatrix, _inverseProjection, _combined, _inverseCombined;
        mutable Math::Frustum _frustum;
        mutable bool _poseDirty = true;
        mutable bool _combinedDirty = true;
        mutable bool _frustumDirty = true;
        std::byte _tailPadding[13]{};
    };
}
