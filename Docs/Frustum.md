# Frustum mathematics

[Camera guide](Camera.md) | [Projection guide](Projection.md)

A plane has equation `dot(normal, point) + distance = 0`. `Plane::TryCreate` and `TryFromPoint` normalize valid input. `tryNormalize` rejects zero or non-finite normals and unrepresentable distances. For a normalized plane, `signedDistance` is the signed Euclidean distance. `Ray::TryCreate` stores a finite origin and normalized finite direction.

`Frustum::TryExtract` uses inward-facing planes. For row vectors, clip inequalities act on columns of the view-projection matrix. With columns C0 through C3, the side planes are C3+C0, C3-C0, C3+C1 and C3-C1. Standard depth uses C2 for physical near and C3-C2 for far. Reverse-Z exchanges those depth inequalities, so labels still refer to physical near and far.

Each active equation is normalized. Infinite perspective has five active planes and omits the far inequality. Extraction checks that the omitted inequality has zero normal and a positive constant. The caller supplies the matching depth mode and infinite-far flag.

## Camera frustum

`Camera::tryFrustum` passes the rigid pose, rounded projection, physical depth interval and a `FrustumSideExtents` rectangle to `Frustum::TryFromCamera`. The rectangle is measured at the near plane for perspective and at any depth for orthographic. The overload that takes only the physical depths bounds the side clip equations from the matrix. `TryExtract` continues to extract planes from a supplied view-projection matrix.

### Local side bounds

Choose a signed lateral coordinate $q$ of $x$, $-x$, $y$ or $-y$ for the left, right, bottom or top plane, respectively. With rounded scale $s>0$ and signed projection offset $b$, the side equation is $sq+(1+b)Z\geq0$, where $Z=z$ for perspective and $Z=1$ for orthographic. The rounded coefficients alone put the edge at $kZ=-(1+b)Z/s$. If the original coefficients are $s_0,b_0$, rounding them by $\delta s,\delta b$ moves the edge by $-(\delta b+k_0\delta s)Z/s$. Asymmetric ranges can combine a small $s$ with an offset close to $\pm1$, so this displacement can survive even when translation cancels the world-space plane constant. The previous `Error()` scaled with the two terms in the stored world equation. Both can vanish at a boundary near the world origin, even though rounding already displaced the local edge.

Let $u=2^{-24}$ be the float unit roundoff and $\gamma=(2+u)u$. Narrowing a local coordinate and multiplying it by a stored coefficient contributes at most $\gamma$ times the magnitude of that term, plus an absolute subnormal term. If the float clip result passes, the exact sum of the rounded products can lie at most half the outward float spacing beyond the comparison limit. Combining the rounded perspective limit and its comparison contributes at most $\gamma z$ for nonnegative depth. Orthographic compares against an exact 1 and its allowance is $u$.

At an outward displacement $t$ from $kZ$, the lateral product's error grows by at most $\gamma st$. Subtract this growth from the plane slope when dividing the error budget into lateral units. The resulting allowance is

$$
t \le \frac{\bigl[\gamma |1+b| + E\bigr]Z + \eta}{s(1-\gamma)},\qquad
E=\begin{cases}\gamma(|b|+1)&\text{perspective},\\ u&\text{orthographic}.\end{cases}
$$

Here $\eta$ bounds the absolute errors in the subnormal range from the local inputs, products and comparison. The implementation takes the smaller of the corrected rounded and physical edges for the chosen signed coordinate. For perspective it takes the smaller slope and keeps the subnormal term as an offset, so the envelope works at any positive visible depth, including infinite perspective. Centered perspective derives its physical rectangle from field of view and aspect ratio in double.

### World-space storage and classification

With pose rotation $R$ and eye $C$, a local plane $N\cdot v+d=0$ becomes $M\cdot(p-C)+d=0$ with $M=NR$. The camera rotates and divides by $\lVert M\rVert$ in double. It narrows the unit normal first, then computes the world constant from that same stored normal and the eye. Computing the three float-by-float products in double preserves them exactly, and the outward rounding budget uses their absolute magnitudes before cancellation. The final float constant rounds toward the exterior. Anchoring at the eye places the remaining normal-storage error on $p-C$ instead of the absolute world position.

For a non-cardinal pose, the camera also bounds the effect of storing the quaternion-derived rotation as floats. Each rotated local plane uses at most two unit rows, so their normalized coefficients have an L1 norm at most $\sqrt{2}$ before rounding. A unit rotation row has L1 norm at most $\sqrt{3}$. The resulting relative-coordinate budget uses $3u\lVert p-C\rVert_\infty$, which covers the product of these factors and the small normalization change. The four squared float quaternion components are exact in double. Their sum, reciprocal square root and component normalization introduce at most five double unit roundoffs per normalized component. Propagating this through the quadratic matrix entries gives an absolute bound of 32 double unit roundoffs per entry. The query's double term covers that entry error summed over the three world components and the contributing rows, plus the double plane rotation. Exact cardinal bases skip this basis term. Classification also bounds the final double dot product and extends the normal-error check over a sphere or box. The eye and flags fit in the frustum's former tail padding.

Depth bounds use $kz+d\geq0$ with the physical interval and the roots of the rounded clip equations. The outward allowance accounts for float clip arithmetic and local depth narrowing. The minimum spacing of the float product and sum bounds the far depth when a finite Standard perspective coefficient is only one ULP above 1. Negative orthographic near coordinates work in both depth modes. An infinite frustum still has five planes.

These bounds assume round-to-nearest local float arithmetic, finite representable inputs and a rigid pose from `TryCameraWorld`. Very shallow slopes, coarse world-space float spacing and rotation at long distances can retain geometry close to a boundary. A shader using a single rounded view-projection matrix can introduce additional error. Use `TryExtract` for that matrix's plane equations.

### Reported side regression

With orthographic left/right bounds `[-1, 2]`, eye `(1, 0, 0)` and world point `(0, 0, 2)`, the old camera plane rejected the point, the touching sphere and the touching AABB. The matrix clip test and matrix extraction accepted the point.

| Depth mode | Left-plane distance before | Left-plane distance after | Point, sphere and AABB before → after |
| --- | ---: | ---: | --- |
| Standard | −4.47034836e−8 | 1.63912802e−7 | Outside → retained |
| Reverse-Z | −4.47034836e−8 | 1.63912802e−7 | Outside → retained |

The sample 0.001 units outside the left side is rejected in both modes. See the [seeded validation](Math.md#10-testing-and-validation) for false-positive and false-negative counts.

On the checked x64 builds, `Plane` and `Ray` each occupy 32 bytes aligned to 16, and `Frustum` occupies 208 bytes aligned to 16. Extraction and classification visit at most six planes and take constant time.

Point, sphere and axis-aligned box queries test the active planes with the applicable rounding allowance. A sphere is outside when its center distance is below minus its radius and the allowance. For a box, the projected half extent is `abs(nx)*ex + abs(ny)*ey + abs(nz)*ez`. A bound crossing any plane is classified intersecting. Plane-only tests are conservative around edges and corners. Inputs must be finite, with nonnegative radius and ordered box bounds.

Use `tryContainsPoint`, `tryClassifySphere`, and `tryClassifyAabb` when invalid input must be distinguished from an outside result. They preserve their output on failure. The corresponding unchecked convenience queries return outside for invalid inputs or an uninitialized frustum. The `plane` accessor requires a valid enum index, and the far plane is meaningful only when `hasFarPlane()` returns true. Plane `trySignedDistance` and `tryClassify` also validate inputs and preserve outputs on failure.

```mermaid
flowchart LR
    World --> View --> Clip --> NDC --> Screen
    Clip --> Frustum["Clip inequalities and frustum planes"]
```

Frustum extraction and classification operate on values and use no scene traversal. Spatial acceleration, occlusion and GPU culling are future systems.

```cpp
#include <Arcspan/Math.h>

int main()
{
    using namespace Arcspan::Math;
    const PerspectiveOffCenterDesc desc{-0.2f, 0.3f, -0.1f, 0.2f, 0.1f, 1000};
    const FrustumSideExtents sides{desc.left, desc.right, desc.bottom, desc.top};
    Mat4 projection, pose;
    Frustum frustum;
    if (!TryPerspectiveOffCenter(desc, projection) ||
        !TryCameraWorld(Vec3(), Quat(), pose) ||
        !Frustum::TryFromCamera(projection, pose, desc.nearPlane, desc.farPlane, desc.depthMode, false, sides, frustum))
        return 1;
    const auto sphere = frustum.classifySphere(Vec3(0, 0, 2), 0.1f);
    const auto box = frustum.classifyAabb(Vec3(-0.1f, -0.1f, 1), Vec3(0.1f, 0.1f, 2));
    return sphere == Containment::Inside && box == Containment::Inside ? 0 : 2;
}
```
