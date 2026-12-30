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
