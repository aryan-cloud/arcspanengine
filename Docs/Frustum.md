# Frustum mathematics

[Camera guide](Camera.md) | [Projection guide](Projection.md)

A plane has equation `dot(normal, point) + distance = 0`. `Plane::TryCreate` and `TryFromPoint` normalize valid input. `tryNormalize` rejects zero or non-finite normals and unrepresentable distances. For a normalized plane, `signedDistance` is the signed Euclidean distance. `Ray::TryCreate` stores a finite origin and normalized finite direction.

The frustum uses inward-facing planes. For row vectors, clip inequalities act on columns of the view-projection matrix. With columns C0 through C3, the side planes are C3+C0, C3-C0, C3+C1 and C3-C1. Standard depth uses C2 for physical near and C3-C2 for far. Reverse-Z exchanges those depth inequalities, so labels still refer to physical near and far.

Each active equation is normalized. Infinite perspective has five active planes and omits the far inequality. Extraction checks that the omitted inequality has zero normal and a positive constant. The caller supplies the matching depth mode and infinite-far flag.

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
    Mat4 projection;
    Frustum frustum;
    if (!TryPerspective(desc, projection) ||
        !Frustum::TryExtract(projection, desc.depthMode, false, frustum))
        return 1;
    const auto sphere = frustum.classifySphere(Vec3(0, 0, 2), 0.1f);
    const auto box = frustum.classifyAabb(Vec3(-0.1f, -0.1f, 1), Vec3(0.1f, 0.1f, 2));
    return sphere == Containment::Inside && box == Containment::Inside ? 0 : 2;
}
```
