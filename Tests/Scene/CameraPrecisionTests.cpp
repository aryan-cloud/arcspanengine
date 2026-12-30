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

MATH_TEST(CameraPrecision_RandomFrustumBoundaries)
{
    Camera camera;
    std::mt19937 random(0x234au);
    std::uniform_real_distribution<double> unit(-1, 1);
    unsigned physicalFalseNegatives = 0, physicalFalsePositives = 0;
    unsigned clipFalseNegatives = 0, clipFalsePositives = 0;
    unsigned conservative = 0;
    // Sample each side and depth plane, including tight perturbations around the boundary.
    for (int i = 0; i < 10000; ++i)
    {
        auto p = Config(i);
        const bool ortho = p.type == ProjectionType::Orthographic;
        const bool infinite = Infinite(p.type);
        const int plane = (i / 10) % (infinite ? 5 : 6);
        p.farPlane = std::pow(10.0f, static_cast<float>(1 + (i / 60) % 5));
        p.nearPlane = ortho ? -1.0f : 0.1f;
        const bool translated = i % 3 != 0;
        const Vec3 eye(translated ? static_cast<float>(unit(random) * 1e6) : 0,
            translated ? static_cast<float>(unit(random) * 1e6) : 0, 0);
        const Quat orientation = translated
            ? ((i / 10) % 2 == 0 ? Quat(0, 0, 1, 0) : Quat(Rot3::XYZ, 0.34f, -0.27f, 0.61f))
            : Quat();
        MATH_CHECK(camera.setPose(eye, orientation) && camera.setProjection(p));
        Frustum frustum;
        Mat4 projection;
        MATH_CHECK(camera.tryFrustum(frustum) && camera.tryProjection(projection));

        const auto [l, r, b, t] = Rectangle(p);
        const double n = p.nearPlane, f = p.farPlane;
        const double relativeError = (i / 30) % 2 ? 1e-5 : 0.07;
        const double delta = unit(random) * relativeError;
        double z = std::min(3.0, f / 2);
        double xFraction = 0.5 + unit(random) * 0.2, yFraction = 0.5 + unit(random) * 0.2;
        switch (plane)
        {
        case 0: xFraction = delta; break;
        case 1: xFraction = 1.0 - delta; break;
        case 2: yFraction = delta; break;
        case 3: yFraction = 1.0 - delta; break;
        case 4: z = n + delta * std::abs(n); break;
        case 5: z = f * (1.0 - delta); break;
        }
        const double scale = ortho ? 1.0 : z / n;
        const D3 local{(l + xFraction * (r - l)) * scale, (b + yFraction * (t - b)) * scale, z};
        const Vec3 world = Narrow(Widen(eye) + Rotate(local, orientation));
        const D3 actual = Rotate(Widen(world) - Widen(eye), orientation, true);
        const double viewScale = ortho ? 1.0 : actual.z / n;
        const bool analytic = actual.z >= n && (infinite || actual.z <= f) &&
            actual.x >= l * viewScale && actual.x <= r * viewScale &&
            actual.y >= b * viewScale && actual.y <= t * viewScale;
        const bool clip = PassesClip(Narrow(actual), projection);
        const bool visible = frustum.containsPoint(world);
        physicalFalseNegatives += analytic && !visible;
        physicalFalsePositives += !analytic && visible;
        clipFalseNegatives += clip && !visible;
        clipFalsePositives += !clip && visible;
        conservative += visible && !analytic && !clip;
    }
    std::printf("10000 frustum boundary cases: analytical FN %u FP %u, float clip FN %u FP %u, outside both %u\n",
        physicalFalseNegatives, physicalFalsePositives, clipFalseNegatives, clipFalsePositives, conservative);
    MATH_CHECK(physicalFalseNegatives == 0 && clipFalseNegatives == 0);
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
        MATH_CHECK(ray.origin.isEqual(mathRay.origin, 0) && ray.direction.isEqual(mathRay.direction, 0));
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
