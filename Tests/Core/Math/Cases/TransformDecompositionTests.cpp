#include "Arcspan/Math.h"
#include "TestSupport.h"

#include <algorithm>
#include <limits>

using namespace Arcspan::Math;

namespace
{
    void CheckReconstruction(const Mat4& matrix)
    {
        Transform out;
        MATH_CHECK(Transform::tryFromMatrix(matrix, out));
        MATH_CHECK(out.isFinite() && out.rotation.isNormalized(5e-6f));
        const Mat4 result = out.toMatrix();
        for (Row4 row : {Row4::i0, Row4::i1, Row4::i2, Row4::i3})
        {
            const Vec4 a = matrix.get(row), b = result.get(row);
            const float magnitude = std::max({std::abs(a.x()), std::abs(a.y()), std::abs(a.z())});
            MATH_CHECK(a.isEqual(b, 8e-6f * magnitude + 2.0f * std::numeric_limits<float>::denorm_min()));
        }
    }
}

MATH_TEST(Transform_DecomposeBasicTRS)
{
    CheckReconstruction(Mat4(Identity));
    CheckReconstruction(Trans(2, -4, 1));
    CheckReconstruction(Rot(Rot3::XZY, 0.5f, 1.1f, -0.2f));
    CheckReconstruction(Scale(4, 4, 4));
    CheckReconstruction(Scale(2, 3, 5));
    CheckReconstruction(Scale(2, 0.8f, 4) * Rot(Rot1::Z, 0.7f) * Trans(1, -2, 3));
}

MATH_TEST(Transform_DecomposeReflectionsAndExtremeScales)
{
    const Quat rotation(Rot3::XYZ, 0.5f, 0.7f, -0.6f);
    CheckReconstruction(Scale(-3, -4, 2) * rotation.toMatrix());
    CheckReconstruction(Scale(4, -2, -7) * rotation.toMatrix() * Trans(1, 2, 3));
    CheckReconstruction(Scale(1e-35f, -1e30f, 1e25f) * rotation.toMatrix());
    CheckReconstruction(Scale(std::numeric_limits<float>::denorm_min(), 1, 1));
    CheckReconstruction(Scale(std::numeric_limits<float>::max(), 1, 1));

    Transform out;
    MATH_CHECK(Transform::tryFromMatrix(Scale(-1, 5, 2), out));
    MATH_CHECK(out.scale.isEqual(Vec3(1, -5, 2), 0.0f));
    MATH_CHECK(Transform::tryFromMatrix(Scale(2, -2, 2), out));
    MATH_CHECK(out.scale.isEqual(Vec3(-2, 2, 2), 0.0f));
    MATH_CHECK(Transform::tryFromMatrix(Scale(-1, -2, 3), out));
    MATH_CHECK(out.scale.isEqual(Vec3(1, 2, 3), 0.0f));
}

MATH_TEST(Transform_DecomposeRejectsNonTRS)
{
    Mat4 shear(Identity), perspective(Identity), badHomogeneous(Identity), nonfinite(Identity);
    shear.m1(1e-4f);
    perspective.m7(1e-8f);
    badHomogeneous.m15(0.5f);
    nonfinite.m12(std::numeric_limits<float>::infinity());
    const float large = std::numeric_limits<float>::max();
    const Mat4 outOfRange(Vec4(large, large, 0, 0), Vec4(0, 1, 0, 0),
        Vec4(0, 0, 1, 0), Vec4(0, 0, 0, 1));
    const Mat4 dependent(Vec4(1, 0, 0, 0), Vec4(1, 0, 0, 0),
        Vec4(0, 0, 1, 0), Vec4(0, 0, 0, 1));
    const Transform sentinel(Vec3(1, 2, 3), Quat(Identity), Vec3(2, 2, 2));
    for (const Mat4& invalid : {shear, perspective, badHomogeneous, nonfinite,
        Mat4(Scale(0, 2, -3)), outOfRange, dependent})
    {
        Transform out = sentinel;
        MATH_CHECK(!Transform::tryFromMatrix(invalid, out));
        MATH_CHECK(out.isEqual(sentinel, 0.0f));
    }
    nonfinite = Mat4(Identity);
    nonfinite.m0(std::numeric_limits<float>::quiet_NaN());
    Transform out = sentinel;
    MATH_CHECK(!Transform::tryFromMatrix(nonfinite, out) && out.isEqual(sentinel, 0.0f));
}
