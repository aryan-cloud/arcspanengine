#include "Arcspan/Math.h"
#include "TestSupport.h"

#include <limits>

using namespace Arcspan::Math;

MATH_TEST(ScreenRayPrecision_PoseAtLargeTranslations)
{
    const Viewport viewport{20, 30, 1920, 1080, 0.5f, std::nextafter(0.5f, 1.0f)};
    const Vec2 center(980, 570), corner(1940, 30);
    for (const auto mode : {DepthMode::Standard, DepthMode::ReverseZ})
    {
        Mat4 projection, inverse, pose;
        const PerspectiveDesc desc{1.1f, 1.7f, 0.25f, 1000, mode};
        MATH_CHECK(TryPerspectiveInfinite(desc, projection) && projection.tryInverse(inverse));
        for (const Vec3& eye : {Vec3(), Vec3(1000000, 0, 0), Vec3(0, 0, 10000000), Vec3(1e8f, -1e8f, 1e8f)})
        {
            MATH_CHECK(TryCameraWorld(eye, Quat(), pose));
            Ray ray, edge;
            MATH_CHECK(TryScreenRayFromPose(center, viewport, inverse, pose, false, mode, ray));
            MATH_CHECK(ray.origin.isEqual(eye, 0) && ray.direction.isEqual(Vec3(0, 0, 1), 0));
            MATH_CHECK(TryScreenRayFromPose(corner, viewport, inverse, pose, false, mode, edge));
            const double tangent = std::tan(static_cast<double>(desc.verticalFov) / 2);
            const Vec3 expected(static_cast<float>(tangent * desc.aspectRatio), static_cast<float>(tangent), 1);
            MATH_CHECK(edge.direction.isEqual(expected.getNorm(), 2e-7f));
        }

        const Vec3 eye(10000000, -10000000, 10000000);
        MATH_CHECK(TryCameraWorld(eye, Quat(0, 0, 1, 0), pose));
        MATH_CHECK(TryOrthographic({-8, 16, -12, 4, -1, 31, mode}, projection) && projection.tryInverse(inverse));
        Ray a, b;
        MATH_CHECK(TryScreenRayFromPose(center, viewport, inverse, pose, true, mode, a));
        MATH_CHECK(TryScreenRayFromPose(corner, viewport, inverse, pose, true, mode, b));
        MATH_CHECK(a.origin.isEqual(eye + Vec3(-4, 4, -1), 0));
        MATH_CHECK(b.origin.isEqual(eye + Vec3(-16, -4, -1), 0));
        MATH_CHECK(a.direction.isEqual(Vec3(0, 0, 1), 0) && a.direction.isEqual(b.direction, 0));

        const Ray saved = a;
        const Vec2 invalid(std::numeric_limits<float>::infinity(), 0);
        MATH_CHECK(!TryScreenRayFromPose(invalid, viewport, inverse, pose, true, mode, a));
        MATH_CHECK(!TryScreenRayFromPose(center, viewport, inverse, pose, true, static_cast<DepthMode>(-1), a));
        MATH_CHECK(!TryScreenRayFromPose(center, viewport, inverse, pose, false, mode, a));
        MATH_CHECK(!TryScreenRayFromPose(center, viewport, Mat4(), pose, true, mode, a));
        MATH_CHECK(!TryScreenRayFromPose(center, viewport, inverse, Mat4(), true, mode, a));
        MATH_CHECK(a.origin.isEqual(saved.origin, 0) && a.direction.isEqual(saved.direction, 0));
    }
}

MATH_TEST(FrustumPrecision_CheckedCameraConstruction)
{
    Mat4 projection, pose;
    MATH_CHECK(TryOrthographicCentered(4, 4, -1, 20, DepthMode::ReverseZ, projection));
    MATH_CHECK(TryCameraWorld(Vec3(10, 20, 30), Quat(), pose));
    Frustum frustum;
    MATH_CHECK(Frustum::TryFromCamera(projection, pose, -1, 20, DepthMode::ReverseZ, false, frustum));
    MATH_CHECK(frustum.containsPoint(Vec3(10, 20, 29)) && !frustum.containsPoint(Vec3(10, 20, 28)));
    MATH_CHECK(!Frustum::TryFromCamera(projection, pose, 1, -1, DepthMode::ReverseZ, false, frustum));
    MATH_CHECK(!Frustum::TryFromCamera(projection, pose, -1, 20, DepthMode::ReverseZ, true, frustum));
    MATH_CHECK(!Frustum::TryFromCamera(Mat4(), pose, -1, 20, DepthMode::ReverseZ, false, frustum));
    MATH_CHECK(frustum.containsPoint(Vec3(10, 20, 29)) && frustum.hasFarPlane());

    const PerspectiveDesc shallow{1.0f, 1.0f, 0.1f, 1000000, DepthMode::Standard};
    MATH_CHECK(TryPerspective(shallow, projection));
    MATH_CHECK(projection.m10() == std::nextafter(1.0f, 2.0f));
    MATH_CHECK(TryCameraWorld(Vec3(), Quat(), pose));
    MATH_CHECK(Frustum::TryFromCamera(projection, pose, shallow.nearPlane, shallow.farPlane,
        shallow.depthMode, false, frustum));
    MATH_CHECK(frustum.containsPoint(Vec3(0, 0, shallow.farPlane)));
    MATH_CHECK(!frustum.containsPoint(Vec3(0, 0, 4000000)));
}

MATH_TEST(ScreenRayPrecision_PhysicalOrthographicDescriptor)
{
    const float limit = std::numeric_limits<float>::max();
    const Viewport vp{7, 13, 128, 256, 0.5f, std::nextafter(0.5f, 1.0f)};
    Mat4 pose;
    MATH_CHECK(TryCameraWorld(Vec3(), Quat(), pose));
    OrthographicDesc desc{-0.75f * limit, 0.75f * limit, -3, 7, -0.1f, 10000000, DepthMode::ReverseZ};
    Mat4 projection;
    MATH_CHECK(TryOrthographic(desc, projection));
    Ray ray;
    MATH_CHECK(TryScreenRayFromPose(Vec2(7, 13), vp, desc, pose, ray));
    MATH_CHECK(ray.origin.isEqual(Vec3(desc.left, desc.top, desc.nearPlane), 0));
    MATH_CHECK(TryScreenRayFromPose(Vec2(135, 269), vp, desc, pose, ray));
    MATH_CHECK(ray.origin.isEqual(Vec3(desc.right, desc.bottom, desc.nearPlane), 0));
    MATH_CHECK(TryScreenRayFromPose(Vec2(71, 141), vp, desc, pose, ray));
    MATH_CHECK(ray.origin.isEqual(Vec3(0, 2, desc.nearPlane), 0) && ray.direction.isEqual(Vec3(0, 0, 1), 0));
    const Ray saved = ray;
    MATH_CHECK(!TryScreenRayFromPose(Vec2(limit, 141), vp, desc, pose, ray));
    MATH_CHECK(!TryScreenRayFromPose(Vec2(71, 141), vp, desc, Mat4(), ray));
    desc.left = desc.right;
    MATH_CHECK(!TryScreenRayFromPose(Vec2(71, 141), vp, desc, pose, ray));
    MATH_CHECK(ray.origin.isEqual(saved.origin, 0) && ray.direction.isEqual(saved.direction, 0));
}

MATH_TEST(FrustumPrecision_CheckedSideExtents)
{
    const OrthographicDesc desc{-1, 2, -1, 1, 1, 100, DepthMode::Standard};
    Mat4 projection, pose;
    MATH_CHECK(TryOrthographic(desc, projection) && TryCameraWorld(Vec3(1, 0, 0), Quat(), pose));
    Frustum frustum;
    const FrustumSideExtents sides{desc.left, desc.right, desc.bottom, desc.top};
    MATH_CHECK(Frustum::TryFromCamera(projection, pose, desc.nearPlane, desc.farPlane, desc.depthMode, false, sides, frustum));
    const float distance = frustum.plane(FrustumPlane::Left).distance;
    MATH_CHECK(!Frustum::TryFromCamera(projection, pose, 1, 100, DepthMode::Standard, false,
        {2, -1, -1, 1}, frustum));
    MATH_CHECK(!Frustum::TryFromCamera(projection, pose, 1, 100, DepthMode::Standard, false,
        {-1, 2, -1, std::numeric_limits<double>::infinity()}, frustum));
    MATH_CHECK(frustum.plane(FrustumPlane::Left).distance == distance);
    MATH_CHECK(frustum.containsPoint(Vec3(0, 0, 2)) && !frustum.containsPoint(Vec3(-0.01f, 0, 2)));
}
