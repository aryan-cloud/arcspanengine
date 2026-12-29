# Quaternions in Arcspan Engine

[Back to the scalar math guide](Math.md)

## Why use a quaternion?

Euler angles work well for editing, debugging and specifying an axis order. Their components depend on that order, and different triples can describe the same orientation. At a gimbal-lock configuration two of the Euler axes coincide, so the parameterization loses one independent direction of change. Interpolating each Euler angle can also take long routes across a wrap boundary or produce uneven angular motion. A unit quaternion stores the orientation in four floats and provides a direct way to compose or interpolate it. Euler conversion still inherits the chosen order and its parameterization limits.

## Representation and layout

Write $q=(\mathbf{u},w)$, where $\mathbf{u}=(x,y,z)$ is the imaginary part and $w$ is the real part. It represents $xi+yj+zk+w$ with $i^2=j^2=k^2=ijk=-1$. The norm is $\sqrt{\mathbf{u}\cdot\mathbf{u}+w^2}$. Arbitrary quaternions can be used in arithmetic. A unit quaternion represents an active rotation, and both $q$ and $-q$ rotate vectors identically.

The object is standard-layout and trivially copyable, with no extra lanes or padding. Each component is a float. The base address is 16-byte aligned, and the size is 16 bytes. Both constraints are checked in the test build.

    offset       0         4         8        12
    component   [X]       [Y]       [Z]       [W]
                   imaginary XYZ           real

<code>Quat()</code> and <code>Quat(Identity)</code> yield <code>(0,0,0,1)</code>. Construct raw components with <code>Quat(x,y,z,w)</code> or <code>Quat(vector,scalar)</code>. Component arithmetic, including multiplication, preserves magnitude information and leaves normalization to the caller.

## From axis and angle

For unit axis $\widehat{\mathbf{a}}$ and angle $\phi$ in radians,

$$
q=(\widehat{\mathbf{a}}\sin(\phi/2),\cos(\phi/2)).
$$

The half-angle appears because the active vector rotation uses the quaternion on both sides of a pure vector quaternion, $q(\mathbf{v},0)q^*$. For a positive quarter-turn around Y the components are approximately $(0,0.7071068,0,0.7071068)$. The rotation sends $+Z$ to $+X$.

<code>Quat::FromAxisAngle</code> accepts any finite nonzero axis, including subnormal and very large float components. Normalization uses a double reciprocal length. A zero or non-finite axis and any non-finite angle produce identity. Negative angles reverse rotation. Angles larger than $2\pi$ are evaluated directly, so adding $2\pi$ preserves the physical rotation and can change the quaternion sign. <code>Quat(Rot1,angle)</code> wraps the principal axes. <code>Quat(Rot3,x,y,z)</code> takes the three axis angles in X, Y, Z parameter order and composes them in the enum's order. Any non-finite Euler angle gives identity.

## Hamilton product and Arcspan composition

The conventional Hamilton product of $p=(\mathbf{u},s)$ and $q=(\mathbf{v},t)$ is

$$
p\otimes q=(s\mathbf{v}+t\mathbf{u}+\mathbf{u}\times\mathbf{v},\;st-\mathbf{u}\cdot\mathbf{v}).
$$

When written with the Hamilton product, composing two active rotations $a$ followed by $b$ gives $b\otimes a$. This follows by substituting $a(\mathbf{v},0)a^*$ into $b(\cdot)b^*$. Arcspan row vectors use $\mathbf{v}M_aM_b$, so Arcspan defines its quaternion operator <code>a * b</code> as $b\otimes a$. Storage is row-major for matrices, and the row-vector multiplication rule establishes the application order.

    v --> a.rotate(v) --> b.rotate(a.rotate(v))
    v --> (a * b).rotate(v)
    v --> v * a.toMatrix() * b.toMatrix()

For example, a positive 90-degree X rotation sends $+Y$ to $+Z$. Following it with a positive 90-degree Y rotation sends that $+Z$ to $+X$. Reversing the order leaves $+Y$ at the first step and sends it to $+Z$ at the second. Tests check both composition identities with noncommuting axes. The product remains associative in exact arithmetic, with ordinary rounding in float.

## Conjugation, inverse and vector rotation

Conjugation is $q^*=(-\mathbf{u},w)$. For an arbitrary finite nonzero quaternion the inverse is $q^{-1}=q^*/(\mathbf{u}\cdot\mathbf{u}+w^2)$. Conjugation gives the inverse for a unit quaternion. For example, $(1,2,3,4)$ has squared length 30 and inverse $(-1,-2,-3,4)/30$.

<code>tryInverse(out)</code> uses a double squared magnitude and rejects zero, non-finite input and inverse components outside the finite float range. It assigns the output only after validation and supports aliasing. <code>getInv()</code> returns an inverse and <code>inv()</code> assigns it in place. Both throw <code>std::domain_error</code> on failure, and <code>inv()</code> preserves the receiver if it throws. <code>getNorm()</code> and <code>norm()</code> deliberately produce identity for zero or non-finite input in this rotation-oriented API.

<code>rotate(v)</code> uses the original quaternion components in double precision and divides the rotation correction by the squared quaternion length. This gives the unit-quaternion rotation without separately rounding normalized axis components before multiplying by a large vector. It returns the input vector for identity or invalid rotation input.

$$
\mathbf{t}=2(\mathbf{u}\times\mathbf{v}),\qquad \mathbf{v}'=\mathbf{v}+\frac{w\mathbf{t}+\mathbf{u}\times\mathbf{t}}{q\cdot q}.
$$

For example, <code>Quat(2,3,0,0)</code> maps <code>(0,0,FLT_MAX)</code> to <code>(0,0,-FLT_MAX)</code>. The final conversion uses the float overflow midpoint, so a small overshoot that rounds back to the largest finite float remains finite. Components that round beyond the finite range become signed infinity.

## Matrix conversion

<code>toMatrix()</code> applies the row-vector form of the unit-quaternion rotation matrix. It transposes the conventional active column-vector form, so its first row is $(1-2(y^2+z^2),\,2(xy+wz),\,2(xz-wy))$. Translation is zero, the homogeneous diagonal entry is one, and the basis is orthonormal with determinant approximately $+1$. Valid non-unit input is normalized internally, and zero or non-finite input produces identity. <code>toRot()</code> wraps that matrix for the existing <code>Rot</code> API.

<code>tryFromMatrix(matrix,out)</code> requires a pure rotation within a <code>1e-5f</code> validation tolerance. Scaling, shear, reflection, translation, invalid homogeneous terms and non-finite entries outside that contract are rejected. Failure preserves <code>out</code>. Near identity, the trace provides a stable real component. For example, $4w^2=1+\operatorname{tr}R$ and $x=(R_{12}-R_{21})/(4w)$ for zero-based indices. Near a half-turn, $w$ may vanish, so the code chooses the largest diagonal to derive a large imaginary component and divides by that component instead. For example, $4x^2=1+R_{00}-R_{11}-R_{22}$. The result is normalized and may have either equivalent sign.

<code>isEqual</code> checks raw components with an absolute tolerance. <code>isSameRotation</code> checks whether the normalized components match either sign of the other input. Its tolerance is componentwise, with radians requiring a separate angular metric. Invalid inputs fail rotation-equivalence and identity checks. <code>isIdentity</code> is a physical rotation test, so both signs and nonzero scalar multiples of identity pass. <code>isNormalized</code> tests length against one.

## NLERP and SLERP

Blending quaternion components directly takes a chord through the four-dimensional unit sphere. Intermediate points generally lose unit length. Opposite signs can even cancel completely for two inputs that describe the same pose.

Both interpolators substitute identity for invalid rotations and determine the hemisphere from the dot product of the original components in double precision. They compute each reciprocal length once and use those factors for the normalized cosine and the blend. Rounding normalized components to float before evaluating the dot can change its sign near a physical half-turn and select the other arc. A negative dot selects the opposite destination sign for the shorter path. At an exactly zero dot product, both physical paths are 180 degrees and Arcspan retains the supplied destination sign. A normalized dot product of minus one indicates equivalent rotations with opposite quaternion signs.

- <code>Quat::Nlerp</code> takes the weighted sum $(1-t)a+tb$ and normalizes it. Angular speed generally varies, although the midpoint matches the spherical midpoint along the selected arc.
- <code>Quat::Slerp</code> uses spherical weights. For corrected dot $d$, let $\theta=\arccos(\operatorname{clamp}(d,0,1))$. The four-dimensional arc angle is $\theta$, so the physical angle traveled at time $t$ is $2t\theta$.

$$
q(t)=\frac{\sin((1-t)\theta)}{\sin\theta}a+\frac{\sin(t\theta)}{\sin\theta}b.
$$

SLERP uses the same normalized blend as NLERP when the corrected dot is at least 0.9995. This avoids ill-conditioned division by a small sine and approximates the short arc closely. Outside that fallback, angular speed is constant up to rounding. Starting from identity and ending at a 90-degree Y rotation gives 0, 22.5, 45, 67.5, and 90 degrees at $t=0,0.25,0.5,0.75,1$. Both APIs clamp finite $t$ to $[0,1]$, return the normalized start for any non-finite $t$, and preserve endpoint rotation equivalence. The returned component sign can change at the end of a sign-corrected interpolation.

## Example

Compile with C++23 and link <code>Arcspan::Math</code>.

```cpp
#include <Arcspan/Math.h>

int main()
{
    using namespace Arcspan::Math;

    const Quat start(Identity);
    const Quat end(Rot1::Y, MATH_PI2);
    const Quat middle = Quat::Slerp(start, end, 0.5f);
    const Vec3 facing = middle.rotate(Vec3(0.0f, 0.0f, 1.0f));
    if (!facing.isEqual(Vec3(MATH_INV_SQRT_2, 0.0f, MATH_INV_SQRT_2), 2e-6f))
        return 1;

    Quat recovered;
    if (!Quat::tryFromMatrix(middle.toMatrix(), recovered) || !recovered.isSameRotation(middle, 2e-6f))
        return 2;

    Quat inverse;
    if (!recovered.tryInverse(inverse) || !(middle * inverse).isIdentity(2e-6f))
        return 3;
    return 0;
}
```

## Validation and future use

The 16 quaternion cases check principal axes, all Euler orders, noncommuting composition, all matrix-conversion branches, inversion, and interpolation. Fixed seeds drive 10,000 samples each for quaternion arithmetic, rotation, general interpolation, and nearly orthogonal quaternion pairs. For the last group, an independent double-precision reference constructs the midpoint by bisecting the selected arc. Regressions also check vector rotation from subnormal values to <code>FLT_MAX</code>, including genuine overflow. See the [math validation summary](Math.md#10-testing-and-validation) for full build and test results.

A future animation system can interpolate between keyed orientations for individual bones before composing them through a hierarchy. SLERP is useful for controlled angular motion between two poses, and NLERP is useful where slope variation is acceptable. Multi-pose blending requires its own consistent hemisphere and weighting rules. Animation, bone hierarchies and skinning belong to future work.

The layout permits future 16-byte vector loads. Potential SIMD work includes batching dot products and conjugations, reusing products in matrix generation, and batching bone rotations. Use this scalar implementation as the accuracy reference and measure both error and throughput on representative inputs before adopting an optimized path.
