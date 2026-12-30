#include "Arcspan/Scene/Camera.h"
#include "Arcspan/Math.h"
#include "TestSupport.h"

#include <limits>
#include <random>
#include <cstdio>
#include <algorithm>
#include <type_traits>

using namespace Arcspan::Math;
using namespace Arcspan::Scene;

static_assert(sizeof(Viewport) == 24 && alignof(Viewport) == alignof(float));
static_assert(sizeof(Plane) == 32 && alignof(Plane) == 16);
static_assert(sizeof(Ray) == 32 && alignof(Ray) == 16);
static_assert(sizeof(Frustum) == 208 && alignof(Frustum) == 16);

namespace Arcspan::Scene::Testing
{
    struct CameraAccess
    {
        static bool poseDirty(const Camera& c) { return c._poseDirty; }
        static bool combinedDirty(const Camera& c) { return c._combinedDirty; }
        static bool frustumDirty(const Camera& c) { return c._frustumDirty; }
    };
}

MATH_TEST(Camera_DefaultAndProjectionUpdates)
{
    std::printf("Camera layout: %zu bytes, alignment %zu\n", sizeof(Camera), alignof(Camera));
    Camera camera;
    MATH_CHECK(camera.position().isZero(0));
    MATH_CHECK(camera.forward().isEqual(Vec3(0, 0, 1), 0));
    MATH_CHECK(camera.projection().depthMode == DepthMode::ReverseZ);
    Mat4 view, projection, inverse, combined;
    MATH_CHECK(camera.tryView(view) && view.isIdentity(0));
    MATH_CHECK(!camera.setRigidPose(Transform(Vec3(), Quat(), Vec3(2, 1, 1))));
    MATH_CHECK(camera.setRigidPose(Transform(Identity)));
    MATH_CHECK(camera.tryProjection(projection) && camera.tryInverseProjection(inverse));
    MATH_CHECK((projection * inverse).isIdentity(3e-5f));
    MATH_CHECK(camera.tryViewProjection(combined) && combined.isEqual(projection, 0));
    const Mat4 oldProjection = projection;
    CameraProjection bad = camera.projection();
    bad.nearPlane = 0;
    MATH_CHECK(!camera.setProjection(bad));
    MATH_CHECK(camera.tryProjection(projection) && projection.isEqual(oldProjection, 0));
    MATH_CHECK(camera.setDepthMode(DepthMode::Standard));
    MATH_CHECK(camera.setAspectRatio(2));
    MATH_CHECK(camera.tryView(view) && view.isIdentity(0));
}

MATH_TEST(Camera_LookRaysAndHierarchy)
{
    Camera camera;
    MATH_CHECK(camera.setPosition(Vec3(0, 2, -5)));
    MATH_CHECK(camera.lookAt(Vec3(0, 0, 0)));
    MATH_CHECK(camera.forward().isEqual(Vec3(0, -2, 5).getNorm(), 3e-5f));
    const Viewport viewport{20, 30, 800, 600, 0, 1};
    Ray ray;
    MATH_CHECK(camera.tryRay(Vec2(420, 330), viewport, ray));
    MATH_CHECK(ray.origin.isEqual(camera.position(), 0));
    MATH_CHECK(ray.direction.isEqual(camera.forward(), 3e-5f));
    Vec3 screen, world;
    const Vec3 point = camera.position() + camera.forward() * 5;
    MATH_CHECK(camera.tryProject(point, viewport, screen));
    MATH_CHECK(camera.tryUnproject(screen, viewport, world));
    MATH_CHECK(world.isEqual(point, 3e-4f));

    TransformHierarchy hierarchy;
    const auto parent = hierarchy.create(Transform(Vec3(2, 3, 4), Quat(Rot1::Y, 0.5f), Vec3(1, 1, 1)));
    const auto child = hierarchy.create(Transform(Vec3(1, 0, 0)), parent);
    MATH_CHECK(camera.trySyncFromHierarchy(hierarchy, child));
    Mat4 cachedWorld;
    MATH_CHECK(hierarchy.tryGetWorldMatrix(child, cachedWorld));
    MATH_CHECK(camera.position().isEqual(Vec3(cachedWorld.get(Row4::i3)), 0));
    const Vec3 old = camera.position();
    MATH_CHECK(hierarchy.setLocalScale(parent, Vec3(2, 2, 2)));
    MATH_CHECK(!camera.trySyncFromHierarchy(hierarchy, child));
    MATH_CHECK(camera.position().isEqual(old, 0));
    MATH_CHECK(hierarchy.destroySubtree(child));
    MATH_CHECK(!camera.trySyncFromHierarchy(hierarchy, child));
}

MATH_TEST(Camera_OrthographicAndInfinite)
{
    Camera camera;
    CameraProjection config;
    config.type = ProjectionType::PerspectiveInfinite;
    MATH_CHECK(camera.setProjection(config));
    const Viewport viewport{0, 0, 640, 480, 0, 1};
    Ray ray;
    MATH_CHECK(camera.tryRay(Vec2(320, 240), viewport, ray));
    MATH_CHECK(ray.direction.isEqual(Vec3(0, 0, 1), 1e-5f));
    const Viewport narrowDepth{0, 0, 640, 480, 0.5f, std::nextafter(0.5f, 1.0f)};
    MATH_CHECK(camera.tryRay(Vec2(320, 240), narrowDepth, ray));
    MATH_CHECK(ray.direction.isEqual(Vec3(0, 0, 1), 1e-5f));
    Frustum frustum;
    MATH_CHECK(camera.tryFrustum(frustum) && !frustum.hasFarPlane());
    config.type = ProjectionType::Orthographic;
    config.left = -4; config.right = 4; config.bottom = -3; config.top = 3;
    MATH_CHECK(camera.setProjection(config));
    MATH_CHECK(camera.setAspectRatio(2.0f));
    MATH_CHECK(std::abs(camera.projection().right - 6.0f) < 1e-6f);
    Ray a, b;
    MATH_CHECK(camera.tryRay(Vec2(0, 0), viewport, a));
    MATH_CHECK(camera.tryRay(Vec2(640, 480), viewport, b));
    MATH_CHECK(a.direction.isEqual(b.direction, 1e-5f));
    MATH_CHECK(!a.origin.isEqual(b.origin, 0));
}

MATH_TEST(Camera_LargePositionCenterRay)
{
    Camera camera;
    MATH_CHECK(camera.setPosition(Vec3(100000000, -100000000, 100000000)));
    const Viewport viewport{0, 0, 640, 480, 0, 1};
    Ray ray;
    MATH_CHECK(camera.tryRay(Vec2(320, 240), viewport, ray));
    MATH_CHECK(ray.origin.isEqual(camera.position(), 0));
    MATH_CHECK(ray.direction.isEqual(Vec3(0, 0, 1), 1e-5f));
}

MATH_TEST(Camera_RandomizedViewProjection)
{
    std::mt19937 random(0x63616d65u);
    const Viewport viewport{10, 20, 1920, 1080, 0, 1};
    float maxError = 0.0f;
    for (int i = 0; i < 10000; ++i)
    {
        const auto sample = [&random]() { return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f; };
        const float x = sample(), y = sample(), z = sample();
        Camera camera;
        const Vec3 position(x * 5, y * 5, z * 5);
        const Quat rotation(Rot3::XYZ, x, y, z);
        MATH_CHECK(camera.setPose(position, rotation));
        const Vec3 point = position + rotation.rotate(Vec3(x, y, 5));
        Vec3 screen, restored;
        MATH_CHECK(camera.tryProject(point, viewport, screen));
        MATH_CHECK(camera.tryUnproject(screen, viewport, restored));
        maxError = std::max({maxError, std::abs(restored.x() - point.x()),
            std::abs(restored.y() - point.y()), std::abs(restored.z() - point.z())});
        MATH_CHECK(restored.isEqual(point, 2e-4f));
        Ray ray;
        MATH_CHECK(camera.tryRay(Vec2(screen.x(), screen.y()), viewport, ray));
        MATH_CHECK(ray.direction.isEqual((point - position).getNorm(), 2e-4f));
    }
    std::printf("Camera random round-trip maximum absolute component error: %.9g\n", maxError);
}

MATH_TEST(Camera_CacheAndFailurePreservation)
{
    using Access = Arcspan::Scene::Testing::CameraAccess;
    Camera camera;
    Mat4 matrix;
    Frustum frustum;
    MATH_CHECK(camera.tryViewProjection(matrix) && camera.tryFrustum(frustum));
    MATH_CHECK(!Access::poseDirty(camera) && !Access::combinedDirty(camera) && !Access::frustumDirty(camera));

    // The physical far boundary can change even if the rounded matrices do not.
    MATH_CHECK(camera.setDepthMode(DepthMode::Standard));
    MATH_CHECK(camera.tryViewProjection(matrix) && camera.tryFrustum(frustum));
    CameraProjection nearby = camera.projection();
    nearby.farPlane = std::nextafter(nearby.farPlane, std::numeric_limits<float>::infinity());
    MATH_CHECK(camera.setProjection(nearby));
    MATH_CHECK(!Access::combinedDirty(camera) && Access::frustumDirty(camera));
    MATH_CHECK(camera.tryFrustum(frustum) && !Access::frustumDirty(camera));
    MATH_CHECK(camera.setPosition(Vec3(1, 2, 3)));
    Vec3 screen;
    MATH_CHECK(camera.tryProject(Vec3(1, 2, 4), Viewport{}, screen));
    MATH_CHECK(!Access::poseDirty(camera) && Access::combinedDirty(camera));
    MATH_CHECK(camera.tryFrustum(frustum) && !Access::frustumDirty(camera) && Access::combinedDirty(camera));
    MATH_CHECK(camera.setPosition(Vec3()) && camera.tryViewProjection(matrix) && camera.tryFrustum(frustum));
    MATH_CHECK(camera.setPosition(Vec3()) && !Access::poseDirty(camera));
    MATH_CHECK(camera.setAspectRatio(2.0f));
    MATH_CHECK(!Access::poseDirty(camera) && Access::combinedDirty(camera) && Access::frustumDirty(camera));
    MATH_CHECK(camera.tryViewProjection(matrix) && camera.tryFrustum(frustum));
    MATH_CHECK(camera.setPosition(Vec3(1, 2, 3)) && Access::poseDirty(camera));
    MATH_CHECK(camera.tryView(matrix) && !Access::poseDirty(camera) && Access::combinedDirty(camera));
    MATH_CHECK(camera.setOrientation(Quat(Rot3::XYZ, 0.31f, 0.47f, 1.31f)));
    MATH_CHECK(camera.tryViewProjection(matrix) && camera.tryFrustum(frustum));
    MATH_CHECK(camera.setPosition(camera.position()) && camera.setOrientation(camera.orientation()));
    MATH_CHECK(!Access::poseDirty(camera) && !Access::combinedDirty(camera) && !Access::frustumDirty(camera));
    const Vec3 old = camera.position();
    MATH_CHECK(!camera.setPosition(Vec3(std::numeric_limits<float>::infinity(), 0, 0)));
    MATH_CHECK(camera.position().isEqual(old, 0.0f));
    MATH_CHECK(!camera.setOrientation(Quat(0, 0, 0, 0)));
    MATH_CHECK(camera.position().isEqual(old, 0.0f));
}

MATH_TEST(Camera_RandomizedHierarchySynchronization)
{
    std::mt19937 random(0x68796361u);
    TransformHierarchy hierarchy;
    const auto parent = hierarchy.create();
    const auto child = hierarchy.create(Transform(Vec3(0, 0, 1)), parent);
    Camera camera;
    for (int i = 0; i < 10000; ++i)
    {
        const auto sample = [&random]() { return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f; };
        const float x = sample(), y = sample(), z = sample();
        const Transform pose(Vec3(x * 10, y * 10, z * 10), Quat(Rot3::XYZ, x, y, z), Vec3(1, 1, 1));
        MATH_CHECK(hierarchy.setLocalTransform(parent, pose));
        MATH_CHECK(camera.trySyncFromHierarchy(hierarchy, child));
        const Vec3 expectedPosition = pose.transformPoint(Vec3(0, 0, 1));
        MATH_CHECK(camera.position().isEqual(expectedPosition, 2e-5f));
        MATH_CHECK(camera.orientation().isSameRotation(pose.rotation, 2e-5f));
    }
}

MATH_TEST(Camera_PhysicalSideCacheInvalidation)
{
    using Access = Arcspan::Scene::Testing::CameraAccess;
    Camera camera;
    CameraProjection p;
    p.type = ProjectionType::Orthographic;
    p.left = -1;
    p.right = 10000;
    Mat4 original, updated;
    Frustum frustum;
    MATH_CHECK(camera.setProjection(p) && camera.tryProjection(original));
    MATH_CHECK(camera.tryViewProjection(updated) && camera.tryFrustum(frustum));
    p.left = std::nextafter(p.left, -2.0f);
    MATH_CHECK(camera.setProjection(p) && camera.tryProjection(updated) && updated.isEqual(original, 0));
    MATH_CHECK(!Access::combinedDirty(camera) && Access::frustumDirty(camera));
    MATH_CHECK(camera.tryFrustum(frustum) && !Access::frustumDirty(camera));
}

MATH_TEST(Camera_RigidHierarchyFailuresAndCopy)
{
    Camera camera;
    MATH_CHECK(camera.setPosition(Vec3(1, 2, 3)));
    Mat4 before;
    MATH_CHECK(camera.tryViewProjection(before));
    Camera copy = camera;
    MATH_CHECK(copy.setPosition(Vec3(4, 5, 6)));
    MATH_CHECK(camera.position().isEqual(Vec3(1, 2, 3), 0));

    TransformHierarchy hierarchy, foreign;
    const auto foreignNode = foreign.create();
    const auto reflected = hierarchy.create(Transform(Vec3(), Quat(), Vec3(-1, 1, 1)));
    const auto scaled = hierarchy.create(Transform(Vec3(), Quat(), Vec3(2, 1, 1)));
    const auto sheared = hierarchy.create(Transform(Vec3(), Quat(Rot1::Z, MATH_PI4), Vec3(1, 1, 1)), scaled);
    const auto singular = hierarchy.create(Transform(Vec3(), Quat(), Vec3(0, 1, 1)));
    const auto stale = hierarchy.create();
    MATH_CHECK(hierarchy.destroySubtree(stale));
    for (const auto handle : {TransformHandle{}, foreignNode, reflected, scaled, sheared, singular, stale})
    {
        MATH_CHECK(!camera.trySyncFromHierarchy(hierarchy, handle));
        MATH_CHECK(camera.position().isEqual(Vec3(1, 2, 3), 0));
        Mat4 after;
        MATH_CHECK(camera.tryViewProjection(after) && after.isEqual(before, 0));
    }
}
