# Batch mathematics

Include `<Arcspan/Math.h>` or `<Arcspan/Math/Batch.h>` and link `Arcspan::Math`. The functions in `Arcspan::Math::Batch` take contiguous arrays through C++23 `std::span`. They run synchronously on the calling thread. The caller owns the storage and keeps it alive for the duration of the call. The functions allocate no memory.

| Operation | Result for element `i` |
| --- | --- |
| `TransformPoints(transform, input, output)` | `transform.transformPoint(input[i])` |
| `TransformVectors(transform, input, output)` | `transform.transformVector(input[i])` |
| `TransformDirections(transform, input, output)` | `transform.transformDirection(input[i])` |
| `RotateVectors(rotation, input, output)` | `rotation.rotate(input[i])` |
| `TransformPoints(transforms, input, output)` | `transforms[i].transformPoint(input[i])` |
| `MultiplyMatrices(left, right, output)` | `left[i] * right[i]` |

A shared transform or rotation prepares its coefficients once. The pairwise transform overload processes one transform and one point at each index. Pairwise matrix multiplication uses full row-vector products in application order, so it can compose matrices with shear or perspective terms.

## Sizes, ownership, and overlap

All collection spans must have equal lengths. Empty collections succeed and arbitrary lengths are supported. Each function returns `false` before any output writes if a size or overlap check fails. Exact aliasing is allowed between an input and output span of the same type, including either matrix operand. Two read-only input spans can overlap. A shifted overlap between an input and output is rejected. Transform storage in the pairwise overload must be disjoint from output, including individual members of a transform in that span. Shared calls capture the needed coefficients before writing results.

The boolean reports the validity of the request. Each element follows the corresponding individual operation for signed zeros, subnormals, overflow, infinities, NaNs, and identity fallback. Point and vector conversion use the same float-rounded scale and rotation coefficients and double accumulation. Direction and quaternion rotation share the squared-length policy and keep the original double cross products and division for non-unit quaternions. The backend uses the existing array-of-structures layouts and Vec3 padding never participates in arithmetic.

## Examples

Convert the vertices of one local object to world space in place.

```cpp
#include <Arcspan/Math.h>
#include <array>

using namespace Arcspan::Math;

bool PlaceObject(const Transform& world, std::array<Vec3, 8>& corners)
{
    return Batch::TransformPoints(world, corners, corners);
}
```

Use the pairwise overload when each point belongs to a different object, for example when placing one marker per object. The output span can be the marker buffer itself.

```cpp
bool PlaceMarkers(std::span<const Transform> worlds, std::span<Vec3> markers)
{
    return Batch::TransformPoints(worlds, markers, markers);
}
```

Use `TransformVectors` for displacements that include scale, and `TransformDirections` for directions that use only the orientation. For surface normals under nonuniform scale, use the individual checked `Transform::tryTransformNormal` operation. [SIMD design and measurements](MathSIMD.md#phase-5-batch-mathematics)
