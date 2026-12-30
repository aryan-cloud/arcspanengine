# Projection and viewport mathematics

[Camera guide](Camera.md) | [Frustum guide](Frustum.md)

The scalar projection builders operate independently of graphics APIs. Perspective uses vertical field of view in radians, an aspect ratio, positive near distance and an ordered finite far distance. Off-center perspective uses left, right, bottom and top at the near plane. Orthographic bounds can include negative depth coordinates. All builders validate descriptors and preserve their output on failure.

For row vectors, a centered perspective matrix has diagonal X/Y scales, depth coefficient A at m10, 1 at m11, and depth coefficient B at m14. The Y scale is `1 / tan(verticalFov / 2)` and X scale is Y scale divided by aspect ratio. Clip W is view-space Z. Dividing clip XYZ by W produces normalized device coordinates (NDC).

$$
P =
\begin{bmatrix}
x_s & 0 & 0 & 0 \\
0 & y_s & 0 & 0 \\
0 & 0 & A & 1 \\
0 & 0 & B & 0
\end{bmatrix}
$$

Standard depth uses A = far / (far - near) and B = -near * far / (far - near), mapping near to 0 and far to 1. Reverse-Z uses A = -near / (far - near) and B = near * far / (far - near), mapping near to 1 and far to 0. Calculations use double intermediates. A finite standard projection whose far coefficient rounds to the infinite limit is rejected.

Infinite perspective takes the analytical limit. Standard depth uses (A,B) = (1,-near) and Reverse-Z uses (0,near). The far endpoint is a direction at infinity and cannot be unprojected to a finite position. `TryScreenRay` unprojects a finite intermediate depth instead.

The explicit infinite builders ignore the descriptor's finite far-plane field. For finite perspective, the far distance must exceed the positive near distance. For orthographic projections, both depth bounds are finite and ordered, and the near coordinate may be negative.

Orthographic mapping is affine. For horizontal bounds left and right, it maps X to `(2*x-left-right)/(right-left)`. Y follows the same rule. Standard depth maps `(z-near)/(far-near)`, and Reverse-Z maps `(far-z)/(far-near)`. Off-center perspective maps near-plane bounds to the four NDC corners using X and Y offsets in the third matrix row.

## Screen coordinates

A `Viewport` has a top-left origin and downward-positive Y. Projection maps NDC X from [-1,1] into `[x,x+width]`, flips NDC Y into `[y,y+height]`, and maps NDC Z into `[minDepth,maxDepth]`. The matrix-based unprojection reverses these operations and applies the inverse view-projection matrix. The homogeneous transform uses double intermediates and checks W against a roundoff estimate based on the contributing terms.

`Viewport` has six floats and occupies 24 bytes aligned to 4 on the checked x64 builds. It requires positive dimensions and an ordered depth interval within [0,1]. Conversion performs a fixed number of scalar operations.

Projection is separate from visibility. Finite points behind the camera and points outside the viewport or frustum can produce screen coordinates without clamping. Invalid viewports, unusable W, non-finite inputs and unrepresentable results fail without modifying output.

### Pose-based queries

`TryProjectFromPose` subtracts the camera origin before applying its rotation. `TryUnprojectFromPose` receives the **forward** projection and solves its equations in double. With perspective X/Y scales $s_x,s_y$, off-center offsets $o_x,o_y$ and depth coefficients $A,B$, division gives $z_{ndc}=A+B/z_v$. The finite view-space coordinates follow from that equation.

$$
z_v=\frac{B}{z_{ndc}-A},\qquad
x_v=(x_{ndc}-o_x)\frac{z_v}{s_x},\qquad
y_v=(y_{ndc}-o_y)\frac{z_v}{s_y}.
$$

Orthographic projection solves each affine component $v=(ndc-offset)/scale$. View-space results are rotated and translated in double before returning world-space floats. The infinite perspective endpoint makes $z_{ndc}-A$ zero, so the checked unprojection preserves its output and fails.

`TryScreenRayFromPose` accepts the **inverse** projection and a rigid camera-world matrix from `TryCameraWorld`. Perspective rays use a finite NDC depth of 0.5 and rotate a local direction. Orthographic rays sample NDC depth 0 for Standard or 1 for Reverse-Z and rotate local +Z. This also works when the viewport depth range is one float ULP wide, since the sample is chosen directly in NDC.

The matrix-only `TryScreenRay` keeps unprojected positions in double through direction calculation. Rounding the inverse view-projection matrix can still absorb local offsets or perturb its translation coefficients. Use the pose-based API for precision-sensitive queries.

For future DirectX 12 integration, standard depth conventionally clears depth to 1 and uses `LESS_EQUAL`. Reverse-Z conventionally clears to 0 and uses `GREATER_EQUAL`. A floating-point depth format gives the expected precision benefit. These operations belong to the future renderer.

```cpp
#include <Arcspan/Math.h>

int main()
{
    using namespace Arcspan::Math;
    Mat4 projection, inverse;
    if (!TryOrthographicCentered(8, 6, -1, 10, DepthMode::ReverseZ, projection) ||
        !projection.tryInverse(inverse))
        return 1;
    const Viewport viewport{20, 30, 800, 600, 0, 1};
    Vec3 screen, world;
    if (!TryProject(Vec3(0, 0, 2), projection, viewport, screen) ||
        !TryUnproject(screen, inverse, viewport, world))
        return 2;
    return world.isEqual(Vec3(0, 0, 2), 1e-5f) ? 0 : 3;
}
```

```cpp
#include <Arcspan/Math.h>

int main()
{
    using namespace Arcspan::Math;
    Mat4 projection, inverse, pose;
    const Vec3 eye(1000000, 0, 0);
    const Viewport viewport{0, 0, 1920, 1080, 0, 1};
    if (!TryPerspectiveInfinite(PerspectiveDesc{}, projection) || !projection.tryInverse(inverse) ||
        !TryCameraWorld(eye, Quat(), pose))
        return 1;
    Vec3 screen;
    Ray ray;
    if (!TryProjectFromPose(Vec3(1000000, 0, 0.125f), projection, pose, viewport, screen) ||
        !TryScreenRayFromPose(Vec2(screen.x(), screen.y()), viewport, inverse, pose, false, DepthMode::ReverseZ, ray))
        return 2;
    return screen.x() == 960 && screen.y() == 540 && ray.direction.isEqual(Vec3(0, 0, 1), 0) ? 0 : 3;
}
```
