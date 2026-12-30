#include "BenchmarkData.h"

#include <cmath>
#include <cstdio>
#include <string>

#ifdef ARCSPAN_BENCHMARK_DIRECTXMATH
#include <DirectXMath.h>
#endif

#ifdef ARCSPAN_BENCHMARK_GLM
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#endif

namespace Arcspan::Benchmarks
{
    namespace
    {
        struct ArcspanOps
        {
            template<class T>
            static T Input(const T& value) { return value; }

            static float Dot(const Vec3& a, const Vec3& b) { return a.dot(b); }
            static Vec3 Cross(const Vec3& a, const Vec3& b) { return a.cross(b); }
            static Vec3 Normalize(const Vec3& v) { return v.getNorm(); }
            static Mat4 MultiplyMatrices(const Mat4& a, const Mat4& b) { return a * b; }
            static Mat4 Inverse(const Mat4& matrix)
            {
                Mat4 inverse;
                static_cast<void>(matrix.tryInverse(inverse));
                return inverse;
            }
            static Quat MultiplyQuaternions(const Quat& a, const Quat& b) { return a * b; }
            static Vec4 Transform(const Vec4& v, const Mat4& m) { return v * m; }
        };

#ifdef ARCSPAN_BENCHMARK_DIRECTXMATH
        struct DirectXOps
        {
            using Vector = DirectX::XMVECTOR;
            using Matrix = DirectX::XMMATRIX;

            static Vector Input(const Vec3& v) { return DirectX::XMVectorSet(v.x(), v.y(), v.z(), 0); }
            static Vector Input(const Vec4& v) { return DirectX::XMVectorSet(v.x(), v.y(), v.z(), v.w()); }
            static Vector Input(const Quat& q) { return DirectX::XMVectorSet(q.x(), q.y(), q.z(), q.w()); }
            static Matrix Input(const Mat4& matrix)
            {
                return Matrix(Input(matrix.get(Row4::i0)), Input(matrix.get(Row4::i1)),
                    Input(matrix.get(Row4::i2)), Input(matrix.get(Row4::i3)));
            }

            static float Dot(Vector a, Vector b) { return DirectX::XMVectorGetX(DirectX::XMVector3Dot(a, b)); }
            static Vector Cross(Vector a, Vector b) { return DirectX::XMVector3Cross(a, b); }
            static Vector Normalize(Vector v) { return DirectX::XMVector3Normalize(v); }
            static Matrix MultiplyMatrices(const Matrix& a, const Matrix& b) { return DirectX::XMMatrixMultiply(a, b); }
            static Matrix Inverse(const Matrix& m) { return DirectX::XMMatrixInverse(nullptr, m); }
            static Vector MultiplyQuaternions(Vector a, Vector b) { return DirectX::XMQuaternionMultiply(a, b); }
            static Vector Transform(Vector v, const Matrix& m) { return DirectX::XMVector4Transform(v, m); }

            static Vec4 ToVec4(Vector v)
            {
                DirectX::XMFLOAT4 value;
                DirectX::XMStoreFloat4(&value, v);
                return Vec4(value.x, value.y, value.z, value.w);
            }
            static Mat4 ToMat4(const Matrix& m)
            {
                return Mat4(ToVec4(m.r[0]), ToVec4(m.r[1]), ToVec4(m.r[2]), ToVec4(m.r[3]));
            }
        };
#endif

#ifdef ARCSPAN_BENCHMARK_GLM
        struct GlmOps
        {
            static glm::vec3 Input(const Vec3& v) { return glm::vec3(v.x(), v.y(), v.z()); }
            static glm::vec4 Input(const Vec4& v) { return glm::vec4(v.x(), v.y(), v.z(), v.w()); }
            static glm::quat Input(const Quat& q) { return glm::quat(q.w(), q.x(), q.y(), q.z()); }
            static glm::mat4 Input(const Mat4& matrix)
            {
                // Arcspan rows become GLM columns. This stores the transpose
                // and preserves the action on a column vector in GLM.
                return glm::mat4(Input(matrix.get(Row4::i0)), Input(matrix.get(Row4::i1)),
                    Input(matrix.get(Row4::i2)), Input(matrix.get(Row4::i3)));
            }

            static float Dot(const glm::vec3& a, const glm::vec3& b) { return glm::dot(a, b); }
            static glm::vec3 Cross(const glm::vec3& a, const glm::vec3& b) { return glm::cross(a, b); }
            static glm::vec3 Normalize(const glm::vec3& v) { return glm::normalize(v); }
            static glm::mat4 MultiplyMatrices(const glm::mat4& a, const glm::mat4& b) { return b * a; }
            static glm::mat4 Inverse(const glm::mat4& m) { return glm::inverse(m); }
            static glm::quat MultiplyQuaternions(const glm::quat& a, const glm::quat& b) { return b * a; }
            static glm::vec4 Transform(const glm::vec4& v, const glm::mat4& m) { return m * v; }

            static Vec4 ToVec4(const glm::vec3& v) { return Vec4(v.x, v.y, v.z, 0); }
            static Vec4 ToVec4(const glm::vec4& v) { return Vec4(v.x, v.y, v.z, v.w); }
            static Vec4 ToVec4(const glm::quat& q) { return Vec4(q.x, q.y, q.z, q.w); }
            static Mat4 ToMat4(const glm::mat4& m)
            {
                return Mat4(ToVec4(m[0]), ToVec4(m[1]), ToVec4(m[2]), ToVec4(m[3]));
            }
        };
#endif

        template<class Backend, class Generate>
        auto InputPairs(Generate generate)
        {
            return MakeInputs(microSize, [&](Random& random, std::size_t) {
                return Pair{Backend::Input(generate(random)), Backend::Input(generate(random))};
            });
        }

        template<class Backend>
        void RegisterComparisons(const std::string& name)
        {
            const auto vectors = [](Random& random) { return random.vector(); };
            benchmark::RegisterBenchmark(name + "/Vec3/Dot", [=](benchmark::State& state) {
                Measure(state, InputPairs<Backend>(vectors), [](const auto& pair) {
                    return Backend::Dot(pair.first, pair.second);
                });
            });
            benchmark::RegisterBenchmark(name + "/Vec3/Cross", [=](benchmark::State& state) {
                Measure(state, InputPairs<Backend>(vectors), [](const auto& pair) {
                    return Backend::Cross(pair.first, pair.second);
                });
            });
            benchmark::RegisterBenchmark(name + "/Vec3/Normalize", [](benchmark::State& state) {
                const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                    return Backend::Input(random.vector());
                });
                Measure(state, inputs, [](const auto& vector) { return Backend::Normalize(vector); });
            });
            benchmark::RegisterBenchmark(name + "/Mat4/Multiply", [](benchmark::State& state) {
                Measure(state, InputPairs<Backend>([](Random& random) { return random.matrix(); }), [](const auto& pair) {
                    return Backend::MultiplyMatrices(pair.first, pair.second);
                });
            });
            benchmark::RegisterBenchmark(name + "/Mat4/Inverse", [](benchmark::State& state) {
                const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                    return Backend::Input(random.matrix());
                });
                Measure(state, inputs, [](const auto& matrix) { return Backend::Inverse(matrix); });
            });
            benchmark::RegisterBenchmark(name + "/Quat/Multiply", [](benchmark::State& state) {
                Measure(state, InputPairs<Backend>([](Random& random) { return random.rotation(); }), [](const auto& pair) {
                    return Backend::MultiplyQuaternions(pair.first, pair.second);
                });
            });
            benchmark::RegisterBenchmark(name + "/Vec4/Transform", [](benchmark::State& state) {
                using Vector = decltype(Backend::Input(Vec4()));
                using Matrix = decltype(Backend::Input(Mat4()));
                struct Input { Vector point; Matrix matrix; };
                const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                    return Input{Backend::Input(Vec4(random.vector(), 1)), Backend::Input(random.matrix())};
                });
                Measure(state, inputs, [](const Input& input) { return Backend::Transform(input.point, input.matrix); });
            });
        }

        template<class Backend>
        bool ValidateBackend(const char* name)
        {
            const Vec3 x(1.0f, -1.5f, 5.0f), y(3.0f, -2.0f, 0.5f);
            const Quat qx(Rot1::X, 0.7f), qy(Rot1::Y, -1.1f);
            const Mat4 a = Transform(Vec3(8, -7, 3), qx, Vec3(1.2f, 0.8f, 1.4f)).toMatrix();
            const Mat4 b = Transform(Vec3(-2, 4, 1), qy, Vec3(0.7f, 1.1f, 1.4f)).toMatrix();
            const Vec4 point(x, 1);
            const auto vx = Backend::Input(x), vy = Backend::Input(y);
            const auto ma = Backend::Input(a), mb = Backend::Input(b);
            const Quat q = qx * qy;
            Mat4 inverse;
            constexpr float tolerance = 5e-5f;
            const auto same = [&](const Vec4& actual, const Vec4& expected) { return actual.isEqual(expected, tolerance); };
            const bool checks[] = {
                std::abs(Backend::Dot(vx, vy) - x.dot(y)) <= tolerance,
                same(Backend::ToVec4(Backend::Cross(vx, vy)), Vec4(x.cross(y), 0)),
                same(Backend::ToVec4(Backend::Normalize(vx)), Vec4(x.getNorm(), 0)),
                Backend::ToMat4(Backend::MultiplyMatrices(ma, mb)).isEqual(a * b, tolerance),
                a.tryInverse(inverse) && Backend::ToMat4(Backend::Inverse(ma)).isEqual(inverse, tolerance),
                same(Backend::ToVec4(Backend::MultiplyQuaternions(Backend::Input(qx), Backend::Input(qy))),
                    Vec4(q.x(), q.y(), q.z(), q.w())),
                same(Backend::ToVec4(Backend::Transform(Backend::Input(point), ma)), point * a)
            };
            const char* operations[] = {"dot", "cross", "normalize", "matrix multiply", "matrix inverse",
                "quaternion multiply", "vector transform"};
            bool allPassed = true;
            for (std::size_t index = 0; index < std::size(checks); ++index)
            {
                if (!checks[index])
                {
                    std::fprintf(stderr, "%s comparison failed for %s\n", name, operations[index]);
                    allPassed = false;
                }
            }
            if (allPassed)
                std::printf("%s: all %zu comparison checks passed\n", name, std::size(checks));
            return allPassed;
        }

        [[maybe_unused]] const bool registered = [] {
            RegisterComparisons<ArcspanOps>("Arcspan");
#ifdef ARCSPAN_BENCHMARK_DIRECTXMATH
            RegisterComparisons<DirectXOps>("DirectXMath");
#endif
#ifdef ARCSPAN_BENCHMARK_GLM
            RegisterComparisons<GlmOps>("GLM");
#endif
            return true;
        }();
    }

    bool CheckComparisons()
    {
        bool passed = true;
#ifdef ARCSPAN_BENCHMARK_DIRECTXMATH
        passed &= ValidateBackend<DirectXOps>("DirectXMath");
#endif
#ifdef ARCSPAN_BENCHMARK_GLM
        passed &= ValidateBackend<GlmOps>("GLM");
#endif
#if !defined(ARCSPAN_BENCHMARK_DIRECTXMATH) && !defined(ARCSPAN_BENCHMARK_GLM)
        std::puts("External comparisons are disabled in this build.");
#endif
        return passed;
    }
}
