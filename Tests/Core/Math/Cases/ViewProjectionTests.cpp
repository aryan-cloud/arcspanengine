#include "Arcspan/Math.h"
#include "TestSupport.h"

#include <limits>
#include <random>
#include <cstdio>
#include <algorithm>

using namespace Arcspan::Math;

namespace
{
    constexpr float tolerance = 3e-5f;

    Vec3 Project(const Vec3& point, const Mat4& matrix)
    {
        const Vec4 clip = Vec4(point, 1.0f) * matrix;
        return Vec3(clip.x() / clip.w(), clip.y() / clip.w(), clip.z() / clip.w());
    }

    float Sample(std::mt19937& random)
    {
        return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f;
    }
}

MATH_TEST(View_IdentityAndFailures)
{
    Mat4 view(Identity);
    MATH_CHECK(TryLookTo(Vec3(), Vec3(0, 0, 1), Vec3(0, 1, 0), view));
    MATH_CHECK(view.isIdentity(0.0f));
    MATH_CHECK(TryViewFromPose(Vec3(), Quat(), view) && view.isIdentity(0.0f));
    const Mat4 sentinel = Trans(2, 3, 4);
    view = sentinel;
    MATH_CHECK(!TryLookAt(Vec3(1, 2, 3), Vec3(1, 2, 3), Vec3(0, 1, 0), view));
    MATH_CHECK(view.isEqual(sentinel, 0.0f));
    MATH_CHECK(!TryLookTo(Vec3(), Vec3(), Vec3(0, 1, 0), view));
    MATH_CHECK(!TryViewFromPose(Vec3(), Quat(0, 0, 0, 0), view));
    MATH_CHECK(!TryViewFromTransform(Transform(Vec3(), Quat(), Vec3(2, 1, 1)), view));
    MATH_CHECK(!TryLookTo(Vec3(), Vec3(0, 0, 1), Vec3(std::numeric_limits<float>::infinity(), 0, 0), view));
    MATH_CHECK(view.isEqual(sentinel, 0.0f));
    MATH_CHECK(TryLookTo(Vec3(), Vec3(0, 0, 1), Vec3(), view));
    MATH_CHECK(view.isRotation());
    MATH_CHECK(TryLookTo(Vec3(), Vec3(0, 1, 1), Vec3(0, 1, 1), view));
    MATH_CHECK(view.isRotation());
}

MATH_TEST(View_PoseAndLook)
{
    const Vec3 eye(3, -4, 5);
    const Quat orientation(Rot3::XYZ, 0.4f, -0.6f, 0.9f);
    const Vec3 forward = orientation.rotate(Vec3(0, 0, 1));
    const Vec3 up = orientation.rotate(Vec3(0, 1, 0));
    Mat4 view, world, look;
    MATH_CHECK(TryViewFromPose(eye, orientation, view));
    MATH_CHECK(TryCameraWorld(eye, orientation, world));
    MATH_CHECK(TryLookTo(eye, forward, up, look));
    MATH_CHECK(view.isEqual(look, tolerance));
    MATH_CHECK(TryLookAt(eye, eye + forward * 10.0f, up, look));
    MATH_CHECK(view.isEqual(look, tolerance));
    MATH_CHECK((view * world).isIdentity(tolerance));
    MATH_CHECK((world * view).isIdentity(tolerance));
    MATH_CHECK(Vec3(Vec4(eye, 1) * view).isZero(tolerance));
    MATH_CHECK(Vec3(Vec4(eye + forward * 10.0f, 1) * view).isEqual(Vec3(0, 0, 10), tolerance));
    const float max = std::numeric_limits<float>::max();
    MATH_CHECK(TryLookAt(Vec3(-max, 0, 0), Vec3(max, 0, 0), Vec3(0, 1, 0), look));
}

MATH_TEST(View_RandomizedPose)
{
    std::mt19937 random(0x76696577u);
    for (int i = 0; i < 10000; ++i)
    {
        const float x = Sample(random), y = Sample(random), z = Sample(random);
        const Vec3 eye(x * 20, y * 20, z * 20);
        const Quat orientation(Rot3::YZX, x, y, z);
        const Rot independent(Rot3::YZX, x, y, z);
        Mat4 view, world;
        MATH_CHECK(TryViewFromPose(eye, orientation, view));
        MATH_CHECK(TryCameraWorld(eye, orientation, world));
        MATH_CHECK(view.isEqual(Trans(-eye) * independent.getT(), tolerance));
        MATH_CHECK((world * view).isIdentity(tolerance));
        MATH_CHECK(Vec3(Vec4(eye, 1) * view).isZero(tolerance));
    }
}

MATH_TEST(Projection_DepthAndBounds)
{
    for (const auto mode : {DepthMode::Standard, DepthMode::ReverseZ})
    {
        PerspectiveDesc desc;
        desc.depthMode = mode;
        Mat4 matrix, inverse;
        MATH_CHECK(TryPerspective(desc, matrix) && matrix.tryInverse(inverse));
        MATH_CHECK((matrix * inverse).isIdentity(tolerance));
        MATH_CHECK(std::abs(Project(Vec3(0, 0, desc.nearPlane), matrix).z() - (mode == DepthMode::Standard ? 0.0f : 1.0f)) < tolerance);
        MATH_CHECK(std::abs(Project(Vec3(0, 0, desc.farPlane), matrix).z() - (mode == DepthMode::Standard ? 1.0f : 0.0f)) < tolerance);
        MATH_CHECK(TryPerspectiveInfinite(desc, matrix));
        MATH_CHECK(matrix.m10() == (mode == DepthMode::Standard ? 1.0f : 0.0f));
        MATH_CHECK(matrix.m14() == (mode == DepthMode::Standard ? -desc.nearPlane : desc.nearPlane));
        MATH_CHECK(matrix.tryInverse(inverse));

        const PerspectiveOffCenterDesc off{-2, 4, -1, 3, 2, 10, mode};
        MATH_CHECK(TryPerspectiveOffCenter(off, matrix));
        MATH_CHECK(Project(Vec3(-2, -1, 2), matrix).isEqual(Vec3(-1, -1, mode == DepthMode::Standard ? 0.0f : 1.0f), tolerance));
        MATH_CHECK(Project(Vec3(4, 3, 2), matrix).isEqual(Vec3(1, 1, mode == DepthMode::Standard ? 0.0f : 1.0f), tolerance));
        const OrthographicDesc ortho{-2, 4, -1, 3, -2, 10, mode};
        MATH_CHECK(TryOrthographic(ortho, matrix));
        MATH_CHECK(Project(Vec3(-2, -1, -2), matrix).isEqual(Vec3(-1, -1, mode == DepthMode::Standard ? 0.0f : 1.0f), tolerance));
        MATH_CHECK(Project(Vec3(4, 3, 10), matrix).isEqual(Vec3(1, 1, mode == DepthMode::Standard ? 1.0f : 0.0f), tolerance));
        MATH_CHECK(TryOrthographicCentered(8, 4, -1, 5, mode, matrix));
        MATH_CHECK(Project(Vec3(4, 2, 0), matrix).x() == 1.0f);
    }
}

MATH_TEST(Projection_InvalidAndRandomizedDepth)
{
    Mat4 matrix = Trans(2, 3, 4);
    const Mat4 sentinel = matrix;
    PerspectiveDesc desc;
    desc.nearPlane = 0;
    MATH_CHECK(!TryPerspective(desc, matrix));
    MATH_CHECK(matrix.isEqual(sentinel, 0.0f));
    MATH_CHECK(!TryOrthographic({0, 0, 0, 1, 1, 2, DepthMode::Standard}, matrix));
    MATH_CHECK(matrix.isEqual(sentinel, 0.0f));
    std::mt19937 random(0x64657074u);
    double maxError = 0.0;
    for (int i = 0; i < 10000; ++i)
    {
        desc.verticalFov = 0.2f + (Sample(random) + 1.0f);
        desc.aspectRatio = 0.3f + (Sample(random) + 1.0f);
        desc.nearPlane = 0.02f + (Sample(random) + 1.0f);
        desc.farPlane = desc.nearPlane + 10.0f + (Sample(random) + 1.0f) * 100.0f;
        desc.depthMode = i % 2 ? DepthMode::ReverseZ : DepthMode::Standard;
        MATH_CHECK(TryPerspective(desc, matrix));
        const double z = desc.nearPlane + 0.37 * (desc.farPlane - desc.nearPlane);
        const double expected = desc.depthMode == DepthMode::Standard
            ? static_cast<double>(desc.farPlane) / (desc.farPlane - desc.nearPlane) * (1.0 - desc.nearPlane / z)
            : static_cast<double>(desc.nearPlane) / (desc.farPlane - desc.nearPlane) * (desc.farPlane / z - 1.0);
        const double error = std::abs(Project(Vec3(0, 0, static_cast<float>(z)), matrix).z() - expected);
        maxError = std::max(maxError, error);
        MATH_CHECK(error < tolerance);
    }
    std::printf("Projection random maximum absolute depth error: %.9g\n", maxError);
}

MATH_TEST(Projection_ExtremeParameters)
{
    PerspectiveDesc desc;
    desc.depthMode = DepthMode::ReverseZ;
    desc.nearPlane = 1e-20f;
    desc.farPlane = 1e20f;
    desc.aspectRatio = 1e20f;
    Mat4 matrix, inverse;
    MATH_CHECK(TryPerspective(desc, matrix));
    MATH_CHECK(matrix.tryInverse(inverse));
    MATH_CHECK(std::abs(Project(Vec3(0, 0, desc.nearPlane), matrix).z() - 1.0f) < tolerance);
    MATH_CHECK(std::abs(Project(Vec3(0, 0, desc.farPlane), matrix).z()) < tolerance);
    desc.depthMode = DepthMode::Standard;
    const Mat4 previous = matrix;
    MATH_CHECK(!TryPerspective(desc, matrix));
    MATH_CHECK(matrix.isEqual(previous, 0.0f));
    desc.farPlane = std::numeric_limits<float>::infinity();
    MATH_CHECK(TryPerspectiveInfinite(desc, matrix));
    MATH_CHECK(matrix.m10() == 1.0f && matrix.m14() == -desc.nearPlane);
    desc.verticalFov = 0.0f;
    MATH_CHECK(!TryPerspectiveInfinite(desc, matrix));
    desc.verticalFov = MATH_PI;
    MATH_CHECK(!TryPerspectiveInfinite(desc, matrix));
    desc.verticalFov = std::numeric_limits<float>::quiet_NaN();
    MATH_CHECK(!TryPerspectiveInfinite(desc, matrix));
}
