# Arcspan Engine math library

## 1. Overview and design goals

`Arcspan::Math` supplies scalar C++23 vector, matrix, and transform operations for engine code. The implementation uses the C++ standard library and can be compiled independently of Windows, DirectX, the graphics device, and the tests. The scalar algorithms establish the behavior that a future optimized backend should match. The PA2 migration retains its attribution notices.

## 2. Architecture

| Location | Responsibility |
| --- | --- |
| `Engine/Core/Math/Include/Arcspan/Math.h` | Public umbrella header |
| `Engine/Core/Math/Include/Arcspan/Math/` | Individual type and utility headers |
| `Engine/Core/Math/Source/` | Scalar implementations and private inversion and normalization helpers |
| `Tests/Core/Math/` | Standalone runner and individually registered CTest cases |

`Vec2`, `Vec3`, and `Vec4` store float components. `Mat3` handles three-dimensional linear operations, while `Mat4` also handles homogeneous transforms. `Rot`, `Scale`, and `Trans` initialize specialized `Mat4` values. `Quat` represents rotations, composes and interpolates them, and converts to and from rotation matrices. `Transform` holds local translation, rotation, and scale. `Vec3App` provides interpolation, `Trig` wraps scalar trig functions, and `Util` implements absolute comparisons. `Mat4Proxy` is an empty compatibility type. See the [quaternion engineering guide](Quaternion.md), [Transform mathematics](Transform.md), and the [Scene hierarchy guide](Scene.md).

Camera view and projection builders, viewport conversion, planes, rays, and frustum classification are documented in the [camera](Camera.md), [projection](Projection.md), and [frustum](Frustum.md) guides.

```mermaid
classDiagram
    Mat4 <|-- Rot
    Mat4 <|-- Scale
    Mat4 <|-- Trans
    Mat4 ..> Vec4 : rows
    Mat3 ..> Vec3 : rows
    Vec3 ..> Vec3Proxy : length
    Vec3App ..> Vec3 : interpolation
    Quat ..> Vec3 : rotates
    Quat ..> Mat4 : matrix conversion
    Quat ..> Rot : rotation adapter
    Transform *-- Vec3 : position and scale
    Transform *-- Quat : rotation
    Transform ..> Mat4 : conversion and composition
    Vec2 ..> Util : component comparisons
```

Link a consumer with `target_link_libraries(MyTarget PRIVATE Arcspan::Math)` and include `<Arcspan/Math.h>` or a specific header such as `<Arcspan/Math/Vec3.h>`. The CMake target supplies the include directory and C++23 requirement.

## 3. Mathematical conventions

Matrices are stored row-major. Vectors multiply on the left. For row vector $v$, output component $j$ of $vM$ is $\sum_i v_i M_{ij}$. Consequently, $v(AB)=(vA)B$. To scale, rotate, then translate, use `Scale(...) * Rot(...) * Trans(...)`.

Translation sits in `m12`, `m13`, and `m14`, the first three entries of the last row. The fourth component of a homogeneous vector controls translation. A point uses $w=1$ and a direction uses $w=0$. For an affine matrix with linear block $L$ and translation row $t$, the output is $(vL+wt,w)$.

Cross products and positive rotations follow the right-hand rule in the scalar math convention. Positive quarter-turns send $+X$ to $+Y$ around $+Z$, $+Y$ to $+Z$ around $+X$, and $+Z$ to $+X$ around $+Y$. Orientation maps the local $+Z$ axis to the supplied forward direction. The camera and projection API uses +Z-forward left-handed view space and DirectX-style NDC depth in [0,1]. Shader matrix upload conventions remain a renderer integration decision.

Rotation inputs and `getAngle()` use radians. Convert degrees with `degrees * MATH_PI_180` and radians with `radians * MATH_180_PI`.

## 4. Memory layout

The x64 sizes and alignments below are checked at compile time in the math tests. The static utility classes have no instance data and no per-object mathematical state.

| Type | sizeof | alignof | Stored values |
| --- | ---: | ---: | --- |
| `Vec2` | 8 | 4 | XY floats with no padding |
| `Vec3` | 16 | 16 | XYZ floats followed by four bytes of padding |
| `Vec4` | 16 | 16 | XYZW floats |
| `Quat` | 16 | 16 | Imaginary XYZ followed by real W, with no padding |
| `Transform` | 48 | 16 | Position Vec3, rotation Quat, and scale Vec3 |
| `Mat3` | 64 | 16 | Sixteen float slots. The logical 3×3 uses the top-left block. |
| `Mat4`, `Rot`, `Scale`, `Trans` | 64 | 16 | Sixteen row-major floats. Derived types add no fields. |
| `Vec3Proxy` | 12 | 4 | Three floats |
| `Vec4Proxy` | 16 | 4 | Four floats |
| `Mat4Proxy`, `Vec3App`, `Trig`, `Util` | 1 | 1 | Empty types |

```text
Vec2  [ x | y ]
Vec3  [ x | y | z | padding ]
Vec4  [ x | y | z | w       ]
Quat  [ x | y | z | w       ]

Mat4             Mat3
[ m0  m1  m2  m3 ]       [ m0  m1  m2  -- ]
[ m4  m5  m6  m7 ]       [ m4  m5  m6  -- ]
[ m8  m9 m10 m11 ]       [ m8  m9 m10  -- ]
[m12 m13 m14 m15 ]       [ --  --  --  -- ]
```

The unused `Mat3` slots are float members rather than C++ padding. Three-dimensional operations use only the logical block. For example, constructing a `Mat3` from a `Mat4` copies all slots, whereas a computed inverse publishes only the logical block and initializes the other slots to zero. Use the public accessors and row APIs for the logical elements. The alignment is suitable for arrays of 16-byte-aligned values and future 128-bit operations. It supplies neither a usable fourth component for `Vec3` nor a 32-byte alignment guarantee.

## 5. Vectors

`Vec2` is the packed two-float type for texture coordinates, input, screen positions and vertex attributes. It uses the same X/Y enum access as `Vec3` and a float return from `len()`. Its scalar cross product is $a_xb_y-a_yb_x$, the signed area of the parallelogram. Its unsigned angle is $\operatorname{atan2}(|a\times b|,a\cdot b)$. It checks zero and non-finite inputs before calculating the angle, and returns zero for an undefined angle. Double intermediates protect normalization and the angle calculation across the finite float range. `lenSqr()`, `distance()` and `distanceSqr()` return floats, so results beyond float range produce infinity. `Vec2::Lerp(a,b,t)` preserves the exact inputs at zero and one, and extrapolates for finite values outside that range.

Addition, subtraction, and scalar multiplication are componentwise. The dot product is $a\cdot b=\sum_i a_i b_i$. Its symmetry is useful for testing, and $\|a\|=\sqrt{a\cdot a}$. The 3D cross product follows

$$
a\times b = (a_y b_z-a_z b_y,\ a_z b_x-a_x b_z,\ a_x b_y-a_y b_x).
$$

Its result is perpendicular to both inputs. The ordinary arithmetic and length APIs retain their float range. `Vec3::len()` returns a `Vec3Proxy` that converts to a float magnitude and compares squared lengths directly. `Vec4::len()` returns a float. The public `Vec4Proxy` is a separate compatibility type. Multiplication between two proxies multiplies magnitudes.

Normalization divides by the length. `getNorm()` calculates one reciprocal square root in double and applies it to all components. `norm()` assigns that result in place and returns the vector by reference. A zero or non-finite input gives a zero vector. A finite nonzero input can be normalized even when its squared magnitude would underflow or overflow in float.

`Vec3::getAngle()` evaluates

$$
\theta = \operatorname{atan2}(\sin\theta,\cos\theta),\quad
\sin\theta=\frac{\|a\times b\|}{\|a\|\|b\|},\qquad
\cos\theta=\frac{a\cdot b}{\|a\|\|b\|}.
$$

The cosine is clamped to $[-1,1]$. Double arithmetic protects the magnitude range, and using the cross product preserves small angles when the cosine rounds to 1. An undefined angle involving zero or non-finite input returns zero radians.

`Vec3App::Lerp(out,a,b,t)` evaluates $(1-t)a+tb$. A slider with $t=0.25$ moves a quarter of the way from $a$ to $b$. Values outside $[0,1]$ extrapolate. `LerpArray` applies the same calculation to paired arrays.

## 6. Matrices and inversion

Matrix entries multiply as $(AB)_{ij}=\sum_k A_{ik}B_{kj}$. Transposition swaps row and column indices. `getT()` returns a value and `T()` transposes in place. The `Identity` constructor creates a matrix with ones on the logical diagonal. The determinant measures signed volume scaling, and a zero determinant in exact arithmetic implies that the matrix has no inverse. The float `det()` API is useful for inspection, and checked inversion makes its own stability decision.

`tryInverse(Mat3&)` and `tryInverse(Mat4&)` return a Boolean and are `noexcept`. Inversion uses double-precision Gauss–Jordan elimination on a small stack-allocated augmented matrix. It divides each row by its largest absolute entry, then does the same for each column. If $B=R^{-1}AC^{-1}$ is the resulting matrix, it recovers $A^{-1}=C^{-1}B^{-1}R^{-1}$. At each column it swaps in the largest available pivot. A pivot at or below eight float machine epsilons after scaling is treated as numerically singular. This is a conservative pivot rule for float output, with no full condition-number estimate.

For example, `Scale(0.01f, 0.01f, 0.01f)` has determinant near $10^{-6}$, yet its normalized pivots are 1 and its inverse scales by 100. An affine translation by $(2,-3,4)$ inverts to translation by $(-2,3,-4)$. Two nearly identical rows can leave an extremely small pivot after elimination even when each row originally had entries near 1. This is why a fixed absolute determinant threshold misclassifies otherwise usable transforms.

Output is assigned only after a complete inverse fits in finite float components. Failure leaves the destination unchanged, including when it aliases the input. `getInv()` returns the inverse or throws `std::domain_error`. `inv()` replaces the receiver on success and throws the same exception on failure with the receiver unchanged.

## 7. Transformations

`Transform` provides point, vector, direction and checked normal transformations. Its matrix applies scale, rotation, then translation. `Transform::Compose(local,parent)` preserves shear by returning the full product of local and parent matrices. Checked decomposition rejects matrices outside the TRS representation and preserves the output on failure. [Transform mathematics](Transform.md)

Quaternion composition follows the matrix order. `a * b` applies `a` first and `b` second, and is implemented as the reversed Hamilton product. `Quat::Nlerp` and `Quat::Slerp` use the original components in a double-precision dot product to select the shortest arc. At an exact physical half-turn, the supplied destination sign breaks the tie. `Quat::rotate()` divides the double-precision rotation correction by the quaternion's squared length to preserve accuracy for large finite vectors. See the [quaternion guide](Quaternion.md) for the formulas and numerical details.

- `Trans(tx,ty,tz)` applies a translation. `Scale(sx,sy,sz)` applies per-axis scaling. A single negative scale reflects handedness.
- `Rot(Rot1::Z, angle)` applies a principal-axis rotation. The six `Rot3` modes select application order. For example, `Rot3::ZXY` applies Z, X, then Y, with angle arguments still in X, Y, Z order.
- `Rot(Axis::AxisAngle, axis, angle)` normalizes a finite nonzero axis and uses the row-vector form of Rodrigues' formula. `Axis::UnitAxisAngle` requires a length within eight float machine epsilons of one and re-normalizes to correct rounding. Invalid inputs give identity.
- For orientation, normalize forward $f$ and compute an initial right vector $r_0=\operatorname{normalize}(\widehat{up}\times f)$, using the fallback axis when needed. Compute corrected up as $u=\operatorname{normalize}(f\times r_0)$ and rebuild right as $r=\operatorname{normalize}(u\times f)$. When up and forward are nearly collinear, cancellation in the first cross product can leave $r_0$ with a component along forward. The final cross product uses perpendicular unit vectors and removes that error. The local-to-world rows are $r,u,f$, so $r\times u=f$ and the determinant is approximately $+1$. World-to-local is its transpose. These matrices orient directions and contain zero translation. To place a game object or a camera pose in world space, follow the orientation with a translation. An inverse of that full pose also undoes its translation.
- `Rot(const Mat4&)` copies every component, including matrices containing scale, shear, or translation. Use `isRotation()` when the caller requires a pure rotation. This checks an orthonormal upper 3×3 with determinant near $+1$, zero translation, and a valid homogeneous row and column.

## 8. Floating-point and errors

| Operation | Rule |
| --- | --- |
| Matrix and vector comparisons | Absolute `MATH_TOLERANCE` of `0.001f` by default. Pass an operation-appropriate tolerance explicitly when needed. |
| Pure rotation | Applies the requested absolute tolerance to the determinant, orthonormality, and homogeneous terms. A negative or non-finite tolerance fails. |
| Normalization | Uses zero and finiteness checks on a double squared magnitude. |
| Angle | An undefined angle from zero or non-finite input returns zero, the same numeric value as parallel directions. |
| Axis and Euler rotations | Zero/non-finite axis, invalid unit-axis length, invalid rotation mode, or non-finite angle gives identity. |
| Orientation | Zero/non-finite forward or invalid mode gives identity. Zero/non-finite up, or a cross product with length at most 32 float machine epsilons after normalizing the inputs, selects the cardinal axis least aligned with forward. Ties prefer X, then Y, then Z. |
| Inversion | A non-finite input, a zero row or column, a rejected pivot, or an out-of-range inverse fails. Checked failure preserves output. The wrappers throw. |

Absolute error is meaningful against zeros and unit-length constraints. Relative error scales with the magnitudes being compared. The numerical tests use a combined bound $|a-b|\le\epsilon_{abs}+\epsilon_{rel}\max(|a|,|b|)$ for scalar checks where both terms matter. A single epsilon cannot answer whether a vector is zero, whether two nearby orientations are distinguishable, and whether an equilibrated inversion pivot can safely yield a float result. Basic arithmetic APIs retain normal floating-point propagation for non-finite values.

## 9. Public API example

Compile this with C++23 and link `Arcspan::Math`.

```cpp
#include <Arcspan/Math.h>

int main()
{
    using namespace Arcspan::Math;

    const Vec2 uv = Vec2::Lerp(Vec2(), Vec2(1.0f, 1.0f), 0.25f);
    if (!uv.isEqual(Vec2(0.25f, 0.25f), 0.0f))
        return 4;

    const Vec3 start(1.0f, 2.0f, 3.0f);
    const Vec3 destination(5.0f, 2.0f, 3.0f);
    Vec3 animated;
    Vec3App::Lerp(animated, start, destination, 0.25f);

    const Rot facing(Orient::LocalToWorld, Vec3(0.0f, 1.0f, 1.0f), Vec3(0.0f, 1.0f, 0.0f));
    const Quat spin = Quat::Slerp(Quat(Identity), Quat(Rot1::Y, MATH_PI2), 0.5f);
    const Mat4 model = Scale(2.0f, 1.0f, 1.0f) * spin.toMatrix() * facing * Trans(animated);
    const Vec4 point(1.0f, 0.0f, 0.0f, 1.0f);
    const Vec4 direction(1.0f, 0.0f, 0.0f, 0.0f);
    const Vec4 worldPoint = point * model;
    const Vec4 worldDirection = direction * model;

    Mat4 inverse;
    if (!model.tryInverse(inverse))
        return 1;
    if (!(worldPoint * inverse).isEqual(point) || !(worldDirection * inverse).isEqual(direction))
        return 2;

    const Mat4 flattened = Scale(1.0f, 0.0f, 1.0f);
    Mat4 output(Identity);
    if (flattened.tryInverse(output) || !output.isIdentity())
        return 3;
    return 0;
}
```

## 10. Testing and validation

From the repository root, with the Visual Studio C++ tools and Windows SDK installed:

```powershell
cmake -S . -B build/math -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON -DCMAKE_CXX_FLAGS="/W4 /EHsc"
cmake --build build/math --config Debug
ctest --test-dir build/math -C Debug -R '^Math[.]' --output-on-failure
cmake --build build/math --config Release
ctest --test-dir build/math -C Release --output-on-failure
```

Build only the library with `--target ArcspanMath`. Build `ArcspanMathTests` or `ArcspanSceneTests` for the standalone test executables. The runner accepts one case name, and CMake registers the test declarations as individual `Math.*` and `Scene.*` entries. Compile-time checks verify the public value layouts, including the offsets in `Transform`.

The numerical cases include 10,000-sample runs for `Vec2` geometry, quaternion arithmetic, quaternion rotations and quaternion interpolation. A separate 10,000-pair run checks both interpolators near physical half-turns against a double-precision midpoint reference. Regression cases cover the hemisphere sign and vector rotation at the finite float boundary. The 10,000-sample cases for well-conditioned matrices, orientations and nearly collinear inputs continue to run.

### Camera and frustum precision

The camera cases retain the earlier 10,000-sample projection/round-trip run and 10,000-sample mixed ray run. On MSVC x64 Debug the maximum screen errors were 0.000142778 and 0.0000954022 pixels for normal and large translations. The corresponding maximum world round-trip errors were 0.0000335281 and 0 units. The maximum mixed-ray angular errors were 8.81823e−8 and 9.11495e−8 radians. Exact float round trips at large translations reflect the coarser world coordinate spacing.

The expanded frustum run uses 120,000 points concentrated around the six clipping boundaries, with independently sampled projection type, depth mode, side, rotation and translation group. Finite depth ratios, field of view, aspect ratio, asymmetric extent and offset vary independently of the pose. The physical oracle applies the inverse quaternion in double to the representable world input, then tests the analytical local extents and depth interval. The float clip oracle narrows that local position and applies the actual rounded projection and float clip comparisons. Both oracles and the world input are identical before and after.

| Frustum measure | PR head `48df92f` | Corrected |
| --- | ---: | ---: |
| Physical false negatives | 11 | 0 |
| Float clip false negatives | 15 | 0 |
| Physical false positives | 47,542 | 37,431 |
| Float clip false positives | 41,274 | 31,159 |
| Outside both references and retained | 40,127 | 30,010 |

These are boundary-stress counts. The two reference volumes can disagree, so a sample retained correctly against one can count as a false positive against the other. The outside-both count measures the additional retention and fell by 25.2%. The corrected run had zero false negatives in every group. Eye magnitude is the maximum sampled absolute value in each of the three translation components.

| Projection | Eye magnitude | Samples | Before FN physical/clip | Physical FP before → after | Clip FP before → after | Outside both before → after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Centered finite | 0 | 5942 | 0/0 | 1548 → 1400 | 885 → 737 | 750 → 602 |
| Centered finite | 10 | 6084 | 0/0 | 1950 → 1534 | 1478 → 1062 | 1380 → 964 |
| Centered finite | 1e4 | 6036 | 0/0 | 2550 → 1724 | 2362 → 1536 | 2320 → 1494 |
| Centered finite | 1e8 | 5922 | 0/0 | 4110 → 3362 | 4051 → 3303 | 4036 → 3288 |
| Centered infinite | 0 | 5983 | 0/1 | 1541 → 1398 | 796 → 652 | 750 → 606 |
| Centered infinite | 10 | 6039 | 1/2 | 1804 → 1507 | 1282 → 984 | 1224 → 926 |
| Centered infinite | 1e4 | 5964 | 0/0 | 2175 → 1568 | 1961 → 1354 | 1926 → 1319 |
| Centered infinite | 1e8 | 6079 | 0/0 | 3520 → 2555 | 3488 → 2523 | 3487 → 2522 |
| Off-center finite | 0 | 6041 | 2/3 | 1672 → 1552 | 1304 → 1183 | 1134 → 1012 |
| Off-center finite | 10 | 5954 | 0/0 | 1996 → 1713 | 1577 → 1294 | 1471 → 1188 |
| Off-center finite | 1e4 | 6091 | 0/0 | 2526 → 1815 | 2342 → 1631 | 2300 → 1589 |
| Off-center finite | 1e8 | 5973 | 0/0 | 4079 → 2908 | 4022 → 2851 | 4002 → 2831 |
| Off-center infinite | 0 | 5970 | 2/2 | 1679 → 1531 | 1237 → 1089 | 1168 → 1020 |
| Off-center infinite | 10 | 5953 | 0/1 | 1896 → 1743 | 1487 → 1333 | 1396 → 1242 |
| Off-center infinite | 1e4 | 6044 | 0/0 | 2213 → 1686 | 2007 → 1480 | 1956 → 1429 |
| Off-center infinite | 1e8 | 6103 | 0/0 | 3373 → 2310 | 3359 → 2296 | 3351 → 2288 |
| Orthographic | 0 | 5972 | 2/3 | 1259 → 1080 | 863 → 683 | 778 → 598 |
| Orthographic | 10 | 6002 | 4/3 | 1734 → 1544 | 1072 → 883 | 1010 → 820 |
| Orthographic | 1e4 | 6000 | 0/0 | 2430 → 1839 | 2232 → 1641 | 2219 → 1628 |
| Orthographic | 1e8 | 5848 | 0/0 | 3487 → 2662 | 3469 → 2644 | 3469 → 2644 |

The orthographic ray run uses 120,000 independent samples spanning both depth modes, signed near coordinates, long depth ranges, asymmetric extents, random poses and viewport offsets. It includes extrapolated screen positions and one-ULP depth intervals. The oracle interpolates in double and rotates with quaternion products. Each origin component is checked against half of its float spacing plus the bound from the stored rotation and double arithmetic. The table reports Euclidean origin error in world units and angular error in radians. Maximum angles were identical before and after. The largest corrected origin error was 6.5950275 units in the $10^8$ eye group, where the three world-space float components can each round by up to four units.

| Orthographic depth | Eye magnitude | Samples | Max origin before → after | Max angle | Origin bound failures before → after |
| --- | ---: | ---: | ---: | ---: | ---: |
| Standard | 0 | 14980 | 0.0277281722 → 0.0195629085 | 4.55286949e-08 | 3392 → 0 |
| Standard | 10 | 15166 | 0.0280730374 → 0.0239824321 | 4.54894422e-08 | 2995 → 0 |
| Standard | 1e4 | 14896 | 0.021470505 → 0.0197194085 | 4.9254177e-08 | 922 → 0 |
| Standard | 1e8 | 14961 | 6.5950275 → 6.5950275 | 4.78163882e-08 | 0 → 0 |
| Reverse-Z | 0 | 15042 | 0.901382446 → 0.0160500608 | 5.18741025e-08 | 9159 → 0 |
| Reverse-Z | 10 | 14890 | 1.23754048 → 0.0169647878 | 4.52706732e-08 | 8761 → 0 |
| Reverse-Z | 1e4 | 14866 | 1.35899088 → 0.0151529677 | 4.83934582e-08 | 5172 → 0 |
| Reverse-Z | 1e8 | 15199 | 6.58450343 → 6.58450343 | 4.43217639e-08 | 117 → 0 |

### Build verification

All 469 cases passed on Windows x64 in MSVC 19.38 Debug and Release, MSVC AddressSanitizer Release, and Clang 17 UndefinedBehaviorSanitizer Release. This includes 311 Math, 42 Scene, 67 Memory and 49 FileSystem cases. The MSVC builds report the existing Vec3 padding warning. The ASan build also reports advisories about missing debug information.

All 31 Math and Scene public headers compiled independently. Seven C++ examples across the math, camera, frustum and projection guides compiled and ran. A Debug CRT allocation hook counted zero allocations across 400 dirty and 40,000 cached perspective and orthographic camera query sequences. The measured size/alignment pairs in bytes are Camera 688/16, Frustum 208/16, Plane 32/16 and Ray 32/16.

## 11. SIMD and future optimization

For camera queries, measure frustum construction on a dirty cache separately from copies of a clean frustum and from repeated point or volume classification. The scalar frustum computes its bounds and outward rounding during construction, and evaluates the eye-relative error during classification. Preserve both reference volumes when evaluating changes in arithmetic order, including float clip evaluation at the boundary.

Phase 1 selects an internal scalar or SSE2 implementation of `Mat4` multiplication at compile time. The scalar formulas remain the correctness reference. The SSE2 kernel computes all four output columns in parallel and preserves the scalar accumulation order. See the backend configuration, layout guarantees, and matrix measurements. [Math SIMD](MathSIMD.md)

Phase 2 evaluates packed Vec3 and Vec4 kernels behind the same compile-time selection. Vec3's fourth register lane is explicitly zero, and its in-place operators store only the three float components. Vec4 keeps all four components. Length still uses its original float contract, and normalization computes the inverse length in double to cover the finite float range. [Vector kernel design](MathSIMD.md#phase-2-vector-kernels)

A 16-byte value layout supplies no 32-byte alignment guarantee. Measure throughput, latency, and numerical error with the same inputs before extending backend coverage. [Math benchmarks](MathBenchmarks.md)

## 12. Future extensions

Potential additions include a broader bounding-volume library and skeletal animation using the quaternion and transform APIs. Renderer integration and SIMD implementations belong in separate changes.
