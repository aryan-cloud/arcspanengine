#include "Arcspan/Math.h"
#include "Arcspan/Scene/Camera.h"
#include "TestSupport.h"

#include <algorithm>
#include <cstdio>
#include <limits>
#include <random>

using namespace Arcspan::Math;
using namespace Arcspan::Scene;

namespace
{
    constexpr Viewport viewport{0, 0, 1920, 1080, 0, 1};
}

MATH_TEST(CameraPrecision_TranslatedCenter)
{
    Camera camera;
    for (float x : {0.0f, 1000.0f, 10000.0f, 100000.0f, 1000000.0f})
    {
        Vec3 screen;
        MATH_CHECK(camera.setPosition(Vec3(x, 0, 0)));
        MATH_CHECK(camera.tryProject(Vec3(x, 0, 0.125f), viewport, screen));
        std::printf("Eye X %.0f, screen X %.6f\n", x, screen.x());
        MATH_CHECK(screen.x() == 960.0f && screen.y() == 540.0f);
    }
}

MATH_TEST(CameraPrecision_PerspectiveEye)
{
    Camera camera;
    MATH_CHECK(camera.setPosition(Vec3(1, 2, -5)));
    MATH_CHECK(camera.lookAt(Vec3()));
    const Vec3 sentinel(7, 8, 9);
    Vec3 screen = sentinel;
    MATH_CHECK(!camera.tryProject(camera.position(), viewport, screen));
    MATH_CHECK(screen.isEqual(sentinel, 0));
    CameraProjection config = camera.projection();
    config.type = ProjectionType::Orthographic;
    MATH_CHECK(camera.setProjection(config));
    MATH_CHECK(camera.tryProject(camera.position(), viewport, screen));
    MATH_CHECK(screen.x() == 960 && screen.y() == 540);
}

MATH_TEST(CameraPrecision_PhysicalDepthBoundaries)
{
    Camera camera;
    CameraProjection config;
    config.depthMode = DepthMode::Standard;
    config.nearPlane = 0.1f;
    config.farPlane = 1000.0f;
    MATH_CHECK(camera.setProjection(config));
    Frustum frustum;
    MATH_CHECK(camera.tryFrustum(frustum));
    std::printf("Standard perspective far offset %.9f\n", frustum.plane(FrustumPlane::Far).distance);
    const Vec3 point(0, 0, 999.97f);
    Mat4 matrix;
    MATH_CHECK(camera.tryViewProjection(matrix));
    const Vec4 clip = Vec4(point, 1) * matrix;
    MATH_CHECK(clip.z() <= clip.w());
    MATH_CHECK(frustum.containsPoint(point));
    MATH_CHECK(frustum.classifySphere(point, 0.01f) != Containment::Outside);
    MATH_CHECK(frustum.classifyAabb(Vec3(-0.01f, -0.01f, 999.96f),
        Vec3(0.01f, 0.01f, 999.98f)) != Containment::Outside);

    config.type = ProjectionType::Orthographic;
    config.depthMode = DepthMode::ReverseZ;
    MATH_CHECK(camera.setProjection(config) && camera.tryFrustum(frustum));
    std::printf("Reverse-Z orthographic near offset %.9f\n", -frustum.plane(FrustumPlane::Near).distance);
    MATH_CHECK(frustum.containsPoint(Vec3(0, 0, config.nearPlane)));
}

MATH_TEST(CameraPrecision_MatrixRayLargeDepth)
{
    Camera camera;
    Mat4 inverse;
    Ray ray;
    MATH_CHECK(camera.setPosition(Vec3(1000000, 0, 0)) && camera.tryInverseViewProjection(inverse));
    const Vec2 center(960, 540);
    MATH_CHECK(TryScreenRay(center, viewport, inverse, camera.position(), false, DepthMode::ReverseZ, ray));
    std::printf("Matrix ray at X=1e6 (%.6f, %.6f, %.6f)\n", ray.direction.x(), ray.direction.y(), ray.direction.z());
    MATH_CHECK(camera.tryRay(center, viewport, ray) && ray.direction.isEqual(Vec3(0, 0, 1), 0));

    MATH_CHECK(camera.setPosition(Vec3(0, 0, 10000000)) && camera.tryInverseViewProjection(inverse));
    MATH_CHECK(TryScreenRay(center, viewport, inverse, camera.position(), false, DepthMode::ReverseZ, ray));
    MATH_CHECK(ray.direction.isEqual(Vec3(0, 0, 1), 0));
}


namespace
{
    struct D3
    {
        double x, y, z;
        D3 operator+(D3 b) const { return {x + b.x, y + b.y, z + b.z}; }
        D3 operator-(D3 b) const { return {x - b.x, y - b.y, z - b.z}; }
        D3 operator*(double s) const { return {x * s, y * s, z * s}; }
        double dot(D3 b) const { return x * b.x + y * b.y + z * b.z; }
        D3 cross(D3 b) const { return {y*b.z - z*b.y, z*b.x - x*b.z, x*b.y - y*b.x}; }
        double length() const { return std::sqrt(dot(*this)); }
    };

    D3 Widen(const Vec3& v) { return {v.x(), v.y(), v.z()}; }
    Vec3 Narrow(D3 v) { return Vec3(static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)); }

    // Reference uses quaternion products in double, independent of the cached rotation matrix.
    D3 Rotate(D3 v, const Quat& q, bool inverse = false)
    {
        const D3 u{q.x(), q.y(), q.z()};
        const double w = inverse ? -static_cast<double>(q.w()) : q.w();
        return v + (u.cross(v) * w + u.cross(u.cross(v))) * (2.0 / (u.dot(u) + w*w));
    }

    CameraProjection Config(int i)
    {
        constexpr ProjectionType types[] = {ProjectionType::Perspective, ProjectionType::PerspectiveInfinite,
            ProjectionType::PerspectiveOffCenter, ProjectionType::PerspectiveOffCenterInfinite, ProjectionType::Orthographic};
        CameraProjection p;
        p.type = types[i % 5];
        p.depthMode = (i / 5) % 2 ? DepthMode::Standard : DepthMode::ReverseZ;
        p.nearPlane = p.type == ProjectionType::Orthographic ? -1.0f : 0.75f;
        p.farPlane = 150.0f;
        p.left = -0.8f; p.right = 1.6f;
        p.bottom = -0.9f; p.top = 1.2f;
        return p;
    }

    bool Infinite(ProjectionType type)
    {
        return type == ProjectionType::PerspectiveInfinite || type == ProjectionType::PerspectiveOffCenterInfinite;
    }

    struct ViewRectangle { double left, right, bottom, top; };

    ViewRectangle Rectangle(const CameraProjection& p)
    {
        if (p.type == ProjectionType::Perspective || p.type == ProjectionType::PerspectiveInfinite)
        {
            const double y = p.nearPlane * std::tan(static_cast<double>(p.verticalFov) / 2);
            const double x = y * p.aspectRatio;
            return {-x, x, -y, y};
        }
        return {p.left, p.right, p.bottom, p.top};
    }

    D3 ProjectReference(D3 local, const CameraProjection& p, const Viewport& vp)
    {
        const bool ortho = p.type == ProjectionType::Orthographic;
        const auto [l, r, b, t] = Rectangle(p);
        const double n = p.nearPlane, f = p.farPlane;
        const double factor = ortho ? 1.0 : n / local.z;
        double depth;
        if (ortho)
            depth = (local.z - n) / (f - n);
        else if (Infinite(p.type))
            depth = 1.0 - n / local.z;
        else
            depth = (1.0 - n / local.z) / (1.0 - n / f);
        if (p.depthMode == DepthMode::ReverseZ)
            depth = 1.0 - depth;
        return {vp.x + vp.width * (local.x * factor - l) / (r - l),
            vp.y + vp.height * (t - local.y * factor) / (t - b),
            vp.minDepth + depth * (static_cast<double>(vp.maxDepth) - vp.minDepth)};
    }

    double Spacing(float value)
    {
        return static_cast<double>(std::nextafter(std::abs(value), std::numeric_limits<float>::infinity())) -
            std::abs(value);
    }

    bool PassesClip(const Vec3& point, const Mat4& matrix)
    {
        const Vec4 c = Vec4(point, 1) * matrix;
        return std::abs(c.x()) <= c.w() && std::abs(c.y()) <= c.w() && c.z() >= 0 && c.z() <= c.w();
    }

    static_assert(sizeof(Camera) == 688 && alignof(Camera) == 16);
}

MATH_TEST(CameraPrecision_ReportedSideBoundary)
{
    Camera camera;
    bool allRetained = true;
    for (DepthMode mode : {DepthMode::Standard, DepthMode::ReverseZ})
    {
        CameraProjection p;
        p.type = ProjectionType::Orthographic;
        p.depthMode = mode;
        p.left = -1; p.right = 2; p.nearPlane = 1; p.farPlane = 100;
        const Vec3 point(0, 0, 2);
        Mat4 projection, viewProjection;
        Frustum frustum, extracted;
        MATH_CHECK(camera.setPosition(Vec3(1, 0, 0)) && camera.setProjection(p));
        MATH_CHECK(camera.tryFrustum(frustum) && camera.tryProjection(projection));
        MATH_CHECK(camera.tryViewProjection(viewProjection) && Frustum::TryExtract(viewProjection, mode, false, extracted));
        MATH_CHECK(PassesClip(Vec3(-1, 0, 2), projection) && extracted.containsPoint(point));
        const bool visible = frustum.containsPoint(point);
        const bool sphere = frustum.classifySphere(Vec3(-0.01f, 0, 2), 0.01f) != Containment::Outside;
        const bool box = frustum.classifyAabb(Vec3(-0.02f, -0.01f, 1.99f), Vec3(0, 0.01f, 2.01f)) != Containment::Outside;
        std::printf("%s left distance %.12g, point/sphere/box %d/%d/%d\n",
            mode == DepthMode::Standard ? "Standard" : "Reverse-Z", frustum.plane(FrustumPlane::Left).signedDistance(point),
            visible, sphere, box);
        allRetained &= visible && sphere && box;
        MATH_CHECK(!frustum.containsPoint(Vec3(-0.001f, 0, 2)));
    }
    MATH_CHECK(allRetained);
}

MATH_TEST(CameraPrecision_OrthographicNearRay)
{
    const Viewport vp{123, 47, 1024, 512, 0.5f, std::nextafter(0.5f, 1.0f)};
    constexpr float farPlanes[] = {100, 1000, 10000, 100000, 1000000, 2000000, 10000000};
    Camera camera;
    bool physicalOrigins = true;
    for (DepthMode mode : {DepthMode::Standard, DepthMode::ReverseZ})
    for (float near : {-100.0f, -1.0f, 0.0f, 0.001f, 0.1f, 1.0f, 10.0f})
    for (float far : farPlanes)
    {
        CameraProjection p;
        p.type = ProjectionType::Orthographic;
        p.depthMode = mode;
        p.left = -8; p.right = 16; p.bottom = -12; p.top = 4;
        p.nearPlane = near; p.farPlane = far;
        MATH_CHECK(camera.setProjection(p) && camera.setPose(Vec3(), Quat()));
        Ray ray;
        MATH_CHECK(camera.tryRay(Vec2(635, 303), vp, ray));
        if (near == 0.1f && mode == DepthMode::ReverseZ)
            std::printf("Reverse-Z far %.0f, near ray Z %.12g\n", far, ray.origin.z());
        physicalOrigins &= ray.origin.isEqual(Vec3(4, -4, near), 0);
        for (const Vec3 eye : {Vec3(7, -19, 0), Vec3(1e8f, -1e8f, 1e8f)})
        {
            const Quat roll(0, 0, 1, 0);
            MATH_CHECK(camera.setPose(eye, roll));
            for (const Vec2 screen : {Vec2(635, 303), Vec2(123, 47), Vec2(1147, 559), Vec2(456, 215), Vec2(-133, 687)})
            {
                const double x = p.left + 24.0 * (static_cast<double>(screen.x()) - vp.x) / vp.width;
                const double y = p.top - 16.0 * (static_cast<double>(screen.y()) - vp.y) / vp.height;
                MATH_CHECK(camera.tryRay(screen, vp, ray) && ray.direction.isEqual(Vec3(0, 0, 1), 0));
                physicalOrigins &= ray.origin.isEqual(Narrow(Widen(eye) + D3{-x, -y, near}), 0);
            }
        }
        const Ray saved = ray;
        MATH_CHECK(!camera.tryRay(Vec2(std::numeric_limits<float>::infinity(), 0), vp, ray));
        MATH_CHECK(!camera.tryRay(Vec2(0, 0), Viewport{0, 0, 0, 1, 0, 1}, ray));
        MATH_CHECK(ray.origin.isEqual(saved.origin, 0) && ray.direction.isEqual(saved.direction, 0));
    }
    MATH_CHECK(physicalOrigins);
}

MATH_TEST(CameraPrecision_AllSidePlanes)
{
    Camera camera;
    constexpr ProjectionType projections[] = {ProjectionType::Orthographic, ProjectionType::PerspectiveOffCenter,
        ProjectionType::PerspectiveOffCenterInfinite};
    // The first rectangle is symmetric. The remaining ones include the reported narrow-to-wide ratios.
    constexpr float horizontal[][2] = {{-2, 2}, {-1, 2}, {-0.1f, 1000}, {-0.01f, 100}, {-0.001f, 10}, {-1, 10000}};
    for (DepthMode mode : {DepthMode::Standard, DepthMode::ReverseZ})
    for (ProjectionType type : projections)
    for (const auto& extent : horizontal)
    for (float roll : {-1.0f, 1.0f})
    for (int side = 0; side < 4; ++side)
    {
        CameraProjection p;
        p.type = type; p.depthMode = mode; p.nearPlane = 1; p.farPlane = 100;
        p.left = extent[0]; p.right = extent[1]; p.bottom = -extent[1]; p.top = -extent[0];
        const bool ortho = type == ProjectionType::Orthographic;
        const bool xSide = side < 2;
        const double inward = side % 2 == 0 ? 1.0 : -1.0;
        const double z = 2;
        const double scale = ortho ? 1.0 : z / p.nearPlane;
        const double edges[] = {p.left, p.right, p.bottom, p.top};
        const double edge = edges[side];
        const double lateral = edge * scale;
        const double x = xSide ? lateral : (p.left + static_cast<double>(p.right)) * 0.5 * scale;
        const double y = xSide ? (p.bottom + static_cast<double>(p.top)) * 0.5 * scale : lateral;
        // Cancel the tested coordinate exactly. Both signs and an exact, non-identity rotation are used.
        const Vec3 eye = Narrow({xSide ? -roll * lateral : 0, xSide ? 0 : -roll * lateral, 0});
        const Quat pose = roll == 1 ? Quat() : Quat(0, 0, 1, 0);
        Frustum frustum;
        Mat4 projection;
        MATH_CHECK(camera.setPose(eye, pose) && camera.setProjection(p));
        MATH_CHECK(camera.tryFrustum(frustum) && frustum.hasFarPlane() == !Infinite(type));
        MATH_CHECK(camera.tryProjection(projection));
        const Vec3 boundary = Narrow(Widen(eye) + D3{roll * x, roll * y, z});
        const D3 axis{xSide ? roll * inward : 0, xSide ? 0 : roll * inward, 0};
        const D3 normal = axis + D3{0, 0, ortho ? 0 : -inward * edge / p.nearPlane};
        const float ulp = std::nextafter(0.0f, 1.0f);
        const Vec3 neighborInside = Narrow(Widen(boundary) + axis * ulp);
        const Vec3 neighborOutside = Narrow(Widen(boundary) - axis * ulp);
        const double step = (extent[1] - static_cast<double>(extent[0])) * scale * 4e-6;
        MATH_CHECK(frustum.containsPoint(boundary) && frustum.containsPoint(neighborInside));
        const auto actualOutside = Rotate(Widen(neighborOutside) - Widen(eye), pose, true);
        if (PassesClip(Narrow(actualOutside), projection))
            MATH_CHECK(frustum.containsPoint(neighborOutside));
        MATH_CHECK(!frustum.containsPoint(Narrow(Widen(boundary) - axis * step)));

        const D3 point = Widen(boundary);
        const Vec3 center = Narrow(point - normal * (0.01 / normal.length()));
        const double separation = (point - Widen(center)).dot(normal) / normal.length();
        const float radius = std::nextafter(static_cast<float>(separation), 1.0f);
        MATH_CHECK(frustum.classifySphere(center, radius) != Containment::Outside);
        const D3 padding = {normal.x < 0 ? 0.01 : -0.01, normal.y < 0 ? 0.01 : -0.01,
            normal.z < 0 ? 0.01 : -0.01};
        const D3 lo{std::min(0.0, padding.x), std::min(0.0, padding.y), std::min(0.0, padding.z)};
        const D3 hi{std::max(0.0, padding.x), std::max(0.0, padding.y), std::max(0.0, padding.z)};
        MATH_CHECK(frustum.classifyAabb(Narrow(point + lo), Narrow(point + hi)) != Containment::Outside);
        const D3 away = axis * (step + 1.0);
        MATH_CHECK(frustum.classifySphere(Narrow(Widen(center) - away), radius) == Containment::Outside);
        MATH_CHECK(frustum.classifyAabb(Narrow(point + lo - away), Narrow(point + hi - away)) == Containment::Outside);
    }
}

MATH_TEST(CameraPrecision_OrthographicUnprojectContract)
{
    Camera camera;
    CameraProjection p;
    p.type = ProjectionType::Orthographic;
    p.nearPlane = 0.1f;
    p.farPlane = 10000000;
    const Viewport vp{100, 200, 640, 480, 0.5f, std::nextafter(0.5f, 1.0f)};
    for (DepthMode mode : {DepthMode::Standard, DepthMode::ReverseZ})
    {
        p.depthMode = mode;
        Mat4 projection;
        MATH_CHECK(camera.setProjection(p) && camera.tryProjection(projection));
        for (double depth : {0.0, 1.0})
        {
            const Vec3 screen(420, 440, depth == 0.0 ? vp.minDepth : vp.maxDepth);
            const float matrixZ = static_cast<float>((depth - projection.m14()) / projection.m10());
            Vec3 unprojected, roundTrip;
            MATH_CHECK(camera.tryUnproject(screen, vp, unprojected) && unprojected.z() == matrixZ);
            MATH_CHECK(camera.tryProject(unprojected, vp, roundTrip) && roundTrip.isEqual(screen, 0));
            const bool near = depth == (mode == DepthMode::Standard ? 0.0 : 1.0);
            if (near)
            {
                Ray ray;
                MATH_CHECK(camera.tryRay(Vec2(screen.x(), screen.y()), vp, ray) && ray.origin.z() == p.nearPlane);
                std::printf("%s orthographic endpoint: unprojected Z %.12g, physical ray Z %.12g\n",
                    mode == DepthMode::Standard ? "Standard" : "Reverse-Z", unprojected.z(), ray.origin.z());
            }
        }
    }
}

MATH_TEST(CameraPrecision_RepresentableOffsetsAndCheckedQueries)
{
    constexpr float magnitudes[] = {0, 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000};
    constexpr Viewport offset{123, 47, 1472, 814, 0.11f, 0.94f};
    constexpr float max = std::numeric_limits<float>::max();
    Camera camera;
    for (DepthMode mode : {DepthMode::Standard, DepthMode::ReverseZ})
    {
        MATH_CHECK(camera.setDepthMode(mode));
        for (float m : magnitudes)
        for (float sign : {-1.0f, 1.0f})
        for (const Vec3& axis : {Vec3(1, 0, 0), Vec3(0, 1, 0), Vec3(0, 0, 1), Vec3(1, -1, 1)})
        {
            const Vec3 eye = axis * (m * sign);
            MATH_CHECK(camera.setPosition(eye));
            const float step = std::max(0.125f, static_cast<float>(Spacing(eye.z())));
            const Vec3 world = eye + Vec3(0, 0, step);
            MATH_CHECK(world.z() > eye.z());
            Vec3 point = world;
            MATH_CHECK(camera.tryProject(point, offset, point));
            MATH_CHECK(point.x() == 859 && point.y() == 454);
            MATH_CHECK(camera.tryUnproject(point, offset, point));
            MATH_CHECK(point.isEqual(world, 4e-6f));
            MATH_CHECK(camera.tryProject(eye - Vec3(0, 0, step), offset, point));
        }
    }

    const Vec3 sentinel(7, 8, 9);
    Vec3 result = sentinel;
    const Viewport invalid{0, 0, 0, 20, 0, 1};
    MATH_CHECK(!camera.tryProject(Vec3(), invalid, result) && result.isEqual(sentinel, 0));
    MATH_CHECK(!camera.tryUnproject(Vec3(), invalid, result) && result.isEqual(sentinel, 0));
    MATH_CHECK(!camera.tryProject(Vec3(std::numeric_limits<float>::infinity(), 0, 0), offset, result));
    MATH_CHECK(!camera.tryUnproject(Vec3(max, max, std::numeric_limits<float>::quiet_NaN()), offset, result));
    MATH_CHECK(!camera.tryUnproject(Vec3(859, 454, std::numeric_limits<float>::infinity()), offset, result));
    MATH_CHECK(result.isEqual(sentinel, 0));

    for (int i : {1, 3, 6, 8})
    {
        const CameraProjection p = Config(i);
        MATH_CHECK(camera.setProjection(p));
        result = Vec3(859, 454, p.depthMode == DepthMode::Standard ? offset.maxDepth : offset.minDepth);
        const Vec3 input = result;
        MATH_CHECK(!camera.tryUnproject(result, offset, result) && result.isEqual(input, 0));
    }
}

MATH_TEST(CameraPrecision_RandomProjectionAndRoundTrips)
{
    constexpr Viewport vp{71, 39, 1920, 1080, 0, 1};
    std::mt19937 random(0x3bb6u);
    std::uniform_real_distribution<float> unit(-1, 1);
    double maxScreen[2]{}, maxWorld[2]{};
    Camera camera;
    for (int i = 0; i < 10000; ++i)
    {
        const int large = i >= 5000;
        const float magnitude = large ? 1e8f : 40.0f;
        const Vec3 eye(unit(random) * magnitude, unit(random) * magnitude, unit(random) * magnitude);
        const Quat rotation(Rot3::XYZ, unit(random), unit(random), unit(random));
        CameraProjection p = Config(i);
        // Keep the orthographic extent meaningful even when world positions have coarse spacing.
        if (p.type == ProjectionType::Orthographic)
        {
            p.left *= 80; p.right *= 80; p.bottom *= 80; p.top *= 80;
        }
        MATH_CHECK(camera.setPose(eye, rotation) && camera.setProjection(p));
        const D3 local{unit(random) * 20.0, unit(random) * 20.0, large ? 75.0 : 27.0};
        const Vec3 world = Narrow(Widen(eye) + Rotate(local, camera.orientation()));
        const D3 relative = Widen(world) - Widen(eye);
        const D3 actualView = Rotate(relative, camera.orientation(), true);
        const D3 expected = ProjectReference(actualView, p, vp);
        Vec3 screen, restored;
        MATH_CHECK(camera.tryProject(world, vp, screen));
        const double pixelError = std::hypot(screen.x() - expected.x, screen.y() - expected.y);
        maxScreen[large] = std::max(maxScreen[large], pixelError);
        MATH_CHECK(pixelError < 0.00035 && std::abs(screen.z() - expected.z) < 2e-7);
        MATH_CHECK(camera.tryUnproject(screen, vp, restored));
        const double worldError = (Widen(restored) - Widen(world)).length();
        maxWorld[large] = std::max(maxWorld[large], worldError);
        const double spacing = std::hypot(Spacing(world.x()), Spacing(world.y()), Spacing(world.z()));
        MATH_CHECK(worldError <= 4e-6 * relative.length() + spacing);
    }
    std::printf("10000 projection and round-trip cases: max pixels %.9g / %.9g, max world %.9g / %.9g (normal / large)\n",
        maxScreen[0], maxScreen[1], maxWorld[0], maxWorld[1]);
}

MATH_TEST(CameraPrecision_FrustumBounds)
{
    Camera camera;
    for (int i = 0; i < 10; ++i)
    for (float farPlane : {10.0f, 100.0f, 1000.0f, 10000.0f, 100000.0f})
    {
        auto p = Config(i);
        p.farPlane = farPlane;
        // Exact 180-degree roll gives a rotated, translated basis with exact boundary inputs.
        const Vec3 eye(100, -50, 0);
        MATH_CHECK(camera.setPose(eye, Quat(0, 0, 1, 0)) && camera.setProjection(p));
        Frustum frustum;
        MATH_CHECK(camera.tryFrustum(frustum) && frustum.hasFarPlane() == !Infinite(p.type));
        const auto [l, r, b, t] = Rectangle(p);
        const double x = -(l + r) * 0.5, y = -(b + t) * 0.5;
        const auto point = [&](double z) {
            const double scale = p.type == ProjectionType::Orthographic ? 1.0 : z / p.nearPlane;
            return Narrow({eye.x() + x * scale, eye.y() + y * scale, z});
        };
        MATH_CHECK(!frustum.containsPoint(point(p.nearPlane - 0.5)));
        MATH_CHECK(frustum.containsPoint(point(p.nearPlane)));
        MATH_CHECK(frustum.containsPoint(point(p.nearPlane + 0.001)));
        MATH_CHECK(frustum.containsPoint(point(farPlane)));
        MATH_CHECK(frustum.containsPoint(point(farPlane * 0.999)));
        MATH_CHECK(frustum.containsPoint(point(2.0 * farPlane)) == Infinite(p.type));
        const double sideScale = p.type == ProjectionType::Orthographic ? 1.0 : 3.0 / p.nearPlane;
        MATH_CHECK(!frustum.containsPoint(Narrow({eye.x() - (2*r - l) * sideScale,
            eye.y() + y * sideScale, 3.0})));
        for (float z : {p.nearPlane, farPlane})
        {
            if (z == farPlane && Infinite(p.type))
                continue;
            const double inward = z == p.nearPlane ? 1.0 : -1.0;
            const float radius = 0.02f;
            const Vec3 center = point(z);
            const Vec3 touching = point(z - inward * radius);
            const Vec3 inside = point(z + inward * 0.4);
            const Vec3 extent(radius, radius, radius);
            MATH_CHECK(frustum.classifySphere(center, radius) != Containment::Outside);
            MATH_CHECK(frustum.classifySphere(touching, radius) != Containment::Outside);
            MATH_CHECK(frustum.classifySphere(inside, radius) == Containment::Inside);
            MATH_CHECK(frustum.classifyAabb(center - extent, center + extent) != Containment::Outside);
            MATH_CHECK(frustum.classifyAabb(touching - extent, touching + extent) != Containment::Outside);
            MATH_CHECK(frustum.classifyAabb(inside - extent, inside + extent) == Containment::Inside);
        }
    }
}

namespace
{
    struct Samples
    {
        std::mt19937 engine;

        double fraction() { return std::ldexp(static_cast<double>(engine()), -32); }
        double between(double low, double high) { return low + fraction() * (high - low); }
        int index(int size) { return static_cast<int>(fraction() * size); }
        float logUniform(double lo, double hi) { return static_cast<float>(std::pow(10.0, between(lo, hi))); }

        Vec3 eye(int group)
        {
            constexpr double magnitudes[] = {0, 10, 10000, 100000000};
            const double m = magnitudes[group];
            const float x = static_cast<float>(between(-m, m));
            const float y = static_cast<float>(between(-m, m));
            const float z = static_cast<float>(between(-m, m));
            return Vec3(x, y, z);
        }

        Quat rotation()
        {
            switch (index(4))
            {
            case 0: return Quat();
            case 1: return Quat(0, 0, 1, 0);
            default:
                const float x = static_cast<float>(between(-3.14159, 3.14159));
                const float y = static_cast<float>(between(-3.14159, 3.14159));
                const float z = static_cast<float>(between(-3.14159, 3.14159));
                return Quat(Rot3::XYZ, x, y, z);
            }
        }

        CameraProjection projection(ProjectionType type)
        {
            CameraProjection p;
            p.type = type;
            p.depthMode = index(2) ? DepthMode::Standard : DepthMode::ReverseZ;
            p.nearPlane = logUniform(-3, 2);
            const bool ortho = type == ProjectionType::Orthographic;
            if (ortho)
                p.nearPlane *= static_cast<float>(index(3) - 1);
            p.farPlane = p.nearPlane + (ortho ? logUniform(0, 7) : p.nearPlane * logUniform(-1, 6.9));
            p.left = -logUniform(-1, 1.5); p.right = logUniform(-1, 1.5);
            p.bottom = -logUniform(-1, 1.5); p.top = logUniform(-1, 1.5);
            const float shiftX = logUniform(-2, 1) * static_cast<float>(index(3) - 1);
            const float shiftY = logUniform(-2, 1) * static_cast<float>(index(3) - 1);
            p.left += shiftX; p.right += shiftX; p.bottom += shiftY; p.top += shiftY;
            p.verticalFov = static_cast<float>(between(0.2, 2.6));
            p.aspectRatio = logUniform(-0.7, 0.7);
            return p;
        }
    };

    constexpr const char* types[] = {"perspective", "infinite", "off-center", "off-center infinite", "ortho"};
    constexpr const char* magnitudes[] = {"zero", "10", "1e4", "1e8"};

    struct FrustumCounts
    {
        unsigned samples = 0, physicalFn = 0, physicalFp = 0, clipFn = 0, clipFp = 0, outsideBoth = 0;
    };
}

MATH_TEST(CameraPrecision_RandomFrustumBoundaries)
{
    Camera camera;
    Samples random{std::mt19937(0x234au)};
    FrustumCounts counts[5][4]{};
    // Sample each side and depth plane, including tight perturbations around the boundary.
    constexpr int sampleCount = 120000;
    for (int i = 0; i < sampleCount; ++i)
    {
        const int type = random.index(5);
        const auto p = random.projection(static_cast<ProjectionType>(type));
        const bool ortho = p.type == ProjectionType::Orthographic;
        const bool infinite = Infinite(p.type);
        const int plane = random.index(infinite ? 5 : 6);
        const int group = random.index(4);
        const Vec3 eye = random.eye(group);
        const Quat orientation = random.rotation();
        MATH_CHECK(camera.setPose(eye, orientation) && camera.setProjection(p));
        Frustum frustum;
        Mat4 projection;
        MATH_CHECK(camera.tryFrustum(frustum) && camera.tryProjection(projection));

        const auto [l, r, b, t] = Rectangle(p);
        const double n = p.nearPlane, f = p.farPlane;
        const double relativeError = random.index(4) == 0 ? 0.0 : random.logUniform(-9, -0.7);
        const double delta = random.between(-relativeError, relativeError);
        double z = infinite ? n * random.logUniform(0.01, 7) : n + (f - n) * random.logUniform(-4, -0.01);
        double xFraction = random.between(0.15, 0.85), yFraction = random.between(0.15, 0.85);
        switch (plane)
        {
        case 0: xFraction = delta; break;
        case 1: xFraction = 1.0 - delta; break;
        case 2: yFraction = delta; break;
        case 3: yFraction = 1.0 - delta; break;
        case 4: z = n + delta * (ortho ? std::max(1.0, std::abs(n)) : n); break;
        case 5: z = f - delta * std::min(f - n, std::abs(f)); break;
        }
        const double scale = ortho ? 1.0 : z / n;
        const D3 local{(l + xFraction * (r - l)) * scale, (b + yFraction * (t - b)) * scale, z};
        const Vec3 world = Narrow(Widen(eye) + Rotate(local, camera.orientation()));
        const D3 actual = Rotate(Widen(world) - Widen(eye), camera.orientation(), true);
        const double viewScale = ortho ? 1.0 : actual.z / n;
        const bool analytic = actual.z >= n && (infinite || actual.z <= f) &&
            actual.x >= l * viewScale && actual.x <= r * viewScale &&
            actual.y >= b * viewScale && actual.y <= t * viewScale;
        const bool clip = PassesClip(Narrow(actual), projection);
        const bool visible = frustum.containsPoint(world);
        auto& row = counts[type][group];
        ++row.samples;
        row.physicalFn += analytic && !visible;
        row.physicalFp += !analytic && visible;
        row.clipFn += clip && !visible;
        row.clipFp += !clip && visible;
        row.outsideBoth += visible && !analytic && !clip;
    }
    FrustumCounts total;
    for (int type = 0; type < 5; ++type)
    for (int group = 0; group < 4; ++group)
    {
        const auto [samples, pfn, pfp, cfn, cfp, both] = counts[type][group];
        std::printf("%-20s %4s: %u samples, physical FN/FP %u/%u, clip FN/FP %u/%u, outside both %u\n",
            types[type], magnitudes[group], samples, pfn, pfp, cfn, cfp, both);
        total.physicalFn += pfn;
        total.physicalFp += pfp;
        total.clipFn += cfn;
        total.clipFp += cfp;
        total.outsideBoth += both;
    }
    std::printf("%d samples: physical FN/FP %u/%u, clip FN/FP %u/%u, outside both %u\n",
        sampleCount, total.physicalFn, total.physicalFp, total.clipFn, total.clipFp, total.outsideBoth);
    MATH_CHECK(total.physicalFn == 0 && total.clipFn == 0);
}

MATH_TEST(CameraPrecision_RandomRays)
{
    Camera camera;
    std::mt19937 random(0x81f3u);
    std::uniform_real_distribution<float> unit(-1, 1);
    const Viewport vp{71, 39, 1920, 1080, 0.5f, std::nextafter(0.5f, 1.0f)};
    double maxAngle[2]{};
    for (int i = 0; i < 10000; ++i)
    {
        const int large = i >= 5000;
        const float magnitude = large ? 1e8f : 10.0f;
        const Vec3 eye(unit(random) * magnitude, unit(random) * magnitude, unit(random) * magnitude);
        MATH_CHECK(camera.setPose(eye, Quat(Rot3::XYZ, unit(random), unit(random), unit(random))));
        const auto p = Config(i);
        MATH_CHECK(camera.setProjection(p));
        const bool ortho = p.type == ProjectionType::Orthographic;
        const Vec2 screen(vp.x + vp.width * (unit(random) + 1) * 0.5f, vp.y + vp.height * (unit(random) + 1) * 0.5f);
        const auto [l, r, b, t] = Rectangle(p);
        const double x = l + (r - l) * (static_cast<double>(screen.x()) - vp.x) / vp.width;
        const double y = t - (t - b) * (static_cast<double>(screen.y()) - vp.y) / vp.height;
        const D3 expected = Rotate(ortho ? D3{0, 0, 1} : D3{x, y, p.nearPlane}, camera.orientation());
        Mat4 world, inverse;
        MATH_CHECK(camera.tryInverseView(world) && camera.tryInverseProjection(inverse));
        Ray ray, mathRay;
        MATH_CHECK(camera.tryRay(screen, vp, ray));
        MATH_CHECK(TryScreenRayFromPose(screen, vp, inverse, world, ortho, p.depthMode, mathRay));
        MATH_CHECK(ray.direction.isEqual(mathRay.direction, 0));
        if (!ortho)
            MATH_CHECK(ray.origin.isEqual(mathRay.origin, 0));
        const D3 actual = Widen(ray.direction);
        const double error = std::atan2(actual.cross(expected).length(), actual.dot(expected));
        maxAngle[large] = std::max(maxAngle[large], error);
        MATH_CHECK(error < 2e-7);
        if (ortho)
        {
            const D3 origin = Widen(eye) + Rotate({x, y, p.nearPlane}, camera.orientation());
            const double spacing = std::hypot(Spacing(ray.origin.x()), Spacing(ray.origin.y()), Spacing(ray.origin.z()));
            MATH_CHECK((Widen(ray.origin) - origin).length() < 8e-6 + 0.6 * spacing);
        }
        else
            MATH_CHECK(ray.origin.isEqual(eye, 0));
    }
    std::printf("10000 rays: max angle %.9g / %.9g radians (normal / large)\n", maxAngle[0], maxAngle[1]);
}

MATH_TEST(CameraPrecision_RandomOrthographicOrigins)
{
    constexpr int sampleCount = 120000;
    struct Errors { double origin = 0, angle = 0; unsigned samples = 0, failures = 0; };
    Errors errors[2][4]{};
    Samples random{std::mt19937(0x81f333u)};
    constexpr double floatUnit = std::numeric_limits<float>::epsilon() / 2.0;
    constexpr double doubleUnit = std::numeric_limits<double>::epsilon() / 2.0;
    Camera camera;
    for (int i = 0; i < sampleCount; ++i)
    {
        const int group = random.index(4);
        const Vec3 eye = random.eye(group);
        const Quat rotation = random.rotation();
        auto p = random.projection(ProjectionType::Orthographic);
        const float extent = random.logUniform(-1, 4);
        p.left *= extent; p.right *= extent; p.bottom *= extent; p.top *= extent;
        const float depth = static_cast<float>(random.between(0, 0.75));
        const float depthEnd = random.index(2) ? std::nextafter(depth, 1.0f)
            : static_cast<float>(random.between(depth + 0.05, 1));
        const Viewport vp{static_cast<float>(random.between(-300, 300)), static_cast<float>(random.between(-300, 300)),
            random.logUniform(0, 4), random.logUniform(0, 4), depth, depthEnd};
        const float sx = static_cast<float>(vp.x + vp.width * random.between(-0.5, 1.5));
        const float sy = static_cast<float>(vp.y + vp.height * random.between(-0.5, 1.5));
        MATH_CHECK(camera.setPose(eye, rotation) && camera.setProjection(p));
        Ray ray;
        MATH_CHECK(camera.tryRay(Vec2(sx, sy), vp, ray));
        const double u = (static_cast<double>(sx) - vp.x) / vp.width;
        const double v = (static_cast<double>(sy) - vp.y) / vp.height;
        const double x = (1 - u) * p.left + u * p.right;
        const double y = (1 - v) * p.top + v * p.bottom;
        const Quat orientation = camera.orientation();
        const D3 a = Rotate({x, 0, 0}, orientation), b = Rotate({0, y, 0}, orientation);
        const D3 forward = Rotate({0, 0, 1}, orientation), c = forward * p.nearPlane;
        const D3 expected = Widen(eye) + a + b + c;
        const D3 actual = Widen(ray.origin), direction = Widen(ray.direction);
        const auto fits = [&](float stored, double value, double sum, double position) {
            const double rotationRounding = floatUnit * sum;
            const double evaluation = 32.0 * doubleUnit * (std::abs(position) + std::abs(x) + std::abs(y) +
                std::abs(p.nearPlane) + std::abs(p.left) + std::abs(p.right) + std::abs(p.bottom) + std::abs(p.top));
            return std::abs(stored - value) <= 0.5 * Spacing(stored) + rotationRounding + evaluation;
        };
        const double angle = std::atan2(direction.cross(forward).length(), direction.dot(forward));
        auto& row = errors[p.depthMode == DepthMode::ReverseZ][group];
        ++row.samples;
        row.origin = std::max(row.origin, (actual - expected).length());
        row.angle = std::max(row.angle, angle);
        row.failures += !fits(ray.origin.x(), expected.x, std::abs(a.x) + std::abs(b.x) + std::abs(c.x), eye.x()) ||
            !fits(ray.origin.y(), expected.y, std::abs(a.y) + std::abs(b.y) + std::abs(c.y), eye.y()) ||
            !fits(ray.origin.z(), expected.z, std::abs(a.z) + std::abs(b.z) + std::abs(c.z), eye.z());
        MATH_CHECK(angle < 2e-7 && std::abs(direction.length() - 1.0) <= 2 * floatUnit);
    }
    unsigned failures = 0;
    for (int mode = 0; mode < 2; ++mode)
    for (int group = 0; group < 4; ++group)
    {
        const auto [origin, angle, samples, invalid] = errors[mode][group];
        std::printf("%-9s %4s: %u samples, max origin %.9g units, max angle %.9g rad, origin bound failures %u\n",
            mode == 0 ? "Standard" : "Reverse-Z", magnitudes[group], samples, origin, angle, invalid);
        failures += invalid;
    }
    MATH_CHECK(failures == 0);
}
