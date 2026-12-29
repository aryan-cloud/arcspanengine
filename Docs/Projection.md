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

A `Viewport` has a top-left origin and downward-positive Y. Projection maps NDC X from [-1,1] into `[x,x+width]`, flips NDC Y into `[y,y+height]`, and maps NDC Z into `[minDepth,maxDepth]`. Unprojection reverses these operations and applies the inverse view-projection matrix. Both use double intermediates and require a finite nonzero homogeneous W whose magnitude exceeds a roundoff estimate based on its contributing terms.

`Viewport` has six floats and occupies 24 bytes aligned to 4 on the checked x64 builds. It requires positive dimensions and an ordered depth interval within [0,1]. Conversion performs a fixed number of scalar operations.

Projection is separate from visibility. Finite points behind the camera and points outside the viewport or frustum can produce screen coordinates without clamping. Invalid viewports, unusable W, non-finite inputs and unrepresentable results fail without modifying output.

Perspective rays start at the camera position. Orthographic rays start at the screen location on the near plane. A middle-depth sample determines direction for either depth convention. Input precision, float matrix coefficients, and projection conditioning constrain round-trip accuracy, especially at large distances.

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
