# Math SIMD phase 1

Arcspan selects an internal kernel for `Mat4::operator*` at compile time. `operator*=` uses the same product before assigning to its left operand, so `a *= b` and `a *= a` support aliasing. The public signatures and value layouts stay the same. On the checked builds, `Vec3`, `Vec4`, and `Quat` are 16 bytes with 16-byte alignment, and `Mat4` is 64 bytes with 16-byte alignment.

## Backend selection

| `ARCSPAN_MATH_BACKEND` | Behavior |
| --- | --- |
| `AUTO` | Selects SSE2 when the target compiler can compile SSE2 intrinsics for x86-64. Otherwise selects scalar. This is the default. |
| `SCALAR` | Selects the original scalar formulas, with the normal compiler optimizations. |
| `SSE2` | Selects SSE2 and fails configuration if the target cannot compile it. |

SSE2 is an x86-64 baseline and gives four single-precision lanes per register. Arcspan checks compiler target macros and compiles an intrinsic in a static-library probe. The check uses the configured target and requires no target executable. The `Arcspan Mat4 backend` line identifies the resolved choice. `ArcspanMath` receives its selection as a private compile definition, and `MathBackend.h` resolves the name of the kernel at compile time. [MSVC target macros](https://learn.microsoft.com/en-us/cpp/preprocessor/predefined-macros?view=msvc-170), [CMake compile checks](https://cmake.org/cmake/help/v3.25/module/CheckCXXSourceCompiles.html)

```powershell
cmake -S . -B build/math-auto -G "Visual Studio 17 2022" -A x64
cmake -S . -B build/math-scalar -G "Visual Studio 17 2022" -A x64 -DARCSPAN_MATH_BACKEND=SCALAR
cmake -S . -B build/math-sse2 -G "Visual Studio 17 2022" -A x64 -DARCSPAN_MATH_BACKEND=SSE2
cmake --build build/math-sse2 --config Release
```

## One row at a time

Arcspan stores row-major matrices and applies row vectors on the left. For $C=AB$, output row $i$ is a weighted sum of the four rows of $B$.

$$C_{i,:}=A_{i,0}B_{0,:}+A_{i,1}B_{1,:}+A_{i,2}B_{2,:}+A_{i,3}B_{3,:}.$$

Each SSE2 `__m128` contains the four column values of one row. Broadcasting a coefficient copies it to all four lanes. Multiplication and addition proceed independently in each lane, so the result holds all four output columns. For example, row `[1, -2, 0.5, 3]` gives the following lane calculations.

| Weight broadcast | Row of B | Packed product |
| --- | --- | --- |
| `[1, 1, 1, 1]` | `[2, 0, 1, 0]` | `[2, 0, 1, 0]` |
| `[-2, -2, -2, -2]` | `[1, 3, 0, 0]` | `[-2, -6, 0, 0]` |
| `[0.5, 0.5, 0.5, 0.5]` | `[0, 2, 4, 1]` | `[0, 1, 2, 0.5]` |
| `[3, 3, 3, 3]` | `[5, 0, 2, 1]` | `[15, 0, 6, 3]` |
| **Sum** | | **`[15, -5, 9, 3.5]`** |

The three packed additions accumulate in the same left-to-right order as the scalar expression. Each multiplication and addition uses float precision. The implementation handles all four rows and columns, including the projective row and column. The focused tests compare finite fixtures against a double dot product with a roundoff bound scaled by the absolute terms. Losing significant digits in an ill-conditioned float dot product remains possible. [Intel Intrinsics Guide](https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html)

## Representation and extension

The scalar kernel retains the sixteen original expressions and accesses the original float members through a private friend. The SSE2 kernel uses `std::bit_cast` to read and write a four-register row representation. Compile-time checks enforce a standard-layout, trivially copyable matrix containing sixteen 32-bit floats, and the register representation occupies the same 64 bytes. This respects the lifetime and representation of the separately declared float members. Both kernels return a value, so assignment occurs after the product's input reads.

The private source headers also let the targeted tests and benchmarks call both kernels in the same binary on supported targets. For a future operation, keep the scalar reference next to the optimized kernel, preserve the public value representation, add deterministic comparison tests, and register direct as well as public-API benchmarks where they answer different performance questions. Additional instruction sets can add a private kernel and an explicit compiler-target check at the existing selection point.

## Generated code

Disassembly of MSVC x64 Release `Mat4.obj` shows that the SSE2 bodies for `operator*` and `operator*=` each contain 16 `mulps`, 12 `addps` and 16 `shufps`. Each body reads eight 16-byte rows and writes four rows directly to its destination with `movups`. The compiler optimized away materialized representation copies and inlined the kernel. The stack moves save and restore five nonvolatile XMM registers in `operator*` and six in `operator*=`. There are no matrix temporaries, intermediate arithmetic spills, calls, or AVX/FMA instructions in those two SSE2 bodies.

The forced scalar `operator*` has 64 `mulss` and 48 `addss`, the same arithmetic instruction counts as the pre-branch MSVC x64 Release object. The compiler uses XMM registers for scalar arithmetic here and does not auto-vectorize these expressions into packed arithmetic on this configuration. Scalar `operator*=` keeps its direct call to `operator*` and a temporary result for assignment. In the direct benchmarks, both kernels inline into the timed loop, giving both the same per-product call boundary. The production benchmark goes through the public operator.

## Validation

MSVC x64 Release passed all 85 selected matrix, transform, camera, hierarchy, projection, ray, and frustum tests with forced `SCALAR` and forced `SSE2`. The focused cases cover both kernels, the selected public API, non-affine products, order, and in-place aliasing. The x64 `AUTO` configuration selected SSE2 and built with benchmarks enabled and disabled. Win32 `AUTO` selected scalar and built `ArcspanMath`. Explicit Win32 `SSE2` failed configuration with the target diagnostic.

## Phase 1 benchmark results

MSVC 19.38.33140.0 compiled implementation commit `89387bc8295356c2320a92608e90c79b6c01bc0b` for Windows x64 Release with `/O2 /Ob2 /DNDEBUG /fp:precise`. The AMD Ryzen 7 5800H had 16 logical processors. The comparison-enabled run used Google Benchmark 1.9.4, DirectXMath 3.20, and GLM 1.0.1. Every case used one thread, five randomly interleaved repetitions, a 0.25-second minimum and a 0.05-second warmup. The times are median CPU nanoseconds per matrix product, and CV is the coefficient of variation of CPU time. The microbenchmarks process 64 independent pairs per timed iteration.

| Mat4 multiply | Median ns/product | Million products/s | CPU CV |
| --- | ---: | ---: | ---: |
| Scalar kernel | 40.87 | 24.47 | 10.2% |
| SSE2 kernel | 9.48 | 105.46 | 13.4% |
| Arcspan public operator (SSE2) | 16.35 | 61.17 | 12.9% |
| DirectXMath | 9.26 | 107.94 | 14.3% |
| GLM | 50.14 | 19.95 | 17.0% |

| Batched Mat4 multiply | Median ns/element | Million products/s | CPU CV |
| --- | ---: | ---: | ---: |
| 1,024 scalar kernel | 36.78 | 27.19 | 12.4% |
| 1,024 SSE2 kernel | 10.63 | 94.10 | 11.8% |
| 1,024 public operator (SSE2) | 12.53 | 79.78 | 2.3% |
| 16,384 scalar kernel | 43.41 | 23.04 | 10.3% |
| 16,384 SSE2 kernel | 10.64 | 93.95 | 9.4% |
| 16,384 public operator (SSE2) | 15.26 | 65.54 | 17.1% |
| 65,536 scalar kernel | 42.92 | 23.30 | 11.8% |
| 65,536 SSE2 kernel | 13.20 | 75.77 | 12.9% |
| 65,536 public operator (SSE2) | 16.39 | 61.01 | 16.3% |

Direct SSE2 was **4.31×** faster than the direct scalar kernel for the microbenchmark. The equivalent batch speedups were **3.46×**, **4.08×**, and **3.25×** for 1,024, 16,384, and 65,536 elements. The SSE2 and DirectXMath microbenchmark ranges overlapped, so their small median difference does not establish a ranking. The public SSE2 microbenchmark was 6.87 ns/product slower than the inlined SSE2 benchmark in this run. That gap includes the call boundary and compiler scheduling across the timed loop.

The PR #9 figures are historical. Use the same-session rows for speedup ratios. The measured kernels favor the x64 `AUTO` selection on this host. Additional machines or compilers may give different ratios, particularly when the scalar compiler can generate packed arithmetic or a batch becomes limited by memory traffic. Compare the direct kernels and the public operator separately when profiling a caller. [Benchmark commands and counters](MathBenchmarks.md#comparing-mat4-kernels)

### Public operator in separate backend builds

A follow-up ran the four public operator cases back to back in x64 Release builds that selected `SCALAR` and `SSE2`, with the same timing settings and inputs. This measures the change that callers of `operator*` see through the library boundary.

| Workload | Scalar ns/product / million products/s / CV | SSE2 ns/product / million products/s / CV | Speedup |
| --- | ---: | ---: | ---: |
| Microbenchmark | 41.42 / 24.14 / 4.9% | 14.50 / 68.99 / 11.9% | 2.86× |
| Batch 1,024 | 40.87 / 24.47 / 2.8% | 14.60 / 68.51 / 10.6% | 2.80× |
| Batch 16,384 | 44.28 / 22.58 / 5.2% | 16.18 / 61.81 / 11.1% | 2.74× |
| Batch 65,536 | 40.53 / 24.67 / 7.2% | 17.26 / 57.94 / 10.0% | 2.35× |

The full mixed smoke run exported all 69 cases to both CSV and JSON with `s/op` and `items_per_second`. Both external libraries passed their seven comparison checks.
