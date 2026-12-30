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

`TryScreenRayFromPose` has a matrix overload that accepts the **inverse** projection and a rigid camera-world matrix from `TryCameraWorld`. Perspective rays use a finite NDC depth of 0.5 and rotate a local direction. Its orthographic branch samples NDC depth 0 for Standard or 1 for Reverse-Z and rotates local +Z.

Both matrix ray APIs inherit rounding in their input coefficients. Inverse orthographic Z at the Reverse-Z near endpoint evaluates as `inverseScale + inverseOffset`. At large far-to-near ratios, independently rounding the terms can lose the physical near coordinate before either API starts. `TryUnprojectFromPose` avoids using an already-rounded inverse. Its orthographic Z still has error from the forward coefficients. With exact forward coefficients $s,o$ and changes $\delta s,\delta o$, the solved depth changes by $-(\delta o+z\delta s)/(s+\delta s)$. In Reverse-Z, $o=f/(f-n)$ can round to 1. The inverse then maps NDC 1 to zero even when the configured near coordinate is nonzero. `Camera::tryUnproject` uses this inverse to preserve its contract with `Camera::tryProject`.

The `OrthographicDesc` overload of `TryScreenRayFromPose` computes the physical ray directly. For screen coordinates $(x_s,y_s)$ and viewport origin $(x_0,y_0)$ with width $w$ and height $h$, the local origin is

$$
u=\frac{x_s-x_0}{w},\qquad v=\frac{y_s-y_0}{h},\qquad
O=(l+u(r-l),\ t-v(t-b),\ n).
$$

The viewport fractions, extent differences, interpolation, rotation and translation use double. The screen Y interpolation runs from top $t$ to bottom $b$. The world ray starts at $OR+C$ and points along the normalized rotated +Z axis. The viewport's depth bounds only need to be valid, so a one-ULP interval and either depth mode give the same physical ray. The public floats retain the rotation's stored precision and the world position's spacing. Checked calls reject non-finite inputs and world results outside finite float range while preserving output.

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

```cpp
#include <Arcspan/Math.h>

int main()
{
    using namespace Arcspan::Math;
    const OrthographicDesc projection{-2, 6, -3, 1, 0.1f, 10000000, DepthMode::ReverseZ};
    const Viewport viewport{20, 30, 800, 600, 0, 1};
    Mat4 pose;
    Ray ray;
    if (!TryCameraWorld(Vec3(1, 0, 0), Quat(), pose) ||
        !TryScreenRayFromPose(Vec2(420, 330), viewport, projection, pose, ray))
        return 1;
    return ray.origin.isEqual(Vec3(3, -1, projection.nearPlane), 0) ? 0 : 2;
}
```
