#include "Arcspan/Math.h"
#include "TestSupport.h"

#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>

using namespace Arcspan::Math;

static_assert(sizeof(Transform) == 48 && alignof(Transform) == 16);
static_assert(std::is_standard_layout_v<Transform> && std::is_trivially_copyable_v<Transform>);
static_assert(offsetof(Transform, position) == 0 && offsetof(Transform, rotation) == 16 && offsetof(Transform, scale) == 32);

namespace
{
    constexpr float tolerance = 8e-6f;
    constexpr float inf = std::numeric_limits<float>::infinity();
}

MATH_TEST(Transform_ConstructionAndEquality)
{
    Transform placement(Vec3(2, -1, 3));
    MATH_CHECK(Transform().isIdentity(0.0f));
    MATH_CHECK(Transform(Identity).toMatrix().isIdentity(0.0f));
    MATH_CHECK(placement.scale.isEqual(Vec3(1, 1, 1), 0.0f));
    MATH_CHECK(placement.rotation.isIdentity(0.0f));
    MATH_CHECK(placement.isFinite() && !placement.isIdentity());
    const Transform original(Vec3(1, 2, 3), Quat(Rot1::X, 0.5f), Vec3(-2, 3, 4));
    placement = original;
    Transform moved(std::move(placement));
    MATH_CHECK(moved.isEqual(original));
    moved.rotation = -moved.rotation;
    MATH_CHECK(moved.isEqual(original));
    moved.position.x(inf);
    MATH_CHECK(!moved.isFinite() && !moved.isEqual(moved));
    MATH_CHECK(!Transform(Vec3(), Quat(0, 0, 0, 0), Vec3(1, 1, 1)).isIdentity());
}

MATH_TEST(Transform_MatrixPointVectorAndDirection)
{
    const Transform t(Vec3(10, -2, 4), Quat(Rot1::Z, MATH_PI2), Vec3(2, -3, 5));
    const Vec3 x(1, 0, 0);
    const Mat4 expected = Scale(t.scale) * t.rotation.toMatrix() * Trans(t.position);
    MATH_CHECK(t.toMatrix().isEqual(expected, tolerance));
    MATH_CHECK(t.transformPoint(x).isEqual(Vec3(10, 0, 4), tolerance));
    MATH_CHECK(t.transformVector(x).isEqual(Vec3(0, 2, 0), tolerance));
    MATH_CHECK(t.transformDirection(x).isEqual(Vec3(0, 1, 0), tolerance));
    const Vec3 v(1, -3, 2);
    MATH_CHECK(t.transformPoint(v).isEqual(Vec3(Vec4(v, 1) * expected), tolerance));
    MATH_CHECK(t.transformVector(v).isEqual(Vec3(Vec4(v, 0) * expected), tolerance));

    const Transform invalidPosition(Vec3(inf, 0, 0), Quat(), Vec3(2, 2, 2));
    MATH_CHECK(invalidPosition.transformVector(x).isEqual(Vec3(2, 0, 0), 0.0f));
    const Transform finiteRotation(Vec3(4, 5, 6), Quat(0, 0, 0, 2), Vec3(1, 1, 1));
    MATH_CHECK(finiteRotation.transformDirection(x).isEqual(x, 0.0f));
}

MATH_TEST(Transform_CompositionPreservesShear)
{
    const Transform parent(Vec3(4, 5, 6), Quat(), Vec3(2, 1, 1));
    const Transform child(Vec3(), Quat(Rot1::Z, MATH_PI4), Vec3(1, 1, 1));
    const Mat4 world = Transform::Compose(child, parent);
    MATH_CHECK(world.isEqual(child.toMatrix() * parent.toMatrix(), 0.0f));
    MATH_CHECK(std::abs(Vec3(world.get(Row4::i0)).dot(Vec3(world.get(Row4::i1)))) > 1.0f);
    const Vec3 point(2, 3, 4);
    MATH_CHECK(Vec3(Vec4(point, 1) * world).isEqual(parent.transformPoint(child.transformPoint(point)), tolerance));
    Transform rejected;
    MATH_CHECK(!Transform::tryFromMatrix(world, rejected));
    MATH_CHECK(rejected.isIdentity(0.0f));
}

MATH_TEST(Transform_CheckedInverse)
{
    const Transform t(Vec3(6, -7, 2), Quat(Rot3::ZYX, 0.2f, 0.7f, -0.4f), Vec3(-2, 0.5f, 3));
    Mat4 inverse;
    MATH_CHECK(t.tryInverseMatrix(inverse));
    MATH_CHECK((t.toMatrix() * inverse).isIdentity(tolerance));
    MATH_CHECK((inverse * t.toMatrix()).isIdentity(tolerance));
    const Vec3 original(1, 2, -3);
    Vec3 point = t.transformPoint(original), vector = t.transformVector(original);
    const Vec3 expectedPoint(Vec4(point, 1) * inverse), expectedVector(Vec4(vector, 0) * inverse);
    MATH_CHECK(t.tryInverseTransformPoint(point, point));
    MATH_CHECK(t.tryInverseTransformVector(vector, vector));
    MATH_CHECK(point.isEqual(original, tolerance) && point.isEqual(expectedPoint, tolerance));
    MATH_CHECK(vector.isEqual(original, tolerance) && vector.isEqual(expectedVector, tolerance));
    Transform cannotInvert = t;
    cannotInvert.scale.z(0.0f);
    Mat4 unchanged(Identity);
    MATH_CHECK(!cannotInvert.tryInverseMatrix(unchanged) && unchanged.isIdentity(0.0f));
    Vec3 destination = original;
    MATH_CHECK(!cannotInvert.tryInverseTransformPoint(point, destination) && destination.isEqual(original, 0.0f));
    MATH_CHECK(!t.tryInverseTransformVector(Vec3(inf, 0, 0), destination) && destination.isEqual(original, 0.0f));
    cannotInvert = t;
    cannotInvert.rotation.w(inf);
    MATH_CHECK(!cannotInvert.tryInverseMatrix(unchanged) && unchanged.isIdentity(0.0f));
    const Transform small(Vec3(), Quat(), Vec3(0.01f, 0.01f, 0.01f));
    MATH_CHECK(!small.tryInverseTransformVector(Vec3(std::numeric_limits<float>::max(), 0, 0), destination));
    MATH_CHECK(destination.isEqual(original, 0.0f));
}

MATH_TEST(Transform_CheckedNormals)
{
    Transform t(Vec3(2, 3, 4), Quat(Rot1::Y, 0.6f), Vec3(-2, 3, 4));
    Vec3 normal(1, 1, 0);
    const Vec3 tangent = t.transformVector(Vec3(1, -1, 0));
    MATH_CHECK(t.tryTransformNormal(normal, normal));
    MATH_CHECK(std::abs(normal.dot(tangent)) < tolerance);
    MATH_CHECK(std::abs(normal.dot(normal) - 1.0f) < tolerance);
    t.scale.set(-std::numeric_limits<float>::denorm_min(), std::numeric_limits<float>::max(), 1);
    t.rotation = Quat();
    const Vec3 normalInput(1, 1, 0);
    MATH_CHECK(t.tryTransformNormal(normalInput, normal));
    MATH_CHECK(normal.isEqual(Vec3(-1, 0, 0), tolerance));
    const Vec3 sentinel = normal;
    MATH_CHECK(!t.tryTransformNormal(Vec3(), normal) && normal.isEqual(sentinel, 0.0f));
    MATH_CHECK(!t.tryTransformNormal(Vec3(inf, 0, 0), normal) && normal.isEqual(sentinel, 0.0f));
    t.position.x(inf);
    MATH_CHECK(!t.tryTransformNormal(normalInput, normal) && normal.isEqual(sentinel, 0.0f));
    t.position.x(0);
    t.scale.y(0);
    MATH_CHECK(!t.tryTransformNormal(normalInput, normal) && normal.isEqual(sentinel, 0.0f));
}

MATH_TEST(Transform_Interpolation)
{
    constexpr float nanValue = std::numeric_limits<float>::quiet_NaN();
    const Transform a(Vec3(-2, 3, 0), Quat(), Vec3(-2, 1, 1));
    const Transform b(Vec3(2, 5, 6), -Quat(Rot1::Y, MATH_PI2), Vec3(2, 3, 5));
    const Transform mid = Transform::Interpolate(a, b, 0.5f);
    MATH_CHECK(mid.position.isEqual(Vec3(0, 4, 3), 0.0f));
    MATH_CHECK(mid.scale.isEqual(Vec3(0, 2, 3), 0.0f));
    MATH_CHECK(mid.rotation.isSameRotation(Quat(Rot1::Y, MATH_PI4), tolerance));
    Mat4 inverse(Identity);
    MATH_CHECK(!mid.tryInverseMatrix(inverse) && inverse.isIdentity(0.0f));
    for (float t : {-1.0f, 0.0f, inf, nanValue})
        MATH_CHECK(Transform::Interpolate(a, b, t).isEqual(a, 0.0f));
    for (float t : {1.0f, 2.0f})
        MATH_CHECK(Transform::Interpolate(a, b, t).rotation.isEqual(b.rotation, 0.0f));
    const Transform signOnly(b.position, -b.rotation, b.scale);
    MATH_CHECK(Transform::Interpolate(b, signOnly, 0.5f).isEqual(b, tolerance));

    const float max = std::numeric_limits<float>::max();
    const Transform left(Vec3(max, 0, 0)), right(Vec3(-max, 0, 0));
    MATH_CHECK(Transform::Interpolate(left, right, 0.5f).position.isZero(0.0f));
}
