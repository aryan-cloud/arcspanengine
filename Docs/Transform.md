# Transform mathematics

[Scalar math guide](Math.md) | [Quaternion guide](Quaternion.md) | [Scene hierarchy](Scene.md)

## The value type

<code>Arcspan::Math::Transform</code> stores a translation, a quaternion rotation, and scale along the three local axes. The default and explicit identity constructors give zero translation, identity rotation, and unit scale. The public <code>position</code>, <code>rotation</code>, and <code>scale</code> members belong to a value. There are no caches, parent links, or heap allocations. Link <code>Arcspan::Math</code> and include <code>&lt;Arcspan/Math/Transform.h&gt;</code> or the math umbrella header.

| Field | Offset | Bytes |
| --- | ---: | ---: |
| <code>position</code> | 0 | 16 |
| <code>rotation</code> | 16 | 16 |
| <code>scale</code> | 32 | 16 |

The type is 48 bytes with 16-byte alignment on x64, standard-layout, and trivially copyable. Each <code>Vec3</code> has a four-byte padding lane. The quaternion uses all four float components. The test build verifies offsets and traits.

## Row-vector TRS

Arcspan stores matrices row-major and multiplies row vectors on the left. For scale $S$, rotation $R$, and translation $T$, the matrix is $M=SRT$. <code>toMatrix()</code> constructs this directly by scaling the three rotation rows and placing translation in the fourth row. The homogeneous column is $(0,0,0,1)^T$.

- <code>transformPoint(p)</code> applies scale, rotation, and translation. For a row vector it computes $p S R+t$, equivalent to multiplying $(p,1)$ by $M$.
- <code>transformVector(v)</code> applies $v S R$. For example, a displacement or tangent has homogeneous coordinate zero.
- <code>transformDirection(d)</code> applies only $dR$. This preserves the direction's original length up to float rounding. A local facing direction normally uses this operation.
- <code>tryTransformNormal(n,out)</code> applies $n(SR)^{-T}=nS^{-1}R$ and normalizes the result. A tangent transformed by $SR$ stays perpendicular to the corresponding transformed normal. Divide the components by scale in double and normalize before narrowing to float, so very small finite scale and large finite inputs can be handled together.

With scale $(2,-3,5)$, positive 90-degree rotation around Z, and translation $(10,-2,4)$, local $+X$ maps to point $(10,0,4)$, displacement $(0,2,0)$, or direction $(0,1,0)$ depending on the operation. Uniform scale preserves angles between ordinary vectors. Nonuniform scale can change those angles, and an odd number of negative axes reflects the basis. Negative scales participate in the normal calculation with their signs intact.

The quaternion rotation operations inherit the math library's policy. Finite nonzero quaternions are normalized for rotation, and an invalid quaternion evaluates as identity for unchecked matrix or direction operations. Checked Transform operations additionally reject any non-finite stored component. A finite zero quaternion still uses the identity rotation fallback when evaluating a matrix. It has no rotation equivalent in <code>isEqual()</code> or <code>isIdentity()</code>. Those comparisons examine translation, signed scale, and quaternion rotation equivalence. For valid rotations, $q$ and $-q$ compare equal. Different allocations of negative scale and rotation can give equal matrices while failing the component comparison.

## Composition preserves shear

<code>Transform::Compose(local,parent)</code> returns a <code>Mat4</code> with value $M_{local}M_{parent}$. The local operation applies first. A single TRS matrix has mutually orthogonal linear rows, since each is a scaled rotation row. A composition can lose that property.

For example, rotate a child around Z by 45 degrees, then apply parent scale $(2,1,1)$. With $c=s=\sqrt{1/2}$, the first two composed rows are $(2c,s,0)$ and $(-2s,c,0)$. Their dot product is $-3cs=-1.5$. An exact TRS representation is impossible. The matrix returned by composition and the scene cache retains this shear.

## Checked decomposition

<code>Transform::tryFromMatrix(matrix,out)</code> changes the output only after these checks succeed:

1. Require the affine homogeneous column $(0,0,0,1)^T$ and finite translation. Read translation from <code>m12</code>, <code>m13</code>, and <code>m14</code>.
2. Compute each linear row's magnitude in double. Reject zero, non-finite, or out-of-range scales and normalize each row.
3. Require perpendicular rows and determinant magnitude close to one. The checks on these normalized quantities use a tolerance of <code>4e-6</code>. A negative determinant indicates reflection. Put the minus sign on the largest-magnitude scale and reverse its row, breaking exact ties in X, Y, Z order. With positive determinant, select positive scales. Two negative axes can be absorbed into a proper rotation.
4. Use <code>Quat::tryFromMatrix()</code> on the corrected basis and recompose the candidate. Check each row against its original using <code>8e-6</code> times that row's magnitude plus two float subnormal steps. The row-relative allowance protects tiny scales from a fixed absolute error budget and allows neighboring float values at the subnormal boundary. A row magnitude slightly above the finite float limit may use the largest finite scale if the reconstruction passes the same bound.

This returns one representative of a non-unique decomposition. For <code>Scale(-1,5,2)</code>, the output scales are $(1,-5,2)$ and the rotation absorbs the two sign changes. Verify the recovered matrix when checking a decomposition. Perspective, shear outside the tolerance, and singular zero-scale bases fail. Extremely small rows may have lost too much precision to recover a reliable orthogonal basis.

## Checked inverses and interpolation

<code>tryInverseMatrix()</code> uses <code>Mat4::tryInverse()</code> and inherits its stability checks. A general inverse may not have the original scale-rotate-translate ordering, so it returns a matrix.

For row vectors with linear block $L=SR$ and translation $t$, the forward point is $q=pL+t$, giving $p=(q-t)L^{-1}$. The checked point operation subtracts the original translation in double, then multiplies by the checked inverse's linear block with double accumulators. A float inverse matrix stores $-tL^{-1}$ rounded separately. Adding that stored term to $qL^{-1}$ can lose the small local offset even with double accumulators. The vector operation uses $vL^{-1}$ directly because displacement has no translation.

Both functions still require a usable inverse of the full matrix. They narrow only the final components, reject non-finite or out-of-range results, and preserve the output on failure, including when it aliases the input. Inverse coefficients and input coordinates remain floats. In particular, a local displacement already lost when the forward point rounded cannot be recovered. Zero scale makes the inverse and normal operations fail. A zero-length normal also fails.

The 13 Transform cases include exact inverse-origin regressions and 10,000 seeded affine inverse samples checked against a double-precision reference. See the [validation totals](Math.md#10-testing-and-validation).

<code>Transform::Interpolate(start,end,t)</code> linearly interpolates translation and scale in double and uses quaternion SLERP for rotation. Finite parameters are clamped to $[0,1]$, and non-finite parameters select the start. Endpoints return the supplied values, including quaternion signs. Interior SLERP samples take the shortest rotation path. Signed scale components interpolate componentwise and may cross zero, producing a singular transform that has no inverse.

## Example

Compile as C++23 and link <code>Arcspan::Math</code>.

```cpp
#include <Arcspan/Math.h>

int main()
{
    using namespace Arcspan::Math;

    const Transform local(Vec3(2, 0, 0), Quat(Rot1::Y, MATH_PI2), Vec3(2, 2, 2));
    const Transform parent(Vec3(10, 0, 0));
    const Mat4 world = Transform::Compose(local, parent);
    const Vec3 worldPoint(Vec4(Vec3(0, 0, 1), 1.0f) * world);
    if (!worldPoint.isEqual(Vec3(14, 0, 0), 1e-5f))
        return 1;

    Transform recovered;
    if (!Transform::tryFromMatrix(world, recovered) || !recovered.toMatrix().isEqual(world, 1e-5f))
        return 2;

    Vec3 originalPoint;
    if (!recovered.tryInverseTransformPoint(worldPoint, originalPoint))
        return 3;
    return originalPoint.isEqual(Vec3(0, 0, 1), 1e-5f) ? 0 : 4;
}
```

## Future optimization

The scalar implementation can serve as the reference for batched transform application, conversion and interpolation. A future SIMD implementation must construct the fourth <code>Vec3</code> lane explicitly and measure both throughput and error against the scalar code, including nonuniform scales, reflections, and near-singular input. Layout and runtime SIMD selection are future work.
