# Math SIMD

Arcspan selects private math kernels at compile time. Phase 1 added Mat4 multiplication, Phase 2 added vector kernels, and Phase 3 adds quaternion kernels. The public signatures and value layouts stay the same. On the checked builds, `Vec3`, `Vec4`, and `Quat` are 16 bytes with 16-byte alignment, and `Mat4` is 64 bytes with 16-byte alignment.

## Backend selection

| `ARCSPAN_MATH_BACKEND` | Behavior |
| --- | --- |
| `AUTO` | Selects SSE2 when the target compiler can compile SSE2 intrinsics for x86-64. Otherwise selects scalar. This is the default. |
| `SCALAR` | Selects the original scalar formulas, with the normal compiler optimizations. |
| `SSE2` | Selects SSE2 and fails configuration if the target cannot compile it. |

SSE2 is an x86-64 baseline and gives four single-precision or two double-precision lanes per register. Arcspan checks compiler target macros and compiles an intrinsic in a static-library probe. The check uses the configured target and requires no target executable. The `Arcspan Math backend` line identifies the resolved choice. `ArcspanMath` receives its selection as a private compile definition, and `MathBackend.h` resolves the name of the kernel at compile time. [MSVC target macros](https://learn.microsoft.com/en-us/cpp/preprocessor/predefined-macros?view=msvc-170), [CMake compile checks](https://cmake.org/cmake/help/v3.25/module/CheckCXXSourceCompiles.html)

```powershell
cmake -S . -B build/math-auto -G "Visual Studio 17 2022" -A x64
cmake -S . -B build/math-scalar -G "Visual Studio 17 2022" -A x64 -DARCSPAN_MATH_BACKEND=SCALAR
cmake -S . -B build/math-sse2 -G "Visual Studio 17 2022" -A x64 -DARCSPAN_MATH_BACKEND=SSE2
cmake --build build/math-sse2 --config Release
```

## One row at a time

Arcspan stores row-major matrices and applies row vectors on the left. For $C=AB$, output row $i$ is a weighted sum of the four rows of $B$.

`Mat4::operator*=` evaluates the full product before assignment, so `a *= b` and `a *= a` support aliasing.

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

## Phase 2 vector kernels

The same compiler-target check selects the Mat4 and vector backend families. `SCALAR` uses the original component formulas. On x86-64, `SSE2` and `AUTO` can combine packed kernels with scalar operations when the public API timings favor scalar. The private scalar and SSE2 candidates can both be called directly by benchmarks and tests. The public vector signatures, value sizes, alignment, and proxy layouts are preserved.

### Loading and storing vectors

`Vec3` is three floats followed by four bytes of padding. Its SSE2 load copies the first eight object bytes into the low register lanes, loads Z separately, and supplies `+0.0f` as the fourth lane. The SSE2 store writes the first eight bytes with `std::memcpy` and stores Z separately. The in-place public operations assign only those three components. Vec3 scale and vector–Mat3 multiplication also zero the fourth coefficient lane before multiplication. In particular, a nonzero vector scaled by infinity cannot raise `FE_INVALID` from a hidden `0 × infinity` in that lane.

`Vec4` has four float members and supports a 16-byte `std::bit_cast` to and from a register. Layout checks establish the representation, as with the Mat4 kernel. Vec4 W participates in arithmetic, dot, length, normalization, and the matrix product. Vec3 values stay three-dimensional and never acquire a homogeneous W of one.

### Dot and cross products

For $a=(1,2,3)$ and $b=(4,5,6)$, the packed dot products are `[4, 10, 18, 0]`. The reduction adds the first two terms to get 14, then adds 18 to get 32. It adds W only for Vec4. The scalar additions in the low lane preserve the original accumulation order even near cancellation.

For the same vectors, shuffling each register to `YZX` gives `[2, 3, 1, 0]` and `[5, 6, 4, 0]`. Compute $a\,b_{yzx}-a_{yzx}\,b$ lane by lane. The products are `[5, 12, 12, 0]` and `[8, 15, 6, 0]`. Their difference is `[-3, -3, 6, 0]` in `ZXY` order. A final `YZX` shuffle gives the cross product `[-3, 6, -3, 0]` in the original coordinate order.

### Magnitudes, normalization, and matrices

Length follows the existing float contract. Very large finite inputs can produce infinite length, and very small finite inputs can produce zero length. `Vec3::len()` returns a snapshot proxy. Conversion computes the magnitude and proxy comparisons still compare float squared lengths. Vec4 length includes W and returns a float directly.

Normalization keeps `Detail::InverseLength`, which evaluates the squared magnitude and inverse length in double. The SSE2 candidate multiplies two double lanes at a time and narrows only the normalized components. Both candidates return zero for zero and non-finite inputs and can normalize finite subnormal values and values near the float maximum. In-place normalization uses the same calculation as the returning API.

The vector–matrix kernels use a row vector times its matrix. Vec3 uses only the three logical rows and columns of Mat3. Vec4 reuses the Phase 1 row kernel and includes the matrix's fourth row weighted by W. In-place multiplication computes the product from the original vector before storing it. The operation returns the homogeneous components directly.

### Production selection

On an SSE2 build, Vec3 uses the packed Mat3 **in-place** product. The returning Mat3 product and the other Vec3 operations use scalar. Returning the three components can make the same packed arithmetic cost more than storing the product directly into an existing Vec3. The all-candidate public experiment also found that the packed Vec3 proxy length took 13.95 ns versus 6.10 ns for scalar. Vec3 dot and cross did not show a repeatable win through the public API.

Vec4 uses packed `+=`, `-=`, scalar `*=`, both normalization forms, and both Mat4 multiplication forms. Returning addition, subtraction, scaling, negation, dot and length use scalar source. MSVC already generated the same packed instructions for returning addition in both implementations. The direct-kernel comparisons include the SSE2 candidates even when the public API uses scalar.

### Phase 2 Release measurements

The measurements used an AMD Ryzen 7 5800H, Windows x64, and MSVC 19.38.33140.0 with `/O2 /Ob2 /DNDEBUG /fp:precise`, on implementation commit `4383c0579a423191060563bb5893757bc13850e1`. The Windows power plan was Balanced. Google Benchmark 1.9.4 ran one thread, a 0.25-second minimum, a 0.05-second warmup, and randomized interleaving. Each case has five repetitions. The direct cases shared a binary and both private kernels were inlined into equivalent loops. Public measurements came from separate forced builds run in scalar, SSE2, SSE2, scalar order with 3, 3, 2, and 2 repetitions.

Each timing cell contains **median ns/op / million ops per second / CPU-time coefficient of variation**. Speedup divides the scalar median by the SSE2 median. The direct SSE2 column measures the candidate kernel even for operations that use scalar in production.

| Direct workload | Scalar | SSE2 | Speedup |
| --- | ---: | ---: | ---: |
| Vec3 Add | 5.23 / 191.1 / 16.7% | 5.45 / 183.5 / 10.0% | 0.96× |
| Vec3 Subtract | 5.23 / 191.1 / 9.6% | 5.23 / 191.1 / 7.8% | 1.00× |
| Vec3 Scale | 5.25 / 190.3 / 8.6% | 5.23 / 191.1 / 10.3% | 1.00× |
| Vec3 Negate | 5.89 / 169.9 / 15.6% | 5.23 / 191.1 / 7.1% | 1.13× |
| Vec3 Dot | 1.09 / 917.5 / 4.2% | 1.11 / 899.5 / 16.2% | 0.98× |
| Vec3 Cross | 5.45 / 183.5 / 1.8% | 5.23 / 191.1 / 13.3% | 1.04× |
| Vec3 Length | 1.57 / 637.2 / 8.5% | 1.63 / 611.7 / 11.3% | 0.96× |
| Vec3 Normalize | 6.98 / 143.4 / 4.8% | 8.50 / 117.6 / 16.6% | 0.82× |
| Vec3 Transform | 5.45 / 183.5 / 1.8% | 5.45 / 183.5 / 1.8% | 1.00× |
| Vec4 Add | 1.53 / 655.4 / 15.8% | 0.72 / 1390.2 / 13.4% | 2.12× |
| Vec4 Subtract | 1.68 / 595.8 / 6.3% | 0.68 / 1479.8 / 20.9% | 2.48× |
| Vec4 Scale | 1.47 / 679.6 / 13.5% | 0.62 / 1609.7 / 6.9% | 2.37× |
| Vec4 Negate | 1.37 / 728.2 / 4.8% | 0.61 / 1638.4 / 4.4% | 2.25× |
| Vec4 Dot | 1.63 / 611.7 / 10.4% | 1.05 / 955.7 / 24.3% | 1.56× |
| Vec4 Length | 1.77 / 566.4 / 4.8% | 1.74 / 573.4 / 9.0% | 1.01× |
| Vec4 Normalize | 7.52 / 133.0 / 8.9% | 5.67 / 176.4 / 6.3% | 1.33× |
| Vec4 Transform | 4.36 / 229.4 / 10.6% | 1.66 / 603.6 / 17.8% | 2.63× |

| External comparison | DirectXMath 3.20 | GLM 1.0.1 |
| --- | ---: | ---: |
| Vec3 Dot | 0.74 / 1349.3 / 9.2% | 1.09 / 917.5 / 6.7% |
| Vec3 Cross | 1.20 / 834.1 / 10.7% | 1.53 / 655.4 / 23.7% |
| Vec3 Normalize | 2.52 / 397.2 / 4.1% | 2.64 / 379.1 / 17.6% |
| Vec4 Transform | 1.31 / 764.6 / 12.9% | 8.83 / 113.3 / 16.3% |

The external normalization calls use their own native precision contracts. Arcspan's normalizer preserves double intermediates and the finite-float input range. Compare only the matching workload and consider timing variation, especially when kernel and library results are close.

#### Public API

The `SSE2 build` column measures the selected production route below. **Packed** identifies the operations that select the SSE2 implementation there.

| Workload | Scalar build | SSE2 build | Ratio | Selected kernel |
| --- | ---: | ---: | ---: | --- |
| Vec3 Add | 5.89 / 169.9 / 1.6% | 6.21 / 161.0 / 3.7% | 0.95× | Scalar |
| Vec3 AddAssign | 6.32 / 158.2 / 6.5% | 5.89 / 169.9 / 3.3% | 1.07× | Scalar |
| Vec3 Cross | 6.32 / 158.2 / 5.6% | 6.21 / 161.0 / 8.3% | 1.02× | Scalar |
| Vec3 Dot | 1.98 / 504.1 / 6.1% | 2.55 / 392.1 / 17.9% | 0.78× | Scalar |
| Vec3 Length | 5.56 / 179.9 / 8.5% | 4.64 / 215.6 / 6.7% | 1.20× | Scalar |
| Vec3 Negate | 5.89 / 169.9 / 2.6% | 6.21 / 161.0 / 7.8% | 0.95× | Scalar |
| Vec3 Normalize | 9.16 / 109.2 / 7.5% | 10.03 / 99.7 / 13.5% | 0.91× | Scalar |
| Vec3 NormalizeInPlace | 10.14 / 98.7 / 9.6% | 11.77 / 85.0 / 7.7% | 0.86× | Scalar |
| Vec3 Scale | 6.10 / 163.8 / 2.0% | 6.54 / 152.9 / 13.9% | 0.93× | Scalar |
| Vec3 ScaleAssign | 6.54 / 152.9 / 15.5% | 6.32 / 158.2 / 8.8% | 1.03× | Scalar |
| Vec3 ScaleLeft | 5.89 / 169.9 / 3.0% | 6.54 / 152.9 / 15.2% | 0.90× | Scalar |
| Vec3 Subtract | 5.89 / 169.9 / 8.6% | 5.89 / 169.9 / 5.5% | 1.00× | Scalar |
| Vec3 SubtractAssign | 5.89 / 169.9 / 6.9% | 7.19 / 139.0 / 7.9% | 0.82× | Scalar |
| Vec3 Transform | 6.87 / 145.6 / 4.1% | 7.19 / 139.0 / 7.1% | 0.95× | Scalar |
| Vec3 TransformInPlace | 7.19 / 139.0 / 7.2% | 6.87 / 145.6 / 8.1% | 1.05× | Packed |
| Vec4 Add | 1.91 / 524.3 / 4.9% | 2.41 / 415.2 / 15.6% | 0.79× | Scalar |
| Vec4 AddAssign | 3.42 / 292.8 / 7.0% | 1.92 / 521.3 / 29.3% | 1.78× | Packed |
| Vec4 Dot | 1.91 / 524.3 / 4.6% | 2.45 / 407.8 / 8.7% | 0.78× | Scalar |
| Vec4 Length | 2.09 / 477.9 / 5.7% | 2.06 / 485.5 / 22.8% | 1.02× | Scalar |
| Vec4 Negate | 1.92 / 521.3 / 7.0% | 2.35 / 424.8 / 23.9% | 0.81× | Scalar |
| Vec4 Normalize | 9.16 / 109.2 / 10.9% | 8.72 / 114.7 / 11.2% | 1.05× | Packed |
| Vec4 NormalizeInPlace | 13.08 / 76.5 / 6.6% | 10.46 / 95.6 / 21.7% | 1.25× | Packed |
| Vec4 Scale | 1.60 / 624.2 / 6.0% | 1.74 / 573.4 / 18.0% | 0.92× | Scalar |
| Vec4 ScaleAssign | 3.16 / 316.2 / 8.5% | 1.98 / 504.1 / 19.2% | 1.59× | Packed |
| Vec4 ScaleLeft | 2.06 / 485.5 / 12.6% | 2.48 / 403.0 / 21.0% | 0.83× | Scalar |
| Vec4 Subtract | 1.91 / 524.3 / 7.1% | 2.40 / 417.0 / 28.7% | 0.80× | Scalar |
| Vec4 SubtractAssign | 3.49 / 286.7 / 2.7% | 2.09 / 477.9 / 27.9% | 1.67× | Packed |
| Vec4 Transform | 7.52 / 133.0 / 2.4% | 2.93 / 341.3 / 19.2% | 2.57× | Packed |
| Vec4 TransformInPlace | 6.32 / 158.2 / 8.2% | 3.24 / 308.9 / 12.3% | 1.95× | Packed |

The largest repeatable public improvements were the Vec4 matrix products and the compound arithmetic operators. The final Vec3 in-place transform and Vec4 returning normalization medians were each about 5% lower, with overlapping ranges. The earlier paired candidate runs also favored these choices, but the final run does not establish a 5% speedup. Some scalar-routed rows differ between binaries even though the operator disassembly is identical, so those ratios measure run and call-site variation. The direct cases and public cases answer different questions. For example, the direct packed Vec4 dot is faster in the loop, while the all-candidate public dot comparison did not improve on scalar.

### Generated code and validation

In MSVC x64 Release, Vec3 addition, dot and cross have identical scalar arithmetic in the two production configurations. The packed Vec3 in-place matrix product emits three `mulps` and two `addps`, followed by a `movq` and `movss` to the first eight bytes and Z. No load or store of the Vec3 tail appears in that operator. Public Vec4 addition compiles to the same `addps` in both builds, and public dot uses four `mulss` and three `addss`. Vec4 `+=` replaces four scalar additions with one packed addition, and Vec4 times Mat4 replaces 16 scalar multiplies and 12 scalar additions with four packed multiplies and three packed additions. The SSE2 Vec4 normalizer shares the inverse-length call and emits two packed double multiplies for post-scaling. There are no runtime dispatch calls or instructions above SSE2 in the inspected kernels. The direct paths inline into their timed loops, and both Mat4 multiplication operators match the Phase 1 disassembly for each backend.

Both forced Release builds passed **192/192** targeted vector, matrix, and normalization tests, including the four focused Phase 2 cases. The tests check Vec3 padding and use a real `0 × infinity` control to distinguish meaningful invalid exceptions from any hidden-lane exceptions. The x64 `AUTO` build selected SSE2 and built the math library. Both external libraries passed seven comparison checks. The mixed smoke export contained all **124** cases, including the 69 Phase 1 registrations, with `s/op` and `items_per_second` in both CSV and JSON.

## Phase 3 quaternion kernels

`Quat.cpp` uses the same compile-time backend selector as Mat4 and the vectors. The benchmark and test targets can call both private kernels on supported x86-64 targets. A quaternion stores four floats in XYZW order. SSE2 copies that representation with `std::bit_cast` and widens it into two pairs of doubles, `[x, y]` and `[z, w]`. The products, sums, divisions, and normalization scale use double precision. Rotation reads only the three named Vec3 components, computes Z on its own, and never treats the tail padding as a float.

### Multiplication in application order

For quaternions $a = (\mathbf a, a_w)$ and $b = (\mathbf b, b_w)$, the product `a * b` applies `a` first. It evaluates the Hamilton product with `b` first, so the vector part is $b_w\mathbf a + a_w\mathbf b + \mathbf b \times \mathbf a$ and the scalar part is $b_wa_w - \mathbf b \cdot \mathbf a$. The result gives `(a * b).toMatrix() ≈ a.toMatrix() * b.toMatrix()` for valid rotations. Compound multiplication computes the full product before assigning, including when both operands refer to the same object.

The two SSE2 accumulators each keep the scalar expression's term order, $b_w$, $b_x$, $b_y$, then $b_z$. For `a = (1, 2, 3, 4)` and `b = (-2, 1, 4, 3)`, the XY lanes go through `[3, 6] + [-8, 6] + [3, 4] + [-8, 4]`, yielding `[-10, 20]`. ZW yields `[20, 0]`. Each narrowing lane clamps magnitudes above `FLT_MAX` to signed infinity before converting to float, as the scalar `NarrowFloat` does. Multiplication leaves the magnitude of the resulting quaternion as computed.

### Rotation, normalization, and matrix conversion

For a quaternion with vector part $\mathbf u$ and scalar part $w$, the rotation first computes $\mathbf t = 2(\mathbf u \times \mathbf v)$. It then evaluates $\mathbf v + (w\mathbf t + \mathbf u \times \mathbf t)/\lVert q\rVert^2$. The SSE2 candidate pairs X and Y for the two cross products and division. The division handles non-unit input without rounding a normalized quaternion to floats first. With `q = (0, 0, 1, 2)` and `v = (5, 0, 0)`, `t = (0, 10, 0)` and the numerator of the correction is `(-10, 20, 0)`. Dividing by 5 gives the rotated vector `(3, 4, 0)`. Both kernels use the existing overflow midpoint when narrowing the rotated components. Non-finite quaternions and quaternions with a zero vector part return the input vector.

Both normalization and matrix conversion use `Detail::InverseLength` and the existing identity result for zero or non-finite input. The SSE2 normalization candidate applies the scale to two double pairs before converting the bounded components to float. The matrix candidate keeps scaled components in double, pairs the diagonal and off-diagonal terms, and stores the three rotation rows followed by the homogeneous row `[0, 0, 0, 1]`.

### Measurements and production selection

These Phase 3 measurements were taken on December 31, 2026, on a Windows x64 Ryzen 7 5800H using the Balanced power plan and MSVC 19.38.33140.0 Release with `/O2 /Ob2 /DNDEBUG /fp:precise`. Each entry gives **median ns/op / median million operations per second / sample coefficient of variation** over five single-threaded repetitions. Each repetition used a 0.25-second minimum and a 0.05-second warmup, with random interleaving. The separate public builds ran in scalar, SSE2, SSE2, scalar order, with three repetitions per case in each of the first two runs and two in each of the last two. Speedup divides the scalar median by the SSE2 median.

The direct cases use the same inlined benchmark boundary, deterministic inputs, and native result types on both paths. The scalar build kept normal compiler optimization. Both tables report commit `02fc1e5`.

| Direct kernel | Scalar | SSE2 | Speedup |
| --- | ---: | ---: | ---: |
| Multiply | 7.85 / 127.4 / 6.2% | 5.23 / 191.1 / 6.1% | 1.50× |
| MultiplyInPlace | 9.16 / 109.2 / 8.1% | 5.45 / 183.5 / 4.5% | 1.68× |
| Normalize | 7.85 / 127.4 / 6.1% | 8.17 / 122.3 / 3.6% | 0.96× |
| NormalizeInPlace | 7.85 / 127.4 / 4.7% | 6.54 / 152.9 / 4.3% | 1.20× |
| RotateVector | 15.04 / 66.5 / 5.0% | 15.69 / 63.7 / 1.9% | 0.96× |
| RotateVectorDependent | 21.58 / 46.3 / 2.5% | 22.89 / 43.7 / 5.3% | 0.94× |
| ToMatrix | 15.69 / 63.7 / 3.5% | 12.43 / 80.5 / 2.8% | 1.26× |
| Dot | 2.62 / 382.3 / 5.5% | 2.29 / 436.9 / 5.3% | 1.14× |
| Length | 3.12 / 320.8 / 3.8% | 2.98 / 336.1 / 3.9% | 1.05× |

In the initial public candidate comparison at `7709fc9`, multiply, compound multiply, normalize, compound normalize, and matrix conversion favored SSE2 in both pairs of runs. Packed rotation took 19.18 ns versus 18.31 ns for independent inputs and 27.57 ns versus 25.07 ns for the dependent chain. Packed dot and length lost their direct advantage at the public boundary. Reusing the packed reduction inside inverse gave overlapping times, so inverse keeps its scalar squared length, divisions, and checks. Squared length follows public dot. Nlerp and Slerp keep their scalar interpolation calculations and call the selected normalizer at their existing endpoints.

The final public runs use the production selector in `02fc1e5`. The selection applies to both x64 `AUTO` and forced `SSE2`.

| Public workload | SCALAR build | SSE2 build | Speedup | Selected kernel |
| --- | ---: | ---: | ---: | --- |
| Multiply | 11.44 / 87.4 / 4.0% | 7.52 / 133.0 / 6.8% | 1.52× | SSE2 |
| MultiplyInPlace | 11.44 / 87.4 / 5.2% | 8.17 / 122.3 / 6.8% | 1.40× | SSE2 |
| Normalize | 10.46 / 95.6 / 2.3% | 7.85 / 127.4 / 6.2% | 1.33× | SSE2 |
| NormalizeInPlace | 13.73 / 72.8 / 5.3% | 8.72 / 114.7 / 8.2% | 1.58× | SSE2 |
| RotateVector | 19.62 / 51.0 / 2.8% | 18.64 / 53.7 / 8.6% | 1.05× | Scalar |
| RotateVectorDependent | 26.16 / 38.2 / 2.9% | 23.98 / 41.7 / 2.0% | 1.09× | Scalar |
| ToMatrix | 19.07 / 52.4 / 3.8% | 16.35 / 61.2 / 2.8% | 1.17× | SSE2 |
| Dot | 3.50 / 285.4 / 10.1% | 3.71 / 269.9 / 10.4% | 0.95× | Scalar |
| Length | 4.38 / 228.4 / 8.4% | 3.71 / 269.9 / 6.9% | 1.18× | Scalar |
| Inverse | 21.80 / 45.9 / 4.9% | 19.18 / 52.1 / 9.3% | 1.14× | Scalar |
| Nlerp | 34.88 / 28.7 / 11.9% | 36.49 / 27.4 / 5.5% | 0.96× | Scalar |
| Slerp | 71.93 / 13.9 / 3.8% | 71.93 / 13.9 / 5.0% | 1.00× | Scalar |

The final public multiply, normalization, and matrix conversion repetitions all favored the SSE2 build. Returning normalization had overlapping direct candidate times. The public improvement includes reduced register saves across the inverse-length call. Public rotation, dot, length, and checked inverse have identical function bodies in both builds, so their timing differences show run and call-site variation. The measurements cover one host and compiler. The interpolation inputs exercise the interior of the interpolation interval.

### Generated code and validation

The public product and both direct product loops inline narrowing into the calculation. SSE2 replaces 16 scalar double multiplies and 12 scalar additions or subtractions with eight `mulpd` and six packed additions or subtractions. It uses four `cvtps2pd` to widen both operands and two `cvtpd2ps` to narrow the result. Both public product bodies save nonvolatile XMM registers. The SSE2 body writes XYZW with one vector store and needs no helper call.

Returning normalization uses two packed double multiplies after `InverseLength` and avoids the scalar normalized path's four XMM saves around that call. MSVC emits the same packed scaling and a store to the original object in `norm()`. The scalar `norm()` calls `getNorm()` and copies its returned temporary. Matrix conversion emits packed double arithmetic and stores the four rows directly. Both matrix paths call `InverseLength` and use the identity constructor on invalid input. The inspected quaternion objects contain no runtime CPU dispatch or instructions above SSE2.

The forced x64 Release builds each passed **83/83** focused tests, including the two new backend cases. The tests cover cancellation, narrowing above `FLT_MAX`, aliasing, non-unit and non-finite input, Vec3 padding, matrix composition, inverse failures, and interpolation behavior. An x64 math-only `AUTO` build selected SSE2 and built successfully. Both forced benchmark builds passed the seven checks per comparison library. The mixed JSON and CSV exports each recorded all **148** cases and both counters, preserving the **124** preexisting registrations.

## Phase 4 Transform and TRS kernels

Transform uses the existing private backend selector. The scalar and SSE2 kernels share their respective quaternion rotation-row calculations with `Quat::toMatrix()`. They compute one inverse length per rotation and use the identity rows for a zero or invalid quaternion. The public Transform still occupies 48 bytes with 16-byte alignment and member offsets of 0, 16, and 32.

For row vectors, $M=SRT$. Scaling multiplies rotation row $i$ by scale component $s_i$. The fourth column of those rows is zero, and the last row is $(t_x,t_y,t_z,1)$. If the input is $(x,y,z)$ and the scaled rows are $r_0,r_1,r_2$, the linear result is $xr_0+yr_1+zr_2$. A point adds translation at the end. A vector uses the same linear result with a final positive-zero addition, preserving the original evaluation for signed zero. For scale $(2,-3,4)$, a quarter turn about Z, and translation $(10,-2,4)$, the unit X point maps to $(10,0,4)$. The unit X vector maps to $(0,2,0)$ and the unit X direction maps to $(0,1,0)$.

Each rotation coefficient narrows to float before multiplication by its float scale. Point and vector application widen those rounded scaled coefficients and accumulate in double in the original order. Only then does `NarrowFloat` convert the output. This ordering preserves cancellation, intermediate underflow and the overflow policy. A result just above `FLT_MAX` becomes infinity even when an ordinary float conversion would round it down to `FLT_MAX`.

The SSE2 matrix path stores one rotation row per register and applies three packed float multiplies. The upper lane contains a structural zero multiplied by one, including when a scale is infinite. In the direct SSE2 application candidates, the lower two float lanes of each scaled row widen into an XY pair. Packed double arithmetic evaluates those two outputs together and scalar double arithmetic evaluates Z. Loads and stores use named Vec3 components, so its padding contributes no arithmetic. Matrix composition reuses the full Mat4 product in both backends. A rotated local frame followed by a nonuniform parent scale can produce nonorthogonal rows, and the full product retains that shear and the original homogeneous arithmetic.

Direction uses the current quaternion rotation kernel. Normals retain division by scale and normalization in double before quaternion rotation. The checked inverse paths reuse matrix conversion and retain their conditioning and representability checks. Inverse point application subtracts translation in double before using the rounded inverse linear coefficients. Interpolation keeps double linear interpolation and the existing quaternion SLERP and endpoint handling.

### Production selection and assembly

The SSE2 family selects packed matrix conversion and composition. Both families select scalar point and vector application. In a separate public-API selection run with eight samples per backend, the scalar and packed candidate medians were 22.99 and 24.10 ns for point, and 23.84 and 22.99 ns for vector. The vector difference was within run variability, and the point ranking changed between runs. Matrix conversion and composition consistently favored SSE2. The packed application candidates remain callable in the benchmarks and equivalence tests.

In the MSVC x64 Release object, main's matrix conversion has 24 call sites, including component accessors and temporary vector and matrix constructors. Phase 4 has one inverse-length call and writes the result directly. The scalar version scales with nine `mulss` instructions, while SSE2 uses three `mulps` instructions and packed double arithmetic for the rotation coefficients. The public point and vector bodies use the same scalar instructions in both builds. They contain no Mat4 constructor, matrix accessors, or temporary homogeneous matrix. The direct packed application loops include three additional `mulpd` instructions for the XY products and use scalar double instructions for Z. In SSE2 composition, six of the 22 `mulps` instructions scale the two sets of rows. The remaining 16 `mulps` and 12 `addps` instructions implement the full Mat4 product. Both composition bodies call inverse length twice. Windows x64 register saves and stack traffic remain, with more stack moves in scalar composition than in SSE2 composition.

### Phase 4 Release measurements

Windows x64 on a Ryzen 7 5800H, Balanced power plan, MSVC 19.38.33140.0 with `/O2 /Ob2 /DNDEBUG /fp:precise`, and Google Benchmark 1.9.4. The baseline is main at `76be0c19a0fc94212800a0debec7020bc977c837`, with the expanded public registrations added to expose the same operations. The Phase 4 build uses `7d830d3e5aedd4ee1b371a2eaf923f8d90ab224f`. Both revisions use forced `SCALAR` and forced `SSE2` builds. Main was measured before the production edits. For the reported comparison the preserved main binaries ran again, alternating with Phase 4 for six single-threaded samples per case. Each repetition used 0.16 seconds minimum and 0.05 seconds warmup with random interleaving within a run. Compiler optimization and vectorization remained enabled.

Each timing cell shows **median ns/op / million operations per second / CPU-time coefficient of variation**. Speedup and percentage reduction compare each Phase 4 public build with the main build using the same backend. The direct kernel table compares the two candidate kernels at the same inlined call boundary.

The preliminary baseline produced higher absolute times. For example, SSE2 point application measured 181.65 ns in the first capture and 76.63 ns in the alternating rerun. The tables use the alternating rerun to compare both revisions in the same session.

| Operation | Previous implementation | Optimized scalar | SSE2 | Overall improvement | Selected implementation |
| --- | --- | --- | --- | --- | --- |
| ToMatrix | SCALAR 51.09 / 19.57 / 8.9%<br>SSE2 53.64 / 18.64 / 10.9% | 21.80 / 45.88 / 5.5% | 16.35 / 61.17 / 5.1% | SCALAR 2.34× / +57.3%<br>SSE2 3.28× / +69.5% | SSE2 with a scalar fallback |
| Point | SCALAR 76.63 / 13.05 / 7.3%<br>SSE2 76.63 / 13.05 / 9.0% | 23.84 / 41.94 / 12.7% | 23.28 / 42.95 / 5.0% | SCALAR 3.21× / +68.9%<br>SSE2 3.29× / +69.6% | Optimized scalar |
| Vector | SCALAR 66.42 / 15.06 / 5.7%<br>SSE2 74.08 / 13.50 / 11.4% | 25.29 / 39.54 / 9.0% | 23.70 / 42.19 / 9.3% | SCALAR 2.63× / +61.9%<br>SSE2 3.13× / +68.0% | Optimized scalar |
| Compose | SCALAR 110.69 / 9.03 / 3.2%<br>SSE2 115.80 / 8.64 / 7.8% | 47.68 / 20.97 / 3.0% | 36.62 / 27.31 / 5.9% | SCALAR 2.32× / +56.9%<br>SSE2 3.16× / +68.4% | SSE2 with a scalar fallback |
| Direction | SCALAR 14.82 / 67.49 / 14.8%<br>SSE2 14.31 / 69.91 / 4.2% | 15.33 / 65.24 / 15.1% | 14.90 / 67.11 / 9.9% | SCALAR 0.97× / −3.4%<br>SSE2 0.96× / −4.2% | Quaternion rotation |
| Normal | SCALAR 51.09 / 19.57 / 3.5%<br>SSE2 54.50 / 18.35 / 10.1% | 51.09 / 19.57 / 14.6% | 51.09 / 19.57 / 10.4% | SCALAR 1.00× / 0.0%<br>SSE2 1.07× / +6.3% | Checked scalar |
| InverseMatrix | SCALAR 238.42 / 4.19 / 3.6%<br>SSE2 241.28 / 4.14 / 4.8% | 222.24 / 4.50 / 5.6% | 231.93 / 4.31 / 11.7% | SCALAR 1.07× / +6.8%<br>SSE2 1.04× / +3.9% | Checked matrix inverse |
| InversePoint | SCALAR 268.55 / 3.72 / 7.3%<br>SSE2 292.97 / 3.41 / 9.1% | 268.55 / 3.72 / 7.3% | 246.93 / 4.05 / 3.8% | SCALAR 1.00× / 0.0%<br>SSE2 1.19× / +15.7% | Checked scalar |
| InverseVector | SCALAR 289.03 / 3.46 / 6.9%<br>SSE2 268.55 / 3.72 / 4.6% | 268.55 / 3.72 / 6.7% | 238.42 / 4.19 / 9.0% | SCALAR 1.08× / +7.1%<br>SSE2 1.13× / +11.2% | Checked scalar |
| Interpolate | SCALAR 110.69 / 9.03 / 6.2%<br>SSE2 127.73 / 7.83 / 13.8% | 115.80 / 8.64 / 11.1% | 119.21 / 8.39 / 13.0% | SCALAR 0.96× / −4.6%<br>SSE2 1.07× / +6.7% | Existing lerp and SLERP |

The inverse operations share the faster matrix conversion. The direction, normal, and interpolation measurements vary within their run noise.

| Direct operation | Scalar kernel | SSE2 kernel | SSE2 speedup and time reduction |
| --- | --- | --- | --- |
| ToMatrix | 20.44 / 48.93 / 2.8% | 13.62 / 73.40 / 4.8% | 1.50× / +33.3% |
| Point | 23.84 / 41.94 / 8.3% | 22.14 / 45.17 / 3.9% | 1.08× / +7.1% |
| Vector | 25.63 / 39.01 / 5.2% | 22.22 / 45.00 / 9.3% | 1.15× / +13.3% |
| Compose | 47.68 / 20.97 / 3.6% | 36.62 / 27.31 / 2.8% | 1.30× / +23.2% |

Batch cells give total median CPU time for one pass in microseconds, then the same per-element metrics. Both Phase 4 builds run the optimized scalar point kernel in these public batches.

| TransformPoints elements | Main SCALAR | Main SSE2 | Phase 4 SCALAR | Phase 4 SSE2 | Same-backend improvement |
| --- | --- | --- | --- | --- | --- |
| 1,024 | 81.75 µs<br>79.84 / 12.53 / 9.4% | 76.65 µs<br>74.85 / 13.36 / 8.2% | 24.15 µs<br>23.59 / 42.40 / 8.8% | 23.71 µs<br>23.15 / 43.19 / 4.4% | SCALAR 3.38× / +70.5%<br>SSE2 3.23× / +69.1% |
| 16,384 | 1,244.30 µs<br>75.95 / 13.17 / 13.1% | 1,337.08 µs<br>81.61 / 12.25 / 12.8% | 392.26 µs<br>23.94 / 41.77 / 3.5% | 375.92 µs<br>22.94 / 43.58 / 8.5% | SCALAR 3.17× / +68.5%<br>SSE2 3.56× / +71.9% |
| 65,536 | 4,882.81 µs<br>74.51 / 13.42 / 7.7% | 4,882.81 µs<br>74.51 / 13.42 / 6.7% | 1,529.72 µs<br>23.34 / 42.84 / 5.7% | 1,567.41 µs<br>23.92 / 41.81 / 5.0% | SCALAR 3.19× / +68.7%<br>SSE2 3.12× / +67.9% |

### Phase 4 validation

The forced SCALAR and SSE2 Release builds each passed all 364 Math and Scene tests, including three deterministic Transform backend cases. The new cases compare rounded coefficients and results against the previous matrix formulas, exercise overflow and non-finite inputs, check signed zero and Vec3 padding, and verify shear and checked aliasing. AUTO built the math library with SSE2 on x64 and scalar on Win32. DirectXMath and GLM each passed seven comparison checks in both forced builds. The JSON and CSV smoke exports each recorded all 162 benchmark cases with both performance counters, including the 148 registrations present before Phase 4. The performance measurements describe one MSVC x64 system.

### Scalar quaternion matrix conversion follow-up

The original Phase 4 scalar quaternion path merged the identity rows and the computed rotation rows before constructing the `Mat4`. GCC used that shared exit to assemble the matrix, with more live XMM registers across the matrix construction. The private inline `ScaledRows` helper now shares only the coefficient formulas. Each entry point computes inverse length once. A zero inverse length returns identity rows for Transform and returns `Mat4(Identity)` directly for quaternion matrix conversion. Valid input still uses the original double calculations, float rounding and safe matrix representation copy.

On Windows x64, GCC 14.2.0 (MinGW-w64) emits the same scalar `Quat::toMatrix()` instructions for main and the fix. It saves six nonvolatile XMM registers instead of the pre-fix eight, and the identity constructor call is on the fallback path. The valid path has one square root and one division, with the row helper inlined. Stack stores used to assemble the final matrix still appear, as on main.

The SSE2 quaternion conversion instructions and the `.text` bytes of `Transform.cpp` in both forced builds match pre-fix Phase 4. All 40 existing quaternion, Transform, Mat4 backend, and vector backend tests passed in each forced GCC Release build.

The comparison uses main `76be0c1`, pre-fix Phase 4 `c0207b4`, and the fix `b706e39`. Main was built with the same public Vector benchmark registration to match the deterministic inputs and outputs. All binaries use `-O3 -DNDEBUG` on a Ryzen 7 5800H with the Balanced power plan, Google Benchmark 1.9.4, and six single-threaded samples per case. The version and backend order was reversed for the second pass. Each repetition used a 0.25-second minimum and a 0.06-second warmup.

Timing cells show median ns/op and sample coefficient of variation. The speedup columns divide the compared time by the fixed time. The batch row reports time per point.

| Backend | Public benchmark | Main ns/op / CV | Pre-fix ns/op / CV | Fixed ns/op / CV | Speedup from pre-fix | Speedup from main |
| --- | --- | --- | --- | --- | --- | --- |
| SCALAR | Quat/ToMatrix | 21.25 / 9.5% | 25.61 / 5.8% | 22.56 / 4.6% | 1.14× | 0.94× |
| SCALAR | Transform/ToMatrix | 58.86 / 3.4% | 21.58 / 0.0% | 22.07 / 3.6% | 0.98× | 2.67× |
| SCALAR | Transform/Point | 83.38 / 6.4% | 22.78 / 4.3% | 22.34 / 5.2% | 1.02× | 3.73× |
| SCALAR | Transform/Vector | 78.47 / 8.1% | 21.80 / 4.1% | 23.22 / 6.4% | 0.94× | 3.38× |
| SCALAR | Transform/Compose | 119.89 / 10.8% | 41.42 / 2.7% | 41.46 / 3.5% | 1.00× | 2.89× |
| SCALAR | Batch/TransformPoints/65536 | 82.65 / 4.5% | 24.13 / 11.1% | 22.98 / 1.8% | 1.05× | 3.60× |
| SSE2 | Quat/ToMatrix | 13.35 / 6.2% | 13.62 / 2.5% | 15.04 / 11.6% | 0.91× | 0.89× |
| SSE2 | Transform/ToMatrix | 53.95 / 7.8% | 16.02 / 3.6% | 16.19 / 5.7% | 0.99× | 3.33× |
| SSE2 | Transform/Point | 75.20 / 1.8% | 22.23 / 4.5% | 22.56 / 1.8% | 0.99× | 3.33× |
| SSE2 | Transform/Vector | 71.93 / 1.9% | 22.07 / 3.6% | 22.78 / 5.6% | 0.97× | 3.16× |
| SSE2 | Transform/Compose | 113.90 / 8.1% | 35.03 / 5.6% | 33.57 / 1.8% | 1.04× | 3.39× |
| SSE2 | Batch/TransformPoints/65536 | 76.29 / 2.2% | 23.20 / 5.2% | 22.35 / 5.4% | 1.04× | 3.41× |

The SSE2 quaternion fix binary had higher sample variation in the mixed run. A dedicated alternating rerun of `Arcspan/Quat/ToMatrix` used eight samples per binary and a 0.40-second minimum, with the same warmup and settings.

| Backend | Main ns/op / CV | Pre-fix ns/op / CV | Fixed ns/op / CV | Speedup from pre-fix |
| --- | --- | --- | --- | --- |
| SCALAR | 21.97 / 9.5% | 25.20 / 1.9% | 22.07 / 6.4% | 1.14× |
| SSE2 | 13.28 / 5.3% | 13.69 / 5.8% | 13.76 / 1.5% | 1.00× |

The scalar fix is within 0.5% of main in the dedicated run. SSE2 differs by 0.5% from pre-fix Phase 4. Transform remains 2.67×–3.73× faster than main across the measured cases, including the 65,536-point batch. These follow-up measurements use GCC on Windows.

## Phase 5 batch mathematics

`Batch.h` exposes allocation-free operations on contiguous arrays. The public wrapper checks all span lengths and overlaps before passing valid spans to the backend. Range checks use ordered address differences divided by the element size, so they avoid overflowing the calculation of a byte end address. Each SIMD block loads both points before writing either result. Shared coefficients are captured before the first write. [Batch usage and contracts](BatchMath.md)

### Invariants and data layout

Shared point and vector calls prepare the same nine float-rounded scaled rotation coefficients as Phase 4, widen them once, and cache translation for points. Each element still accumulates X, then Y, then Z in double and does the final translation or positive-zero addition before narrowing. Shared rotation caches the quaternion components and squared length. It retains the double cross products and division order of the individual quaternion API, including the separate float overflow midpoint for rotation.

The arrays remain an array of structures. The SSE2 loop gathers named XYZ components from two adjacent Vec3 objects and transposes them into three registers holding `[x0,x1]`, `[y0,y1]`, and `[z0,z1]`. Each packed double instruction computes the same expression on both points. Packed narrowing uses an overflow mask before converting to floats, with distinct bounds for transform and quaternion results. The stores scatter the three float results to each Vec3. An odd tail runs through the scalar formula with the prepared coefficients. This width follows from the double intermediates. The register transposition and scatter are included in the timings.

Independent transforms have their own coefficients and inverse length at every index. Their public batch uses the scalar Phase 4 point kernel in both families. The SSE2 matrix batch instead reuses the existing packed product within each matrix pair. The full product preserves composition order, shear, and non-affine terms. Separate buffers increase traffic for pairwise work. A disjoint 65,536-matrix batch touches 12 MiB across two inputs and one output before accounting for cache effects. Shared Vec3 calls avoid the independent transform stream and keep their invariants in registers or on the stack.

### The five SSE2 phases

| Phase | Production selection |
| --- | --- |
| 1. Mat4 multiplication | SSE2 processes four columns in a row at a time. |
| 2. Vectors | SSE2 is used for selected transforms, Vec4 assignments, and Vec4 normalization. Scalar reductions and other operations kept the faster public paths found in Phase 2. |
| 3. Quaternions | SSE2 handles multiplication, normalization, and matrix conversion. Scalar handles the dot reduction and individual vector rotation. |
| 4. Transform | SSE2 handles matrix conversion and composition. Individual point and vector applications use the direct scalar formula, and checked inverse and normal policies are shared. |
| 5. Batches | SSE2 processes two objects at a time for shared point, vector, direction, and rotation batches. Pairwise matrices use the SSE2 per-object kernel. Independent transforms use scalar. |

The compile-time SCALAR configuration uses the scalar kernels throughout. AUTO selects the SSE2 family on the supported x64 targets and scalar on other targets.

### Generated code

In the MSVC x64 Release object, the shared SSE2 point and vector loops each use nine `mulpd`, nine `addpd`, and three `cvtpd2ps` instructions per two points. The rotation loop uses three `divpd` instructions per two vectors. Both shared transforms call inverse length before entering the loop. The rotation squared length is also computed ahead of the loop. The float overflow midpoint is an exact binary32 boundary expressed in double. The shared scalar and packed rotation hot loops inline the narrowing and contain no per-element calls. The invalid-rotation branch can copy the whole span with one `memmove`.

The x64 object has some loop stack traffic in shared transform and scalar rotation. The inspected packed rotation and SSE2 matrix loop bodies have no stack moves. Pairwise scalar point application still calls inverse length per element because each transform differs. The SSE2 matrix loop contains 16 `mulps` and 12 `addps` instructions per product. The batch wrapper and loop bodies contain no allocation calls or CPU feature dispatch.

### Phase 5 Release measurements

Windows x64, Ryzen 7 5800H, MSVC 19.38.33140.0 with `/O2 /Ob2 /DNDEBUG /fp:precise`, Balanced power plan, and Google Benchmark 1.9.4. Main `5de1097` was captured before production edits with the new per-element benchmark registrations. The reported comparison reran those binaries and alternated them with Phase 5 `e55af14` using forced SCALAR and SSE2. Each cell summarizes four single-threaded samples with a 0.08-second minimum and 0.025-second warmup. The direct kernels were randomly interleaved in the same SSE2 executable. The same deterministic inputs and output storage are used within each workload.

Each timing cell gives **median ns/element / million elements per second / ?s per batch / sample CV**. The public SSE2-family column includes validation. The ratio and percentage columns compare that public call with the main SSE2-family loop and the optimized direct scalar batch respectively.

| Operation | Elements | Main loop | Direct scalar | Direct SSE2 | Public SSE2 family | vs. loop | vs. scalar |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| TransformPointsShared | 16 | 56.54 / 17.7 / 0.90 / 9.4% | 14.99 / 66.7 / 0.24 / 7.4% | 10.90 / 91.8 / 0.17 / 10.2% | 11.15 / 89.7 / 0.18 / 2.6% | 5.07× / +80.3% | 1.34× / +25.6% |
| TransformPointsShared | 17 | 56.20 / 17.8 / 0.96 / 10.0% | 15.39 / 65.0 / 0.26 / 0.0% | 10.90 / 91.8 / 0.19 / 6.8% | 11.54 / 86.7 / 0.20 / 5.7% | 4.87× / +79.5% | 1.33× / +25.0% |
| TransformPointsShared | 256 | 51.09 / 19.6 / 13.08 / 0.0% | 13.62 / 73.4 / 3.49 / 6.5% | 7.24 / 138.2 / 1.85 / 6.8% | 7.24 / 138.2 / 1.85 / 10.9% | 7.06× / +85.8% | 1.88× / +46.9% |
| TransformPointsShared | 1,024 | 51.09 / 19.6 / 52.32 / 6.1% | 12.77 / 78.3 / 13.08 / 8.0% | 7.45 / 134.2 / 7.63 / 0.0% | 7.45 / 134.2 / 7.63 / 4.9% | 6.86× / +85.4% | 1.71× / +41.7% |
| TransformPointsShared | 16,384 | 51.75 / 19.3 / 847.87 / 4.5% | 13.30 / 75.2 / 217.92 / 0.0% | 7.42 / 134.7 / 121.60 / 0.0% | 7.70 / 129.9 / 126.17 / 4.2% | 6.72× / +85.1% | 1.73× / +42.1% |
| TransformPointsShared | 65,536 | 54.54 / 18.3 / 3,574.35 / 3.3% | 12.94 / 77.3 / 847.87 / 0.0% | 7.98 / 125.3 / 523.01 / 6.5% | 7.19 / 139.1 / 471.07 / 13.5% | 7.59× / +86.8% | 1.80× / +44.4% |
| TransformVectorsShared | 16 | 55.91 / 17.9 / 0.89 / 5.6% | 14.99 / 66.7 / 0.24 / 16.7% | 10.90 / 91.8 / 0.17 / 10.2% | 11.58 / 86.4 / 0.19 / 6.8% | 4.83× / +79.3% | 1.29× / +22.7% |
| TransformVectorsShared | 17 | 50.09 / 20.0 / 0.85 / 6.9% | 15.39 / 65.0 / 0.26 / 0.0% | 10.26 / 97.5 / 0.17 / 6.1% | 11.54 / 86.7 / 0.20 / 5.7% | 4.34× / +77.0% | 1.33× / +25.0% |
| TransformVectorsShared | 256 | 51.09 / 19.6 / 13.08 / 4.8% | 13.62 / 73.4 / 3.49 / 6.5% | 7.60 / 131.5 / 1.95 / 6.1% | 7.66 / 130.5 / 1.96 / 5.7% | 6.67× / +85.0% | 1.78× / +43.7% |
| TransformVectorsShared | 1,024 | 53.44 / 18.7 / 54.72 / 4.9% | 12.77 / 78.3 / 13.08 / 8.0% | 7.13 / 140.3 / 7.30 / 0.0% | 7.29 / 137.2 / 7.46 / 2.6% | 7.33× / +86.4% | 1.75× / +42.9% |
| TransformVectorsShared | 16,384 | 54.49 / 18.4 / 892.68 / 5.8% | 13.30 / 75.2 / 217.92 / 0.0% | 7.63 / 131.1 / 125.00 / 0.0% | 7.53 / 132.9 / 123.30 / 1.6% | 7.24× / +86.2% | 1.77× / +43.4% |
| TransformVectorsShared | 65,536 | 52.98 / 18.9 / 3,472.22 / 6.5% | 12.94 / 77.3 / 847.87 / 7.4% | 7.98 / 125.3 / 523.01 / 6.5% | 7.49 / 133.6 / 490.69 / 7.8% | 7.08× / +85.9% | 1.73× / +42.1% |
| TransformDirectionsShared | 16 | 35.42 / 28.2 / 0.57 / 25.3% | 19.96 / 50.1 / 0.32 / 0.0% | 13.62 / 73.4 / 0.22 / 4.9% | 15.10 / 66.2 / 0.24 / 0.8% | 2.35× / +57.4% | 1.32× / +24.4% |
| TransformDirectionsShared | 17 | 35.90 / 27.9 / 0.61 / 11.7% | 19.68 / 50.8 / 0.33 / 4.4% | 15.39 / 65.0 / 0.26 / 0.0% | 15.39 / 65.0 / 0.26 / 0.0% | 2.33× / +57.1% | 1.28× / +21.8% |
| TransformDirectionsShared | 256 | 31.89 / 31.4 / 8.16 / 18.6% | 20.44 / 48.9 / 5.23 / 6.1% | 12.77 / 78.3 / 3.27 / 9.5% | 11.88 / 84.2 / 3.04 / 18.3% | 2.68× / +62.7% | 1.72× / +41.9% |
| TransformDirectionsShared | 1,024 | 35.64 / 28.1 / 36.49 / 12.1% | 21.28 / 47.0 / 21.79 / 0.0% | 14.90 / 67.1 / 15.26 / 7.4% | 12.77 / 78.3 / 13.08 / 0.0% | 2.79× / +64.2% | 1.67× / +40.0% |
| TransformDirectionsShared | 16,384 | 34.63 / 28.9 / 567.39 / 15.3% | 20.33 / 49.2 / 333.09 / 10.5% | 13.86 / 72.1 / 227.11 / 7.7% | 13.01 / 76.8 / 213.21 / 6.9% | 2.66× / +62.4% | 1.56× / +36.0% |
| TransformDirectionsShared | 65,536 | 36.68 / 27.3 / 2,403.85 / 10.2% | 19.87 / 50.3 / 1,302.08 / 0.0% | 12.89 / 77.6 / 844.59 / 16.2% | 14.07 / 71.1 / 922.00 / 5.9% | 2.61× / +61.6% | 1.41× / +29.2% |
| RotateVectorsShared | 16 | 37.47 / 26.7 / 0.60 / 13.4% | 21.80 / 45.9 / 0.35 / 0.0% | 15.21 / 65.8 / 0.24 / 6.5% | 14.99 / 66.7 / 0.24 / 4.7% | 2.50× / +60.0% | 1.45× / +31.2% |
| RotateVectorsShared | 17 | 30.77 / 32.5 / 0.52 / 31.5% | 21.47 / 46.6 / 0.36 / 6.1% | 14.10 / 70.9 / 0.24 / 10.5% | 15.39 / 65.0 / 0.26 / 8.0% | 2.00× / +50.0% | 1.40× / +28.3% |
| RotateVectorsShared | 256 | 34.35 / 29.1 / 8.79 / 15.5% | 19.16 / 52.2 / 4.90 / 22.9% | 13.62 / 73.4 / 3.49 / 0.0% | 13.94 / 71.7 / 3.57 / 2.6% | 2.46× / +59.4% | 1.37× / +27.2% |
| RotateVectorsShared | 1,024 | 34.15 / 29.3 / 34.97 / 11.3% | 20.22 / 49.4 / 20.71 / 6.1% | 14.90 / 67.1 / 15.26 / 7.4% | 12.77 / 78.3 / 13.08 / 8.0% | 2.67× / +62.6% | 1.58× / +36.8% |
| RotateVectorsShared | 16,384 | 33.27 / 30.1 / 545.06 / 6.8% | 19.00 / 52.6 / 311.25 / 0.0% | 13.97 / 71.6 / 228.82 / 9.3% | 14.09 / 71.0 / 230.79 / 9.7% | 2.36× / +57.7% | 1.35× / +25.9% |
| RotateVectorsShared | 65,536 | 32.09 / 31.2 / 2,103.37 / 8.5% | 19.87 / 50.3 / 1,302.08 / 8.0% | 13.86 / 72.1 / 908.43 / 7.7% | 13.34 / 74.9 / 874.56 / 0.1% | 2.41× / +58.4% | 1.49× / +32.8% |
| TransformPointsPairwise | 16 | 49.37 / 20.3 / 0.79 / 25.7% | 51.32 / 19.5 / 0.82 / 5.7% | 53.22 / 18.8 / 0.85 / 0.0% | 54.50 / 18.4 / 0.87 / 7.4% | 0.91× / -10.4% | 0.94× / -6.2% |
| TransformPointsPairwise | 256 | 51.09 / 19.6 / 13.08 / 0.0% | 51.09 / 19.6 / 13.08 / 0.0% | 51.09 / 19.6 / 13.08 / 13.6% | 46.83 / 21.4 / 11.99 / 10.5% | 1.09× / +8.3% | 1.09× / +8.3% |
| TransformPointsPairwise | 1,024 | 51.09 / 19.6 / 52.32 / 0.0% | 51.09 / 19.6 / 52.32 / 8.7% | 51.10 / 19.6 / 52.32 / 0.0% | 51.10 / 19.6 / 52.32 / 0.0% | 1.00× / -0.0% | 1.00× / -0.0% |
| TransformPointsPairwise | 16,384 | 52.55 / 19.0 / 861.00 / 1.8% | 44.36 / 22.5 / 726.74 / 8.0% | 51.75 / 19.3 / 847.87 / 6.9% | 51.75 / 19.3 / 847.87 / 7.4% | 1.02× / +1.5% | 0.86× / -16.7% |
| TransformPointsPairwise | 65,536 | 49.67 / 20.1 / 3,255.21 / 7.7% | 46.36 / 21.6 / 3,038.19 / 6.9% | 49.09 / 20.4 / 3,216.91 / 7.4% | 49.67 / 20.1 / 3,255.21 / 7.7% | 1.00× / +0.0% | 0.93× / -7.1% |
| MultiplyMatricesPairwise | 16 | 12.16 / 82.2 / 0.19 / 5.5% | 30.41 / 32.9 / 0.49 / 11.8% | 9.54 / 104.9 / 0.15 / 7.4% | 10.77 / 92.8 / 0.17 / 10.0% | 1.13× / +11.4% | 2.82× / +64.6% |
| MultiplyMatricesPairwise | 256 | 12.77 / 78.3 / 3.27 / 17.2% | 33.57 / 29.8 / 8.59 / 10.5% | 8.91 / 112.2 / 2.28 / 12.4% | 8.94 / 111.8 / 2.29 / 6.7% | 1.43× / +30.0% | 3.75× / +73.4% |
| MultiplyMatricesPairwise | 1,024 | 12.62 / 79.2 / 12.92 / 24.6% | 31.94 / 31.3 / 32.70 / 9.5% | 9.92 / 100.8 / 10.16 / 8.9% | 8.91 / 112.2 / 9.12 / 9.3% | 1.42× / +29.4% | 3.58× / +72.1% |
| MultiplyMatricesPairwise | 16,384 | 13.16 / 76.0 / 215.56 / 11.0% | 33.27 / 30.1 / 545.06 / 0.0% | 9.31 / 107.4 / 152.55 / 6.9% | 9.98 / 100.2 / 163.44 / 7.7% | 1.32× / +24.2% | 3.33× / +70.0% |
| MultiplyMatricesPairwise | 65,536 | 14.31 / 69.9 / 937.50 / 8.2% | 31.46 / 31.8 / 2,061.63 / 6.1% | 11.09 / 90.2 / 726.74 / 13.3% | 9.70 / 103.1 / 635.90 / 7.4% | 1.47× / +32.2% | 3.24× / +69.2% |

At 65,536 elements the forced SCALAR public API measured the following against main SCALAR.

| Operation | Main SCALAR loop | Public SCALAR | Speedup and time reduction |
| --- | --- | --- | --- |
| TransformPointsShared | 50.07 / 20.0 / 3,281.25 / 6.7% | 13.14 / 76.1 / 861.00 / 16.3% | 3.81× / +73.8% |
| TransformVectorsShared | 47.02 / 21.3 / 3,081.60 / 6.0% | 12.50 / 80.0 / 819.49 / 27.3% | 3.76× / +73.4% |
| TransformDirectionsShared | 38.08 / 26.3 / 2,495.66 / 8.5% | 18.28 / 54.7 / 1,197.92 / 30.0% | 2.08× / +52.0% |
| RotateVectorsShared | 36.55 / 27.4 / 2,395.50 / 4.9% | 16.05 / 62.3 / 1,052.07 / 36.7% | 2.28× / +56.1% |
| TransformPointsPairwise | 52.98 / 18.9 / 3,472.22 / 10.2% | 38.08 / 26.3 / 2,495.66 / 29.7% | 1.39× / +28.1% |
| MultiplyMatricesPairwise | 34.90 / 28.7 / 2,287.33 / 6.9% | 31.46 / 31.8 / 2,061.63 / 28.0% | 1.11× / +9.9% |

Shared points and vectors have the largest speedups because coefficient construction is amortized and the two elements share packed arithmetic. Shared rotations also eliminate repeated squared-length work. The pairwise point results show no consistent advantage for the packed candidate, and the public batch provides the validated span contract at about the existing loop cost in the SSE2 family. The matrix public batch improves over the main SSE2 loop by inlining the existing packed matrix kernel. These timings describe one Windows x64 system. Some samples had high CV, especially in the forced scalar public run. Small differences between the public and direct timings reflect variation across runs.

Pairwise quaternion products and Vec3, Vec4, and quaternion normalization were screened with the existing public and direct kernel benchmarks on main. Direct kernel timings expose call overhead and backend differences, but every element still requires its own product or inverse length. The Phase 5 API covers the shared invariants and the measured point and matrix batch workloads.

### Existing public kernel checks

These timings use matching backend pairs from the same alternating session. Entries give median ns/op and sample CV. The original independent TransformPoints benchmark is included.

| Public operation | Main SCALAR | Phase 5 SCALAR | Main SSE2 | Phase 5 SSE2 | SCALAR ratio and time reduction | SSE2 ratio and time reduction |
| --- | --- | --- | --- | --- | --- | --- |
| Mat4/Multiply | 34.14 / 13.4% | 33.66 / 8.2% | 12.35 / 14.2% | 13.07 / 11.9% | 1.01× / +1.4% | 0.95× / -5.8% |
| Vec4/Transform | 15.21 / 6.4% | 15.87 / 32.9% | 4.76 / 32.2% | 4.60 / 10.1% | 0.96× / -4.4% | 1.04× / +3.4% |
| Quat/Multiply | 22.14 / 8.9% | 22.14 / 8.9% | 13.30 / 6.9% | 14.25 / 17.2% | 1.00× / +0.0% | 0.93× / -7.1% |
| Quat/ToMatrix | 40.87 / 0.0% | 40.87 / 8.7% | 31.72 / 27.3% | 30.65 / 5.4% | 1.00× / +0.0% | 1.03× / +3.4% |
| Quat/RotateVector | 32.36 / 6.1% | 28.95 / 30.8% | 33.26 / 18.6% | 30.65 / 11.8% | 1.12× / +10.5% | 1.09× / +7.8% |
| Transform/ToMatrix | 49.89 / 5.7% | 55.76 / 8.2% | 39.17 / 8.5% | 38.01 / 6.5% | 0.89× / -11.8% | 1.03× / +2.9% |
| Transform/Point | 49.98 / 6.9% | 52.27 / 27.8% | 53.38 / 2.4% | 49.89 / 0.0% | 0.96× / -4.6% | 1.07× / +6.5% |
| Transform/Vector | 54.50 / 5.5% | 47.68 / 23.0% | 52.27 / 12.3% | 54.50 / 3.6% | 1.14× / +12.5% | 0.96× / -4.3% |
| Transform/Compose | 102.18 / 12.5% | 114.04 / 4.9% | 80.78 / 25.0% | 85.53 / 11.8% | 0.90× / -11.6% | 0.94× / -5.9% |
| Batch/TransformPoints/65536 | 52.98 / 0.0% | 52.98 / 20.7% | 52.98 / 6.5% | 56.66 / 7.1% | 1.00× / +0.0% | 0.94× / -6.9% |

The scalar matrix conversion and composition benchmarks varied in the mixed run. Their main and Phase 5 MSVC disassemblies match, as do scalar Transform point and vector application and scalar quaternion matrix conversion. The individual quaternion rotation body changes because the overflow narrowing now inlines.

A focused scalar rerun alternated main and Phase 5 with eight samples per case, a 0.28-second minimum, and a 0.06-second warmup. It measured the following median ns/op and CV.

| Operation | Main SCALAR | Phase 5 SCALAR | Speedup |
| --- | --- | --- | --- |
| Quat/RotateVector | 32.89 / 5.9% | 28.90 / 1.9% | 1.14× |
| Quat/ToMatrix | 38.93 / 0.0% | 38.93 / 0.0% | 1.00× |
| Transform/Compose | 107.05 / 1.6% | 110.45 / 2.6% | 0.97× |
| Transform/ToMatrix | 52.55 / 2.4% | 50.60 / 5.5% | 1.04× |

### Phase 5 validation

All 326 Math tests passed in each forced x64 Release build. The four batch cases cover empty and odd spans, exact aliases, partial overlaps and unchanged outputs on failure, shared and independent inputs, poisoned Vec3 padding, and equivalence to the individual operations. AUTO built the math library on x64 using SSE2 and on Win32 using scalar. The x64 AUTO benchmark executable passed seven DirectXMath and seven GLM comparison checks. Its full JSON and CSV exports each contain all 298 registrations, retain all 162 preexisting names, and include both performance counters.
