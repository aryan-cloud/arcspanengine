# Camera mathematics

[Projection guide](Projection.md) | [Frustum guide](Frustum.md) | [Scene hierarchy](Scene.md)

A camera stores a rigid pose and projection descriptor in `Arcspan::Scene`. Its default position is the origin with identity orientation. Local right, up and forward are +X, +Y and +Z. View space uses +Z forward. Angles are radians and one world unit is conventionally one meter.

World coordinates are transformed by view, then projection. Arcspan stores matrices row-major and multiplies row vectors on the left. Thus `local * world * view * projection` produces homogeneous clip coordinates. Storage order, vector multiplication order and view-space handedness are independent choices.

## Pose and view

`TryLookTo` normalizes the forward direction and uses the existing `Rot` orientation logic for a deterministic up-vector fallback. `TryLookAt` computes target minus eye in double before normalization. For orthonormal camera axes, the view matrix has those axes as columns and translation `(-dot(eye,right), -dot(eye,up), -dot(eye,forward))`. The inverse view has the axes as rows and eye as its final row. Checked operations reject invalid forward vectors, non-finite inputs and unrepresentable translations without changing their output.

With camera world pose $W=[R,0;t,1]$ in block form and orthonormal $R$, the view matrix is $W^{-1}=[R^T,0;-tR^T,1]$. World position $t$ therefore maps to the view origin. The right axis comes from the normalized cross product of up and forward, followed by a corrected up vector and a second right-vector calculation to remove accumulated non-orthogonality.

`Camera` stores a pose snapshot and a `CameraProjection` descriptor. Use `setPose`, `lookAt`, `lookTo`, or `trySyncFromHierarchy` to update it. Synchronization queries a current hierarchy world matrix and accepts an approximately rigid proper rotation and translation. Scale, shear, reflection, invalid handles and non-finite results are rejected. The camera does not retain the hierarchy or observe later edits.

```mermaid
flowchart LR
    Pose --> View
    Pose --> InverseView
    Projection --> InverseProjection
    View --> ViewProjection
    Projection --> ViewProjection
    InverseView --> InverseViewProjection
    InverseProjection --> InverseViewProjection
    InverseView --> Frustum
    Projection --> Frustum
    PhysicalBounds --> Frustum
```

Pose changes invalidate view-dependent caches. Projection changes calculate and validate the new projection and inverse before replacing the old state. Combined matrices and frustum are calculated lazily. A change to active physical bounds invalidates the frustum even when the rounded projection is identical. This includes changes to an off-center or orthographic extent, centered field of view or aspect ratio, near depth, or finite far depth. The combined matrices stay cached in that case. Checked getters preserve output on failure. Camera updates and queries use value storage. A camera is a single-threaded value and cached state must be externally synchronized across threads.

On the checked x64 builds, `Camera` occupies 688 bytes aligned to 16. Its state includes six 64-byte matrices and a 208-byte frustum cache. `CameraProjection` occupies 40 bytes aligned to 4. These sizes include fields and padding and are not a binary serialization format. Recomputing any camera matrix or frustum takes constant time. Clean cached queries copy a value and take constant time.

## CPU queries and rendering matrices

For a world point $p$, eye $C$ and local-to-world rotation $R$, CPU projection evaluates $v=(p-C)R^T$, then multiplies $(v,1)$ by the projection matrix. Subtracting the eye first keeps small, representable displacements from being canceled by an independently rounded matrix translation. Rotation, homogeneous division and viewport mapping all use double intermediates. A perspective camera's eye has $w=0$ and fails projection. An orthographic camera can project its eye.

Unprojection reverses the viewport mapping, solves the rounded forward projection equations in view space, then evaluates $p=vR+C$ in double. This pairs `tryUnproject` with `tryProject` and the projection matrix returned by `tryProjection`. In particular, mapping a Reverse-Z orthographic depth endpoint through `tryUnproject` can return a different depth from the physical near coordinate when the forward offset rounds to 1. The checked queries allow input/output aliasing and preserve the output on failure. Screen coordinates and the final world position still use floats. A displacement below the spacing of an input world coordinate is already lost, and viewport depth quantization can limit round trips.

Perspective rays normalize a finite local sample and rotate the direction before attaching the world-space eye. Orthographic rays use the physical rectangle and near coordinate directly. The origin is the double-precision interpolation of the rectangle at the screen position, transformed by the pose. The direction is the rotated +Z axis. A one-ULP viewport depth interval still produces a ray, and finite screen positions outside the viewport extrapolate. The camera builds frustum planes from its pose and both the physical and rounded projection bounds. [Frustum guide](Frustum.md)

The cached combined matrices remain available for GPU rendering. A shader multiplying by a rounded float view-projection matrix can still lose precision in large scenes. Camera-relative GPU transforms, camera rebasing and other large-world rendering techniques would need separate renderer work.

## Example

Compile with C++23 and link `Arcspan::Scene`.

```cpp
#include <Arcspan/Scene/Camera.h>

int main()
{
    using namespace Arcspan::Math;
    using namespace Arcspan::Scene;

    Camera camera;
    if (!camera.setPosition(Vec3(0, 2, -5)) || !camera.lookAt(Vec3(0, 0, 0)))
        return 1;

    CameraProjection projection;
    projection.type = ProjectionType::PerspectiveInfinite;
    projection.depthMode = DepthMode::ReverseZ;
    if (!camera.setProjection(projection))
        return 2;

    const Viewport viewport{0, 0, 1280, 720, 0, 1};
    Vec3 screen;
    if (!camera.tryProject(Vec3(0, 0, 0), viewport, screen))
        return 3;
    Ray ray;
    if (!camera.tryRay(Vec2(screen.x(), screen.y()), viewport, ray))
        return 4;
    Frustum frustum;
    if (!camera.tryFrustum(frustum) || !frustum.containsPoint(Vec3(0, 0, 0)))
        return 5;
    return 0;
}
```

For hierarchy synchronization, call `camera.trySyncFromHierarchy(hierarchy, handle)` after the hierarchy changes. A successful call copies its current rigid world pose. See [Scene](Scene.md) for handle lifetime and cache behavior.

```cpp
#include <Arcspan/Scene/Camera.h>

int main()
{
    using namespace Arcspan::Math;
    using namespace Arcspan::Scene;
    TransformHierarchy hierarchy;
    const auto root = hierarchy.create(Transform(Vec3(3, 2, 1)));
    const auto cameraNode = hierarchy.create(Transform(Vec3(0, 0, -5)), root);
    Camera camera;
    if (!camera.trySyncFromHierarchy(hierarchy, cameraNode))
        return 1;
    Mat4 viewProjection;
    if (!camera.tryViewProjection(viewProjection))
        return 2;
    return camera.position().isEqual(Vec3(3, 2, -4), 1e-5f) ? 0 : 3;
}
```

A renderer can later upload the view-projection matrix according to its shader convention. Reverse-Z requires a compatible depth buffer, clear value and comparison operation described in the projection guide. SIMD and input-driven camera controls are future work.

## Large-translation regression

The test projects `Vec3(eyeX, 0, 0.125f)` through a 1920×1080 viewport with an identity camera rotation. Before the fix, its X position drifted as the camera translated. The camera-relative path returns the center at all tested translations.

| Eye X | Before (px) | After (px) |
| ---: | ---: | ---: |
| 0 | 960.000000 | 960.000000 |
| 1,000 | 960.047607 | 960.000000 |
| 10,000 | 959.538574 | 960.000000 |
| 100,000 | 955.385742 | 960.000000 |
| 1,000,000 | 1033.857422 | 960.000000 |

At eye X = 1,000,000, the old matrix-only center ray was approximately `(0.298302, 0, 0.954471)`. Double intermediates improve the matrix-only result to `(0.219842, 0, 0.975535)` for this input. The pose-based result is exactly `(0, 0, 1)` because its direction comes from the local projection. The old matrix-only ray at eye Z = 10,000,000 failed after its sample rounded back to the eye. Keeping the sample in double recovers the center direction in that case.

See [Math validation](Math.md#10-testing-and-validation) for the seeded projection, round-trip, frustum and ray measurements.

## Orthographic near-ray regression

With an identity pose and physical near `0.1f`, the old Reverse-Z ray combined two terms in an already-rounded inverse projection. At large depth ranges the two terms rounded to equal magnitudes and the near coordinate disappeared. The descriptor-based ray ignores the depth range when constructing its origin. The measured Z values below compare PR head `48df92f` with the corrected implementation.

| Far | Before | After |
| ---: | ---: | ---: |
| 100 | 0.09999847412 | 0.10000000149 |
| 1,000 | 0.09997558594 | 0.10000000149 |
| 10,000 | 0.10058593750 | 0.10000000149 |
| 100,000 | 0.09375000000 | 0.10000000149 |
| 1,000,000 | 0.12500000000 | 0.10000000149 |
| 2,000,000 | 0 | 0.10000000149 |
| 10,000,000 | 0 | 0.10000000149 |

`0.10000000149` is the configured float `0.1f`. At far `10,000,000`, Reverse-Z unprojection of the viewport's near depth endpoint still returns Z = 0 because its rounded forward offset is 1. The resulting point projects back to the same screen endpoint. Use `tryRay` to query the physical near plane.
