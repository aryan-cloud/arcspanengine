#include "BenchmarkData.h"
#include "SIMD/Scalar/Vec3Scalar.h"
#include "SIMD/Scalar/Vec4Scalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/Vec3SSE2.h"
#include "SIMD/SSE2/Vec4SSE2.h"
#endif

#include <string>

namespace Arcspan::Benchmarks
{
    namespace
    {
        template<class V, class Arg>
        struct VectorInput
        {
            V vector;
            Arg argument;
        };

        template<auto Operation>
        struct InvokeVector
        {
            template<class V>
            ARCSPAN_MATH_INLINE_KERNEL auto operator()(const V& v) const
            {
                return Operation(v);
            }

            template<class V, class Arg>
            ARCSPAN_MATH_INLINE_KERNEL auto operator()(const VectorInput<V, Arg>& input) const
            {
                return Operation(input.vector, input.argument);
            }
        };

        template<auto Operation, class Generator>
        void RegisterVectorCase(const std::string& name, Generator generate)
        {
            benchmark::RegisterBenchmark(name, [generate](benchmark::State& state) {
                Measure(state, MakeInputs(microSize, generate), InvokeVector<Operation>{});
            });
        }

        template<class V, class M>
        struct PublicOps
        {
            static ARCSPAN_MATH_INLINE_KERNEL V Add(const V& a, const V& b) { return a + b; }
            static ARCSPAN_MATH_INLINE_KERNEL V Subtract(const V& a, const V& b) { return a - b; }
            static ARCSPAN_MATH_INLINE_KERNEL V Scale(const V& v, float scale) { return v * scale; }
            static ARCSPAN_MATH_INLINE_KERNEL V ScaleLeft(const V& v, float scale) { return scale * v; }
            static ARCSPAN_MATH_INLINE_KERNEL V Negate(const V& v) { return -v; }
            static ARCSPAN_MATH_INLINE_KERNEL float Dot(const V& a, const V& b) { return a.dot(b); }
            static ARCSPAN_MATH_INLINE_KERNEL V Cross(const V& a, const V& b) { return a.cross(b); }
            static ARCSPAN_MATH_INLINE_KERNEL float Length(const V& v) { return static_cast<float>(v.len()); }
            static ARCSPAN_MATH_INLINE_KERNEL V Normalize(const V& v) { return v.getNorm(); }
            static ARCSPAN_MATH_INLINE_KERNEL V Transform(const V& v, const M& m) { return v * m; }
            static ARCSPAN_MATH_INLINE_KERNEL V AddAssign(V a, const V& b) { return a += b; }
            static ARCSPAN_MATH_INLINE_KERNEL V SubtractAssign(V a, const V& b) { return a -= b; }
            static ARCSPAN_MATH_INLINE_KERNEL V ScaleAssign(V v, float scale) { return v *= scale; }
            static ARCSPAN_MATH_INLINE_KERNEL V NormalizeInPlace(V v) { return v.norm(); }
            static ARCSPAN_MATH_INLINE_KERNEL V TransformInPlace(V v, const M& m) { return v *= m; }
        };

        template<class V, class K>
        ARCSPAN_MATH_INLINE_KERNEL float EvaluatedLength(const V& v)
        {
            return K::Length(v);
        }

        template<class V>
        V MakeVector(Random& random)
        {
            if constexpr (std::is_same_v<V, Vec3>)
                return random.vector();
            else
                return random.vector4();
        }

        template<class V, class M, class K>
        void RegisterVectorCases(const std::string& name)
        {
            const auto vector = [](Random& random, std::size_t) { return MakeVector<V>(random); };
            const auto pairs = [](Random& random, std::size_t) {
                return VectorInput<V, V>{MakeVector<V>(random), MakeVector<V>(random)};
            };
            const auto scale = [](Random& random, std::size_t) {
                return VectorInput<V, float>{MakeVector<V>(random), random.range(0.4f, 3.0f)};
            };
            const auto transform = [](Random& random, std::size_t) {
                if constexpr (std::is_same_v<V, Vec3>)
                    return VectorInput<V, M>{random.vector(), Mat3(random.matrix())};
                else
                    return VectorInput<V, M>{Vec4(random.vector(), 1.0f), random.matrix()};
            };

            RegisterVectorCase<K::Add>(name + "/Add", pairs);
            RegisterVectorCase<K::Subtract>(name + "/Subtract", pairs);
            RegisterVectorCase<K::Scale>(name + "/Scale", scale);
            RegisterVectorCase<K::Negate>(name + "/Negate", vector);
            RegisterVectorCase<K::Dot>(name + "/Dot", pairs);
            if constexpr (std::is_same_v<V, Vec3>)
                RegisterVectorCase<K::Cross>(name + "/Cross", pairs);
            RegisterVectorCase<EvaluatedLength<V, K>>(name + "/Length", vector);
            RegisterVectorCase<K::Normalize>(name + "/Normalize", vector);
            RegisterVectorCase<K::Transform>(name + "/Transform", transform);

            if constexpr (std::is_same_v<K, PublicOps<V, M>>)
            {
                RegisterVectorCase<K::ScaleLeft>(name + "/ScaleLeft", scale);
                RegisterVectorCase<K::AddAssign>(name + "/AddAssign", pairs);
                RegisterVectorCase<K::SubtractAssign>(name + "/SubtractAssign", pairs);
                RegisterVectorCase<K::ScaleAssign>(name + "/ScaleAssign", scale);
                RegisterVectorCase<K::NormalizeInPlace>(name + "/NormalizeInPlace", vector);
                RegisterVectorCase<K::TransformInPlace>(name + "/TransformInPlace", transform);
            }
        }

        [[maybe_unused]] const bool registered = [] {
            RegisterVectorCases<Vec3, Mat3, PublicOps<Vec3, Mat3>>("Arcspan/Vec3");
            RegisterVectorCases<Vec4, Mat4, PublicOps<Vec4, Mat4>>("Arcspan/Vec4");
            RegisterVectorCases<Vec3, Mat3, Math::Detail::Scalar::Vec3Kernel>("ArcspanScalar/Vec3");
            RegisterVectorCases<Vec4, Mat4, Math::Detail::Scalar::Vec4Kernel>("ArcspanScalar/Vec4");
#ifdef ARCSPAN_MATH_HAS_SSE2
            RegisterVectorCases<Vec3, Mat3, Math::Detail::SSE2::Vec3Kernel>("ArcspanSSE2/Vec3");
            RegisterVectorCases<Vec4, Mat4, Math::Detail::SSE2::Vec4Kernel>("ArcspanSSE2/Vec4");
#endif
            return true;
        }();
    }
}
