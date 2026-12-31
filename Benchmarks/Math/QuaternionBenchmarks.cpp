#include "BenchmarkData.h"

#include "SIMD/Scalar/QuatScalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/QuatSSE2.h"
#endif

#include <cmath>
#include <string>

namespace Arcspan::Benchmarks
{
    namespace
    {
        struct PublicQuat
        {
            static Quat MultiplyInPlace(Quat lhs, const Quat& rhs) { return lhs *= rhs; }
            static Quat Normalize(const Quat& q) { return q.getNorm(); }
            static Quat NormalizeInPlace(Quat q) { return q.norm(); }
            static Vec3 Rotate(const Quat& q, const Vec3& v) { return q.rotate(v); }
            static Mat4 ToMatrix(const Quat& q) { return q.toMatrix(); }
            static float Dot(const Quat& a, const Quat& b) { return a.dot(b); }
            static float Length(const Quat& q) { return q.len(); }
        };

        template<class Kernel>
        struct DirectQuat : Kernel
        {
            static ARCSPAN_MATH_INLINE_KERNEL Quat MultiplyInPlace(Quat lhs, const Quat& rhs)
            {
                return lhs = Kernel::Multiply(lhs, rhs);
            }

            static ARCSPAN_MATH_INLINE_KERNEL Quat NormalizeInPlace(Quat q) { return q = Kernel::Normalize(q); }
            static ARCSPAN_MATH_INLINE_KERNEL float Dot(const Quat& a, const Quat& b)
            {
                return Math::Detail::NarrowFloat(Kernel::Dot(a, b));
            }
            static ARCSPAN_MATH_INLINE_KERNEL float Length(const Quat& q)
            {
                return Math::Detail::NarrowFloat(std::sqrt(Kernel::Dot(q, q)));
            }
        };

        using ScalarQuat = DirectQuat<Math::Detail::Scalar::QuatKernel>;
#ifdef ARCSPAN_MATH_HAS_SSE2
        using SSE2Quat = DirectQuat<Math::Detail::SSE2::QuatKernel>;
#endif

        template<auto Operation>
        struct InvokeQuat
        {
            ARCSPAN_MATH_INLINE_KERNEL auto operator()(const Quat& q) const { return Operation(q); }
            ARCSPAN_MATH_INLINE_KERNEL auto operator()(const Pair<Quat>& q) const { return Operation(q.first, q.second); }
            ARCSPAN_MATH_INLINE_KERNEL auto operator()(const OrientedVector& input) const
            {
                return Operation(input.orientation, input.vector);
            }
        };

        auto Rotations()
        {
            return MakeInputs(microSize, [](Random& random, std::size_t) { return random.rotation(); });
        }

        auto RotationPairs()
        {
            return MakeInputs(microSize, [](Random& random, std::size_t) {
                return Pair<Quat>{random.rotation(), random.rotation()};
            });
        }

        auto NonUnitRotations()
        {
            return MakeInputs(microSize, [](Random& random, std::size_t) {
                const Quat orientation = random.rotation();
                return orientation * random.range(0.5f, 3.0f);
            });
        }

        template<class Api>
        void Multiply(benchmark::State& state)
        {
            Measure(state, RotationPairs(), InvokeQuat<Api::Multiply>{});
        }

        template<class Api>
        void MultiplyInPlace(benchmark::State& state)
        {
            Measure(state, RotationPairs(), InvokeQuat<Api::MultiplyInPlace>{});
        }

        template<class Api>
        void Normalize(benchmark::State& state)
        {
            Measure(state, NonUnitRotations(), InvokeQuat<Api::Normalize>{});
        }

        template<class Api>
        void NormalizeInPlace(benchmark::State& state)
        {
            Measure(state, NonUnitRotations(), InvokeQuat<Api::NormalizeInPlace>{});
        }

        template<class Api>
        void RotateVector(benchmark::State& state)
        {
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return OrientedVector{random.rotation(), random.vector()};
            });
            Measure(state, inputs, InvokeQuat<Api::Rotate>{});
        }

        template<class Api>
        void RotateVectorDependent(benchmark::State& state)
        {
            Random random;
            const Vec3 seed = random.vector();
            const auto rotations = Rotations();
            const Quat* source = rotations.data();
            for (auto iteration : state)
            {
                Vec3 result = seed;
                benchmark::DoNotOptimize(result);
                benchmark::DoNotOptimize(source);
                for (std::size_t index = 0; index < rotations.size(); ++index)
                    result = Api::Rotate(source[index], result);
                benchmark::DoNotOptimize(result);
            }
            RecordWork(state, rotations.size());
        }

        template<class Api>
        void ToMatrix(benchmark::State& state)
        {
            Measure(state, Rotations(), InvokeQuat<Api::ToMatrix>{});
        }

        template<class Api>
        void Dot(benchmark::State& state)
        {
            Measure(state, RotationPairs(), InvokeQuat<Api::Dot>{});
        }

        template<class Api>
        void Length(benchmark::State& state)
        {
            Measure(state, NonUnitRotations(), InvokeQuat<Api::Length>{});
        }

        void Inverse(benchmark::State& state)
        {
            Measure(state, NonUnitRotations(), [](const Quat& q) { return q.getInv(); });
        }

        template<auto Interpolate>
        void Interpolation(benchmark::State& state)
        {
            struct Input { Quat start, end; float t; };
            const auto inputs = MakeInputs(microSize, [](Random& random, std::size_t) {
                return Input{random.rotation(), random.rotation(), random.range(0.05f, 0.95f)};
            });
            Measure(state, inputs, [](const Input& input) { return Interpolate(input.start, input.end, input.t); });
        }

        BENCHMARK_TEMPLATE(MultiplyInPlace, PublicQuat)->Name("Arcspan/Quat/MultiplyInPlace");
        BENCHMARK_TEMPLATE(Normalize, PublicQuat)->Name("Arcspan/Quat/Normalize");
        BENCHMARK_TEMPLATE(NormalizeInPlace, PublicQuat)->Name("Arcspan/Quat/NormalizeInPlace");
        BENCHMARK_TEMPLATE(RotateVector, PublicQuat)->Name("Arcspan/Quat/RotateVector");
        BENCHMARK_TEMPLATE(RotateVectorDependent, PublicQuat)->Name("Arcspan/Quat/RotateVectorDependent");
        BENCHMARK_TEMPLATE(ToMatrix, PublicQuat)->Name("Arcspan/Quat/ToMatrix");
        BENCHMARK_TEMPLATE(Dot, PublicQuat)->Name("Arcspan/Quat/Dot");
        BENCHMARK_TEMPLATE(Length, PublicQuat)->Name("Arcspan/Quat/Length");
        BENCHMARK(Inverse)->Name("Arcspan/Quat/Inverse");
        BENCHMARK_TEMPLATE(Interpolation, Quat::Nlerp)->Name("Arcspan/Quat/Nlerp");
        BENCHMARK_TEMPLATE(Interpolation, Quat::Slerp)->Name("Arcspan/Quat/Slerp");

        template<class Api>
        void RegisterKernels(const std::string& prefix)
        {
            benchmark::RegisterBenchmark(prefix + "Multiply", Multiply<Api>);
            benchmark::RegisterBenchmark(prefix + "MultiplyInPlace", MultiplyInPlace<Api>);
            benchmark::RegisterBenchmark(prefix + "Normalize", Normalize<Api>);
            benchmark::RegisterBenchmark(prefix + "NormalizeInPlace", NormalizeInPlace<Api>);
            benchmark::RegisterBenchmark(prefix + "RotateVector", RotateVector<Api>);
            benchmark::RegisterBenchmark(prefix + "RotateVectorDependent", RotateVectorDependent<Api>);
            benchmark::RegisterBenchmark(prefix + "ToMatrix", ToMatrix<Api>);
            benchmark::RegisterBenchmark(prefix + "Dot", Dot<Api>);
            benchmark::RegisterBenchmark(prefix + "Length", Length<Api>);
        }

        [[maybe_unused]] const bool registered = [] {
            RegisterKernels<ScalarQuat>("ArcspanScalar/Quat/");
#ifdef ARCSPAN_MATH_HAS_SSE2
            RegisterKernels<SSE2Quat>("ArcspanSSE2/Quat/");
#endif
            return true;
        }();
    }
}
