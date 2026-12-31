# Math SIMD phase 1

Arcspan selects an internal kernel for `Mat4::operator*` at compile time. `operator*=` uses the same product before assigning to its left operand, so `a *= b` and `a *= a` support aliasing. The public signatures and value layouts stay the same. On the checked builds, `Vec3`, `Vec4`, and `Quat` are 16 bytes with 16-byte alignment, and `Mat4` is 64 bytes with 16-byte alignment.

## Backend selection

| `ARCSPAN_MATH_BACKEND` | Behavior |
| --- | --- |
| `AUTO` | Selects SSE2 when the target compiler can compile SSE2 intrinsics for x86-64. Otherwise selects scalar. This is the default. |
| `SCALAR` | Selects the original scalar formulas, with the normal compiler optimizations. |
| `SSE2` | Selects SSE2 and fails configuration if the target cannot compile it. |

SSE2 is an x86-64 baseline and gives four single-precision lanes per register. Arcspan checks compiler target macros and compiles an intrinsic in a static-library probe. The check uses the configured target and requires no target executable. The `Arcspan Mat4 backend` line identifies the resolved choice. `ArcspanMath` receives its selection as a private compile definition, and `MathBackend.h` resolves the name of the kernel at compile time.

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

The three packed additions accumulate in the same left-to-right order as the scalar expression. Each multiplication and addition uses float precision. The implementation handles all four rows and columns, including the projective row and column. The focused tests compare finite fixtures against a double dot product with a roundoff bound scaled by the absolute terms. Losing significant digits in an ill-conditioned float dot product remains possible.

## Representation and extension

The scalar kernel retains the sixteen original expressions and accesses the original float members through a private friend. The SSE2 kernel uses `std::bit_cast` to read and write a four-register row representation. Compile-time checks enforce a standard-layout, trivially copyable matrix containing sixteen 32-bit floats, and the register representation occupies the same 64 bytes. This respects the lifetime and representation of the separately declared float members. Both kernels return a value, so assignment occurs after the product's input reads.

The private source headers also let the targeted tests and benchmarks call both kernels in the same binary on supported targets. For a future operation, keep the scalar reference next to the optimized kernel, preserve the public value representation, add deterministic comparison tests, and register direct as well as public-API benchmarks where they answer different performance questions. Additional instruction sets can add a private kernel and an explicit compiler-target check at the existing selection point.
