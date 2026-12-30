#include "BenchmarkData.h"

#include <Arcspan/Scene/Camera.h>

namespace Arcspan::Benchmarks
{
    using Scene::Camera;
    using Scene::CameraProjection;
    using Scene::ProjectionType;

    namespace
    {
        bool Configure(Camera& camera, bool orthographic = false)
        {
            CameraProjection projection;
            projection.aspectRatio = viewport.width / viewport.height;
            if (orthographic)
            {
                projection.type = ProjectionType::Orthographic;
                projection.left = -26; projection.right = 30;
                projection.bottom = -15; projection.top = 15;
            }
            return camera.setProjection(projection) &&
                camera.setPose(Vec3(21, -12, 70), Quat(Rot3::XYZ, 0.17f, -0.26f, 0.11f));
        }

        void CachedViewProjection(benchmark::State& state)
        {
            Camera camera;
            Mat4 warm;
            if (!Configure(camera) || !camera.tryViewProjection(warm))
                return state.SkipWithError("Could not warm the view-projection cache");
            const std::vector<const Camera*> inputs(microSize, &camera);
            Measure(state, inputs, [](const Camera* query) {
                Mat4 result;
                static_cast<void>(query->tryViewProjection(result));
                return result;
            });
        }
        BENCHMARK(CachedViewProjection)->Name("Arcspan/Camera/CachedViewProjection");

        void DirtyViewProjection(benchmark::State& state)
        {
            Camera camera;
            Mat4 warm;
            if (!Configure(camera) || !camera.tryViewProjection(warm))
                return state.SkipWithError("Could not warm the view-projection cache");
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t index) {
                // X changes on every call, including the wrap to the first pose.
                return Vec3(20.0f + 0.125f * static_cast<float>(index), random.range(-13, -11), random.range(68, 72));
            });
            Measure(state, inputs, [&](const Vec3& position) {
                Mat4 result;
                if (camera.setPosition(position))
                    static_cast<void>(camera.tryViewProjection(result));
                return result;
            });
        }
        BENCHMARK(DirtyViewProjection)->Name("Arcspan/Camera/SetPositionAndRefreshViewProjection");

        void Project(benchmark::State& state)
        {
            Camera camera;
            Mat4 warm;
            if (!Configure(camera) || !camera.tryInverseView(warm))
                return state.SkipWithError("Could not warm the camera pose");
            const auto inputs = MakeInputs(microSize, [&](Random& random, std::size_t) {
                const Vec3 jitter = random.vector(-4, 4);
                const Vec3 local = jitter + Vec3(0, 0, random.range(15, 90));
                return camera.position() + camera.orientation().rotate(local);
            });
            Vec3 sample;
            if (!camera.tryProject(inputs.front(), viewport, sample))
                return state.SkipWithError("Could not project the sample point");
            Measure(state, inputs, [&](const Vec3& point) {
                Vec3 result;
                static_cast<void>(camera.tryProject(point, viewport, result));
                return result;
            });
        }
        BENCHMARK(Project)->Name("Arcspan/Camera/Project");

        void Unproject(benchmark::State& state)
        {
            Camera camera;
            Mat4 warm;
            if (!Configure(camera) || !camera.tryInverseView(warm))
                return state.SkipWithError("Could not warm the camera pose");
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                const float x = random.range(viewport.x, viewport.x + viewport.width);
                const float y = random.range(viewport.y, viewport.y + viewport.height);
                return Vec3(x, y, random.range(0.15f, 0.8f));
            });
            Vec3 sample;
            if (!camera.tryUnproject(inputs.front(), viewport, sample))
                return state.SkipWithError("Could not unproject the sample point");
            Measure(state, inputs, [&](const Vec3& point) {
                Vec3 result;
                static_cast<void>(camera.tryUnproject(point, viewport, result));
                return result;
            });
        }
        BENCHMARK(Unproject)->Name("Arcspan/Camera/Unproject");

        void ScreenRay(benchmark::State& state, bool orthographic)
        {
            Camera camera;
            if (!Configure(camera, orthographic))
                return state.SkipWithError("Could not configure the ray camera");
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                const float x = random.range(viewport.x, viewport.x + viewport.width);
                const float y = random.range(viewport.y, viewport.y + viewport.height);
                return Vec2(x, y);
            });
            Ray warm;
            if (!camera.tryRay(inputs.front(), viewport, warm))
                return state.SkipWithError("Could not generate the sample ray");
            Measure(state, inputs, [&](const Vec2& point) {
                Ray result;
                static_cast<void>(camera.tryRay(point, viewport, result));
                return result;
            });
        }
        BENCHMARK_CAPTURE(ScreenRay, perspective, false)->Name("Arcspan/Camera/PerspectiveRay");
        BENCHMARK_CAPTURE(ScreenRay, orthographic, true)->Name("Arcspan/Camera/OrthographicRay");

        void ConstructFrustum(benchmark::State& state)
        {
            const PerspectiveOffCenterDesc desc{-0.09f, 0.13f, -0.055f, 0.07f, 0.1f, 1200};
            const FrustumSideExtents sides{desc.left, desc.right, desc.bottom, desc.top};
            Mat4 projection;
            if (!TryPerspectiveOffCenter(desc, projection))
                return state.SkipWithError("Could not build the frustum projection");
            const auto tryConstruct = [&](const Mat4& pose, Frustum& out) {
                return Frustum::TryFromCamera(projection, pose, desc.nearPlane, desc.farPlane, desc.depthMode,
                    false, sides, out);
            };

            struct Pose { Vec3 position; Quat orientation; };
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return Pose{random.vector(-100, 100), random.rotation()};
            });
            std::vector<Mat4> poses(inputs.size());
            for (std::size_t index = 0; index < inputs.size(); ++index)
            {
                if (!TryCameraWorld(inputs[index].position, inputs[index].orientation, poses[index]))
                    return state.SkipWithError("Could not build a frustum pose");
            }
            Frustum sample;
            if (!tryConstruct(poses.front(), sample))
                return state.SkipWithError("Could not construct the sample frustum");
            Measure(state, poses, [&](const Mat4& pose) {
                Frustum result;
                static_cast<void>(tryConstruct(pose, result));
                return result;
            });
        }
        BENCHMARK(ConstructFrustum)->Name("Arcspan/Camera/ConstructFrustum");
    }
}
