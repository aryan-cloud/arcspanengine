# Frustum mathematics

[Camera guide](Camera.md) | [Projection guide](Projection.md)

A plane has equation `dot(normal, point) + distance = 0`. `Plane::TryCreate` and `TryFromPoint` normalize valid input. `tryNormalize` rejects zero or non-finite normals and unrepresentable distances. For a normalized plane, `signedDistance` is the signed Euclidean distance. `Ray::TryCreate` stores a finite origin and normalized finite direction.

`Frustum::TryExtract` uses inward-facing planes. For row vectors, clip inequalities act on columns of the view-projection matrix. With columns C0 through C3, the side planes are C3+C0, C3-C0, C3+C1 and C3-C1. Standard depth uses C2 for physical near and C3-C2 for far. Reverse-Z exchanges those depth inequalities, so labels still refer to physical near and far.

Each active equation is normalized. Infinite perspective has five active planes and omits the far inequality. Extraction checks that the omitted inequality has zero normal and a positive constant. The caller supplies the matching depth mode and infinite-far flag.

## Camera frustum

`Camera::tryFrustum` uses `Frustum::TryFromCamera` with the original physical near and far distances and the rigid camera pose. With world eye $C$ and unit forward $F$, the physical near equation is $F\cdot p-F\cdot C-n\geq0$. The physical far equation is $-F\cdot p+F\cdot C+f\geq0$. These equations follow the same depth ordering for Standard and Reverse-Z, including orthographic projections with negative near coordinates. Infinite perspective still has exactly five planes.

The side planes come from the projection's local X, Y and W columns, which preserve off-center offsets. For local normal $N$ and offset $d$, the world normal is $N R$ and the world offset is $d-(N R)\cdot C$. Constructing and normalizing these equations in double avoids cancellation from a rounded combined matrix.

In view space, each depth inequality has the form $kz+d\geq0$. The rounded projection moves its root to $-d/k$, especially at the far boundary when Standard perspective subtracts nearly equal coefficients. The camera encloses the physical boundary and the rounded local clip boundary, with a half-ULP allowance for float clip arithmetic. The projection maps that allowance into depth units using the inequality's slope. For a Standard perspective coefficient only one ULP above 1, the conservative far bound uses the minimum spacing of the float product and sum. The planes exposed by `plane()` include this outward allowance. A shallow depth slope or a large world translation can increase the number of bounds retained near a boundary.

This covers the intended physical geometry and the local rounded projection. A separately rounded combined rendering matrix can introduce additional translation cancellation. `TryExtract` remains appropriate when only that matrix is available and its original descriptor is unknown.

With a Standard perspective interval of `[0.1, 1000]`, matrix extraction placed the far plane at approximately 999.93408. The conservative camera plane reaches approximately 1001.12738 and retains the point at 999.97, its radius-0.01 sphere and the box spanning Z from 999.96 to 999.98. With a Reverse-Z orthographic interval of `[0.1, 1000]`, matrix extraction placed the near plane at about 0.10000659. The camera's conservative near plane is approximately 0.09994698 and retains the configured near boundary.

On the checked x64 builds, `Plane` and `Ray` each occupy 32 bytes aligned to 16, and `Frustum` occupies 208 bytes aligned to 16. Extraction and classification visit at most six planes and take constant time.

Point, sphere and axis-aligned box queries test active planes with a float-relative rounding allowance. A sphere is outside when its center distance is less than minus its radius. For a box, the projected half extent is `abs(nx)*ex + abs(ny)*ey + abs(nz)*ez`. A bound crossing any plane is classified intersecting. Plane-only tests are conservative around edges and corners. Inputs must be finite, with nonnegative radius and ordered box bounds.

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
    PerspectiveDesc desc;
    Mat4 projection, pose;
    Frustum frustum;
    if (!TryPerspective(desc, projection) ||
        !TryCameraWorld(Vec3(), Quat(), pose) ||
        !Frustum::TryFromCamera(projection, pose, desc.nearPlane, desc.farPlane, desc.depthMode, false, frustum))
        return 1;
    const auto sphere = frustum.classifySphere(Vec3(0, 0, 2), 0.1f);
    const auto box = frustum.classifyAabb(Vec3(-0.1f, -0.1f, 1), Vec3(0.1f, 0.1f, 2));
    return sphere == Containment::Inside && box == Containment::Inside ? 0 : 2;
}
```
