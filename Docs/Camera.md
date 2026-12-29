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
    ViewProjection --> Frustum
```

Pose changes invalidate view-dependent caches. Projection changes calculate and validate the new projection and inverse before replacing the old state. Combined matrices and frustum are calculated lazily. Checked getters preserve output on failure. Camera updates and queries use value storage. A camera is a single-threaded value and cached state must be externally synchronized across threads.

For perspective rays the camera unprojects in view space, then rotates the direction into world space. This avoids subtracting two rounded world-space points near a large camera position. Orthographic rays also transform their near-plane origin into world space, where float position precision can limit the representable result.

On the checked x64 builds, `Camera` occupies 688 bytes aligned to 16. Its state includes six 64-byte matrices and a 208-byte frustum cache. `CameraProjection` occupies 40 bytes aligned to 4. These sizes include fields and padding and are not a binary serialization format. Recomputing any camera matrix or frustum takes constant time. Clean cached queries copy a value and take constant time.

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

The seeded camera round-trip test observed a maximum absolute component error of approximately `1.08e-6` over 10,000 well-conditioned samples. The seeded projection depth test observed a maximum absolute error of approximately `1.97e-7` over 10,000 samples. These measurements are from the tested Windows x64 MSVC configurations and do not bound the error of extreme inputs.
