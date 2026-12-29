#include "Arcspan/Math.h"
#include "TestSupport.h"

#include <limits>
#include <random>

using namespace Arcspan::Math;

MATH_TEST(Viewport_ProjectUnproject)
{
    const Viewport viewport{100, 50, 800, 600, 0.2f, 0.8f};
    const Vec3 center(0, 0, 1);
    Mat4 projection, inverse;
    PerspectiveDesc desc;
    MATH_CHECK(TryPerspective(desc, projection) && projection.tryInverse(inverse));
    Vec3 screen;
    MATH_CHECK(TryProject(center, projection, viewport, screen));
    MATH_CHECK(std::abs(screen.x() - 500) < 1e-5f && std::abs(screen.y() - 350) < 1e-5f);
    Vec3 result = screen;
    MATH_CHECK(TryUnproject(result, inverse, viewport, result));
    MATH_CHECK(result.isEqual(center, 1e-5f));
    MATH_CHECK(TryProject(Vec3(3, 0, 1), projection, viewport, result) && result.x() > 900);
    MATH_CHECK(TryProject(Vec3(0, 0, -1), projection, viewport, result));
    const Vec3 sentinel(3, 4, 5);
    result = sentinel;
    MATH_CHECK(!TryProject(Vec3(), projection, viewport, result) && result.isEqual(sentinel, 0));
    MATH_CHECK(!TryProject(center, projection, Viewport{0, 0, 0, 1, 0, 1}, result) && result.isEqual(sentinel, 0));
    MATH_CHECK(TryPerspectiveInfinite(desc, projection) && projection.tryInverse(inverse));
    MATH_CHECK(!TryUnproject(Vec3(500, 350, viewport.minDepth), inverse, viewport, result));
    MATH_CHECK(result.isEqual(sentinel, 0));
}

MATH_TEST(PlaneRay_Construction)
{
    Plane plane;
    MATH_CHECK(Plane::TryFromPoint(Vec3(0, 2, 0), Vec3(0, 10, 0), plane));
    MATH_CHECK(std::abs(plane.signedDistance(Vec3(0, 5, 0)) - 3.0f) < 1e-6f);
    MATH_CHECK(plane.classify(Vec3(0, 1, 0)) == PlaneSide::Negative);
    MATH_CHECK(plane.classify(Vec3(0, 2, 0)) == PlaneSide::OnPlane);
    PlaneSide side = PlaneSide::Positive;
    float distance = 9.0f;
    MATH_CHECK(!plane.tryClassify(Vec3(std::numeric_limits<float>::infinity(), 0, 0), 0, side));
    MATH_CHECK(side == PlaneSide::Positive);
    MATH_CHECK(!plane.trySignedDistance(Vec3(std::numeric_limits<float>::infinity(), 0, 0), distance));
    MATH_CHECK(distance == 9.0f);
    MATH_CHECK(plane.tryClassify(Vec3(0, 1, 0), 0, side) && side == PlaneSide::Negative);
    const Plane saved = plane;
    MATH_CHECK(!Plane::TryCreate(Vec3(), 1, plane));
    MATH_CHECK(plane.normal.isEqual(saved.normal, 0) && plane.distance == saved.distance);
    Ray ray;
    MATH_CHECK(Ray::TryCreate(Vec3(1, 2, 3), Vec3(0, 0, 5), ray));
    MATH_CHECK(ray.isValid() && ray.direction.isEqual(Vec3(0, 0, 1), 0));
    Vec3 result;
    MATH_CHECK(ray.tryPoint(4, result) && result.isEqual(Vec3(1, 2, 7), 0));
    MATH_CHECK(!Ray::TryCreate(Vec3(), Vec3(), ray));
}

MATH_TEST(Frustum_ClipClassification)
{
    for (const auto mode : {DepthMode::Standard, DepthMode::ReverseZ})
    {
        PerspectiveDesc desc;
        desc.depthMode = mode;
        Mat4 projection;
        MATH_CHECK(TryPerspective(desc, projection));
        Frustum frustum;
        MATH_CHECK(Frustum::TryExtract(projection, mode, false, frustum));
        MATH_CHECK(frustum.hasFarPlane());
        MATH_CHECK(frustum.containsPoint(Vec3(0, 0, 1)));
        MATH_CHECK(!frustum.containsPoint(Vec3(0, 0, -1)));
        MATH_CHECK(!frustum.containsPoint(Vec3(0, 0, 2000)));
        MATH_CHECK(frustum.classifySphere(Vec3(0, 0, 1), 0.01f) == Containment::Inside);
        MATH_CHECK(frustum.classifySphere(Vec3(0, 0, 0.1f), 0.05f) == Containment::Intersecting);
        MATH_CHECK(frustum.classifyAabb(Vec3(-0.1f, -0.1f, 1), Vec3(0.1f, 0.1f, 2)) == Containment::Inside);
        MATH_CHECK(!Frustum::TryExtract(projection, mode, true, frustum));
        MATH_CHECK(frustum.hasFarPlane() && frustum.containsPoint(Vec3(0, 0, 1)));
        Containment classification = Containment::Inside;
        MATH_CHECK(!frustum.tryClassifySphere(Vec3(), -1.0f, classification));
        MATH_CHECK(classification == Containment::Inside);
        MATH_CHECK(!frustum.tryClassifyAabb(Vec3(2, 0, 0), Vec3(1, 1, 1), classification));
        MATH_CHECK(classification == Containment::Inside);
        bool contained = true;
        MATH_CHECK(!frustum.tryContainsPoint(Vec3(std::numeric_limits<float>::infinity(), 0, 0), contained));
        MATH_CHECK(contained);
        MATH_CHECK(TryPerspectiveInfinite(desc, projection));
        MATH_CHECK(Frustum::TryExtract(projection, mode, true, frustum) && !frustum.hasFarPlane());
        MATH_CHECK(frustum.containsPoint(Vec3(0, 0, 1000000)));
    }
}

MATH_TEST(Frustum_RandomizedAgainstClipInequalities)
{
    std::mt19937 random(0x66727573u);
    for (const DepthMode mode : {DepthMode::Standard, DepthMode::ReverseZ})
    {
        PerspectiveDesc desc;
        desc.depthMode = mode;
        Mat4 projection;
        MATH_CHECK(TryPerspective(desc, projection));
        Frustum frustum;
        MATH_CHECK(Frustum::TryExtract(projection, mode, false, frustum));
        for (int i = 0; i < 10000; ++i)
        {
            const auto sample = [&random]() { return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f; };
            const float x = sample() * 200, y = sample() * 200, z = sample() * 300 + 100;
            const Vec4 clip = Vec4(x, y, z, 1) * projection;
            const bool expected = clip.x() >= -clip.w() && clip.x() <= clip.w() &&
                clip.y() >= -clip.w() && clip.y() <= clip.w() &&
                clip.z() >= 0 && clip.z() <= clip.w();
            MATH_CHECK(frustum.containsPoint(Vec3(x, y, z)) == expected);
        }
    }
}

MATH_TEST(Viewport_RandomizedRoundTripAndRays)
{
    std::mt19937 random(0x72617973u);
    const Viewport viewport{80, 40, 1280, 720, 0.1f, 0.9f};
    for (const DepthMode mode : {DepthMode::Standard, DepthMode::ReverseZ})
    {
        PerspectiveDesc desc;
        desc.depthMode = mode;
        Mat4 projection, inverse;
        MATH_CHECK(TryPerspective(desc, projection) && projection.tryInverse(inverse));
        for (int i = 0; i < 10000; ++i)
        {
            const auto sample = [&random]() { return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f; };
            const float x = sample(), y = sample(), z = 5.0f + 2.0f * sample();
            const Vec3 point(x, y, z);
            Vec3 screen, restored;
            MATH_CHECK(TryProject(point, projection, viewport, screen));
            MATH_CHECK(TryUnproject(screen, inverse, viewport, restored));
            MATH_CHECK(restored.isEqual(point, 2e-4f));
            Ray ray;
            MATH_CHECK(TryScreenRay(Vec2(screen.x(), screen.y()), viewport, inverse, Vec3(), false, mode, ray));
            MATH_CHECK(ray.direction.isEqual(point.getNorm(), 2e-4f));
        }
    }
}
